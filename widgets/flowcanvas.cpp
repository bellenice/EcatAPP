#include "flowcanvas.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFontMetricsF>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QToolTip>
#include <QWheelEvent>

#include <cmath>

using flow::Node;

namespace {

constexpr double LW = 268;      // 叶子积木宽
constexpr double LH = 52;       // 叶子积木高
constexpr double GAP = 32;      // 积木之间箭头长度
constexpr double PAD = 16;      // 容器内边距
constexpr double HEAD = 36;     // 容器标题高
constexpr double LABEL = 24;    // 「是 / 否」标签行高
constexpr double PH_W = 190;    // 空占位宽
constexpr double PH_H = 38;     // 空占位高
constexpr double CAP_H = 30;    // 开始/结束胶囊高
constexpr double MARGIN = 28;

QPoint mpos(QMouseEvent *e)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return e->position().toPoint();
#else
    return e->pos();
#endif
}

QPoint dpos(QDropEvent *e)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return e->position().toPoint();
#else
    return e->pos();
#endif
}

QColor alpha(QColor c, int a)
{
    c.setAlpha(a);
    return c;
}

} // namespace

QByteArray FlowCanvas::s_clipboard;

QString FlowCanvas::blockMime() { return QStringLiteral("application/x-etcapp-flowblock"); }

FlowCanvas::FlowCanvas(flow::Program *prog, QWidget *parent) : QWidget(parent), m_prog(prog)
{
    setObjectName(QStringLiteral("flowCanvas"));
    setMouseTracking(true);
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus);
    relayout();
}

// ============================================================ 布局

QSizeF FlowCanvas::seqSize(const QList<Node *> &l)
{
    if (l.isEmpty())
        return QSizeF(PH_W, PH_H + GAP * 0.5);
    double w = 0, h = GAP;
    for (const Node *n : l) {
        const QSizeF s = blockSize(n);
        w = qMax(w, s.width());
        h += s.height() + GAP;
    }
    return QSizeF(w, h);
}

QSizeF FlowCanvas::blockSize(const Node *n)
{
    auto it = m_sizes.constFind(n);
    if (it != m_sizes.constEnd())
        return it.value();
    QSizeF s(LW, LH);
    const flow::KindDef *d = n->def();
    if (d && d->shape == flow::Shape::Loop) {
        const QSizeF b = seqSize(n->body[0]);
        s = QSizeF(qMax(LW, b.width() + 2 * PAD), HEAD + b.height() + PAD);
    } else if (d && d->shape == flow::Shape::Branch) {
        const QSizeF a = seqSize(n->body[0]), b = seqSize(n->body[1]);
        const double col = qMax(a.width(), b.width());
        s = QSizeF(qMax(LW, 2 * col + 3 * PAD), HEAD + LABEL + qMax(a.height(), b.height()) + PAD);
    }
    m_sizes.insert(n, s);
    return s;
}

double FlowCanvas::layoutSeq(const QList<Node *> &l, Node *parent, int slot, double cx, double y)
{
    const double y0 = y;
    if (l.isEmpty()) {
        const QRectF r(cx - PH_W / 2, y, PH_W, PH_H);
        m_placeholders << r;
        m_slots.append({parent, slot, 0, r.center(), r});
        return PH_H + GAP * 0.5;
    }
    for (int i = 0; i <= l.size(); ++i) {
        m_arrows << QLineF(cx, y, cx, y + GAP);
        const QPointF c(cx, y + GAP / 2);
        m_slots.append({parent, slot, i, c, QRectF(cx - 46, y + 2, 92, GAP - 4)});
        y += GAP;
        if (i < l.size()) {
            layoutBlock(l[i], cx, y);
            y += blockSize(l[i]).height();
        }
    }
    return y - y0;
}

void FlowCanvas::layoutBlock(Node *n, double cx, double y)
{
    const QSizeF s = blockSize(n);
    const QRectF r(cx - s.width() / 2, y, s.width(), s.height());
    const flow::KindDef *d = n->def();
    m_blocks.append({n, r, d && d->shape != flow::Shape::Leaf ? HEAD : s.height()});
    if (!d)
        return;
    if (d->shape == flow::Shape::Loop) {
        layoutSeq(n->body[0], n, 0, cx, y + HEAD);
    } else if (d->shape == flow::Shape::Branch) {
        const double col = (s.width() - 3 * PAD) / 2;
        const double lc = r.left() + PAD + col / 2, rc = r.right() - PAD - col / 2;
        m_labels.append({QRectF(lc - col / 2, y + HEAD + 2, col, LABEL - 4), QStringLiteral("是"), QColor(0x2E, 0x9E, 0x6B)});
        m_labels.append({QRectF(rc - col / 2, y + HEAD + 2, col, LABEL - 4), QStringLiteral("否"), QColor(0xD6, 0x45, 0x45)});
        m_seps << QLineF(cx, y + HEAD + 4, cx, r.bottom() - PAD);
        layoutSeq(n->body[0], n, 0, lc, y + HEAD + LABEL);
        layoutSeq(n->body[1], n, 1, rc, y + HEAD + LABEL);
    }
}

void FlowCanvas::relayout()
{
    m_blocks.clear();
    m_slots.clear();
    m_arrows.clear();
    m_seps.clear();
    m_labels.clear();
    m_placeholders.clear();
    m_sizes.clear();
    m_hoverSlot = m_hoverBlock = m_dropSlot = -1;

    const QSizeF body = seqSize(m_prog->root()->body[0]);
    const double w = qMax(body.width(), LW) + 2 * MARGIN;
    m_cx = w / 2;
    double y = MARGIN;
    m_labels.append({QRectF(m_cx - 44, y, 88, CAP_H), QStringLiteral("开始"), QColor(0x2E, 0x9E, 0x6B)});
    y += CAP_H;
    const double h = layoutSeq(m_prog->root()->body[0], m_prog->root(), 0, m_cx, y);
    y += h;
    m_labels.append({QRectF(m_cx - 44, y, 88, CAP_H), QStringLiteral("结束"), QColor(0x6B, 0x77, 0x85)});
    y += CAP_H + MARGIN;
    m_total = QSizeF(w, y);
    const QSize sh = sizeHint();
    setMinimumHeight(sh.height());
    updateGeometry();
    resize(sh.expandedTo(parentWidget() ? QSize(parentWidget()->width(), 0) : QSize()));
    update();
}

QSize FlowCanvas::sizeHint() const
{
    return QSize(int(m_total.width() * m_zoom), int(m_total.height() * m_zoom));
}

void FlowCanvas::setZoom(double z)
{
    m_zoom = qBound(0.4, z, 2.0);
    const QSize sh = sizeHint();
    setMinimumHeight(sh.height());
    updateGeometry();
    resize(sh.expandedTo(parentWidget() ? QSize(parentWidget()->width(), 0) : QSize()));
    update();
    Q_EMIT zoomChanged(m_zoom);
}

void FlowCanvas::fitWidth(int vw)
{
    if (m_total.width() > 0)
        setZoom(qMin(1.0, (vw - 8) / m_total.width()));
}

// ============================================================ 选择 / 状态

Node *FlowCanvas::selected() const
{
    return m_selId.isEmpty() ? nullptr : m_prog->find(m_selId);
}

void FlowCanvas::select(Node *n, bool emitSignal)
{
    const QString id = n ? n->id : QString();
    if (id == m_selId && !emitSignal)
        return;
    m_selId = id;
    update();
    if (emitSignal)
        Q_EMIT selectionChanged(n);
}

void FlowCanvas::setSelected(Node *n, bool revealIt)
{
    select(n, true);
    if (n && revealIt)
        for (const Block &b : m_blocks)
            if (b.node == n)
                reveal(b.rect);
}

void FlowCanvas::reveal(const QRectF &r)
{
    for (QWidget *w = parentWidget(); w; w = w->parentWidget())
        if (auto *sa = qobject_cast<QScrollArea *>(w)) {
            const QRectF z = QRectF((r.topLeft() + QPointF(offX(), 0)) * m_zoom, r.size() * m_zoom);
            sa->ensureVisible(int(z.center().x()), int(z.center().y()), 60 + int(z.width() / 2), 60 + int(z.height() / 2));
            return;
        }
}

void FlowCanvas::setCurrent(const QString &id, int state)
{
    m_curId = id;
    m_curState = state;
    if (!id.isEmpty())
        for (const Block &b : m_blocks)
            if (b.node->id == id)
                reveal(b.rect);
    update();
}

void FlowCanvas::setIssues(const QList<flow::Issue> &issues)
{
    m_issueLevel.clear();
    m_issueText.clear();
    for (const flow::Issue &i : issues) {
        if (i.nodeId.isEmpty() || i.level == flow::Issue::Info)
            continue;
        m_issueLevel[i.nodeId] = qMax(m_issueLevel.value(i.nodeId, 0), i.level);
        m_issueText[i.nodeId] << i.text;
    }
    update();
}

QString FlowCanvas::issueText(const Node *n) const
{
    return m_issueText.value(n->id).join(QLatin1Char('\n'));
}

// ============================================================ 绘制

void FlowCanvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), QColor(0xF3, 0xF5, 0xF8));
    p.scale(m_zoom, m_zoom);

    // 点阵背景
    p.setPen(QPen(QColor(0xDD, 0xE3, 0xEA), 1.4, Qt::SolidLine, Qt::RoundCap));
    const QRectF vis = QRectF(QPointF(0, 0), QSizeF(width() / m_zoom, height() / m_zoom));
    for (double x = 12; x < vis.right(); x += 24)
        for (double y = 12; y < vis.bottom(); y += 24)
            p.drawPoint(QPointF(x, y));

    p.translate(offX(), 0); // 内容水平居中
    // 箭头
    const QColor arrow(0x8A, 0x96, 0xA3);
    p.setPen(QPen(arrow, 1.6));
    for (const QLineF &l : m_arrows) {
        p.drawLine(l);
        QPainterPath head;
        head.moveTo(l.p2());
        head.lineTo(l.p2().x() - 4.5, l.p2().y() - 7);
        head.lineTo(l.p2().x() + 4.5, l.p2().y() - 7);
        head.closeSubpath();
        p.fillPath(head, arrow);
    }
    p.setPen(QPen(QColor(0xC9, 0xD2, 0xDC), 1.2, Qt::DashLine));
    for (const QLineF &l : m_seps)
        p.drawLine(l);

    // 开始 / 结束 / 是 / 否
    QFont base = font();
    base.setPixelSize(13);
    QFont boldF = base;
    boldF.setBold(true);
    for (const Label &lb : m_labels) {
        if (lb.text == QLatin1String("是") || lb.text == QLatin1String("否")) {
            p.setFont(boldF);
            p.setPen(lb.color);
            p.drawText(lb.rect, Qt::AlignCenter, lb.text);
        } else {
            QPainterPath pill;
            pill.addRoundedRect(lb.rect, CAP_H / 2, CAP_H / 2);
            p.fillPath(pill, lb.color);
            p.setPen(Qt::white);
            p.setFont(boldF);
            p.drawText(lb.rect, Qt::AlignCenter, lb.text);
        }
    }

    // 空占位
    for (const QRectF &r : m_placeholders) {
        p.setPen(QPen(QColor(0xAE, 0xBA, 0xC7), 1.4, Qt::DashLine));
        p.setBrush(QColor(255, 255, 255, 120));
        p.drawRoundedRect(r, 8, 8);
        p.setPen(QColor(0x8A, 0x96, 0xA3));
        p.setFont(base);
        p.drawText(r, Qt::AlignCenter, QStringLiteral("点击此处添加积木"));
    }

    // 积木（容器在前，子积木在后）
    for (const Block &b : m_blocks)
        if (!(m_dragging && b.node == m_dragNode))
            paintBlock(p, b);

    // 插入点 +
    for (int i = 0; i < m_slots.size(); ++i) {
        const Slot &s = m_slots[i];
        const bool hover = i == m_hoverSlot && !m_dragging;
        const bool drop = i == m_dropSlot;
        if (drop) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0x2E, 0x9E, 0x6B));
            p.drawRoundedRect(QRectF(s.center.x() - 70, s.center.y() - 3, 140, 6), 3, 3);
            continue;
        }
        const bool emptySlot = s.hit.height() > GAP;
        if (emptySlot && !hover)
            continue;
        const double r = hover ? 10 : 7;
        p.setPen(QPen(hover ? QColor(0x1F, 0x5F, 0xA8) : QColor(0xAE, 0xBA, 0xC7), 1.4));
        p.setBrush(hover ? QColor(0x1F, 0x5F, 0xA8) : QColor(255, 255, 255));
        p.drawEllipse(s.center, r, r);
        p.setPen(QPen(hover ? QColor(Qt::white) : QColor(0x8A, 0x96, 0xA3), 1.6, Qt::SolidLine, Qt::RoundCap));
        const double a = r * 0.5;
        p.drawLine(QPointF(s.center.x() - a, s.center.y()), QPointF(s.center.x() + a, s.center.y()));
        p.drawLine(QPointF(s.center.x(), s.center.y() - a), QPointF(s.center.x(), s.center.y() + a));
    }

    // 拖动中的积木影子
    if (m_dragging && m_dragNode) {
        const QRectF r(m_dragPos.x() - LW / 2, m_dragPos.y() - 14, LW, LH);
        p.setOpacity(0.85);
        const Block ghost{m_dragNode, r, LH};
        paintLeaf(p, ghost, 0);
        p.setOpacity(1.0);
    }
}

void FlowCanvas::paintBlock(QPainter &p, const Block &b)
{
    const flow::KindDef *d = b.node->def();
    if (!d)
        return;
    const int state = b.node->id == m_curId ? m_curState : 0;
    if (b.node->disabled)
        p.setOpacity(0.5);
    if (d->shape == flow::Shape::Leaf)
        paintLeaf(p, b, state);
    else
        paintContainer(p, b, state);
    p.setOpacity(1.0);

    // 断点（红点）与问题角标
    if (b.node->breakpoint) {
        p.setPen(QPen(Qt::white, 1.5));
        p.setBrush(QColor(0xD6, 0x45, 0x45));
        p.drawEllipse(QPointF(b.rect.left() - 12, b.rect.top() + 14), 6, 6);
    }
    const int lv = m_issueLevel.value(b.node->id, 0);
    if (lv > 0) {
        const QPointF c(b.rect.right() - 2, b.rect.top() + 2);
        p.setPen(QPen(Qt::white, 1.5));
        p.setBrush(lv >= flow::Issue::Error ? QColor(0xD6, 0x45, 0x45) : QColor(0xE0, 0xA1, 0x00));
        p.drawEllipse(c, 8, 8);
        QFont f = font();
        f.setPixelSize(11);
        f.setBold(true);
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(QRectF(c.x() - 8, c.y() - 8, 16, 16), Qt::AlignCenter, QStringLiteral("!"));
    }
}

void FlowCanvas::paintLeaf(QPainter &p, const Block &b, int state)
{
    const bool running = state == 1, paused = state == 2, errored = state == 3;
    const flow::KindDef *d = b.node->def();
    const QColor c = d->color;
    const bool sel = b.node->id == m_selId;
    const QRectF r = b.rect;

    if (sel) { // 选中光晕
        p.setPen(Qt::NoPen);
        p.setBrush(alpha(QColor(0x1F, 0x5F, 0xA8), 40));
        p.drawRoundedRect(r.adjusted(-4, -4, 4, 4), 11, 11);
    }
    if (running || paused || errored) {
        p.setPen(Qt::NoPen);
        p.setBrush(alpha(errored ? QColor(0xD6, 0x45, 0x45) : running ? QColor(0xF5, 0x9F, 0x00) : QColor(0xE0, 0xA1, 0x00), 70));
        p.drawRoundedRect(r.adjusted(-5, -5, 5, 5), 12, 12);
    }
    QPen pen(sel ? QColor(0x1F, 0x5F, 0xA8) : QColor(0xC3, 0xCC, 0xD6), sel ? 2.0 : 1.2);
    if (b.node->disabled)
        pen.setStyle(Qt::DashLine);
    if (running || paused)
        pen = QPen(QColor(0xF5, 0x9F, 0x00), 2.4);
    if (errored)
        pen = QPen(QColor(0xD6, 0x45, 0x45), 2.4);
    p.setPen(pen);
    p.setBrush(errored ? QColor(0xFD, 0xEC, 0xEC) : (running || paused) ? QColor(0xFF, 0xF6, 0xE0) : QColor(Qt::white));
    p.drawRoundedRect(r, 8, 8);

    // 左侧色条
    QPainterPath clip;
    clip.addRoundedRect(r, 8, 8);
    p.save();
    p.setClipPath(clip);
    p.fillRect(QRectF(r.left(), r.top(), 8, r.height()), c);
    p.restore();

    QFont tf = font();
    tf.setPixelSize(14);
    tf.setBold(true);
    QFont sf = font();
    sf.setPixelSize(12);
    const QString summary = m_prog->summary(b.node);
    p.setFont(tf);
    p.setPen(QColor(0x1F, 0x2A, 0x37));
    p.drawText(QRectF(r.left() + 18, r.top() + (summary.isEmpty() ? 0 : 7), r.width() - 28, summary.isEmpty() ? r.height() : 18),
               Qt::AlignVCenter | Qt::AlignLeft, d->title);
    if (!summary.isEmpty()) {
        p.setFont(sf);
        p.setPen(QColor(0x5A, 0x69, 0x78));
        p.drawText(QRectF(r.left() + 18, r.top() + 27, r.width() - 28, 18), Qt::AlignVCenter | Qt::AlignLeft,
                   QFontMetricsF(sf).elidedText(summary, Qt::ElideRight, r.width() - 30));
    }
}

void FlowCanvas::paintContainer(QPainter &p, const Block &b, int state)
{
    const bool running = state == 1, paused = state == 2, errored = state == 3;
    const flow::KindDef *d = b.node->def();
    const QColor c = d->color;
    const bool sel = b.node->id == m_selId;
    const QRectF r = b.rect;

    if (sel) {
        p.setPen(Qt::NoPen);
        p.setBrush(alpha(QColor(0x1F, 0x5F, 0xA8), 40));
        p.drawRoundedRect(r.adjusted(-4, -4, 4, 4), 12, 12);
    }
    if (running || paused || errored) {
        p.setPen(Qt::NoPen);
        p.setBrush(alpha(errored ? QColor(0xD6, 0x45, 0x45) : QColor(0xF5, 0x9F, 0x00), 70));
        p.drawRoundedRect(r.adjusted(-5, -5, 5, 5), 13, 13);
    }
    QPen pen(sel ? QColor(0x1F, 0x5F, 0xA8) : alpha(c, 150), sel ? 2.0 : 1.4);
    if (b.node->disabled)
        pen.setStyle(Qt::DashLine);
    if (running || paused)
        pen = QPen(QColor(0xF5, 0x9F, 0x00), 2.4);
    if (errored)
        pen = QPen(QColor(0xD6, 0x45, 0x45), 2.4);
    p.setPen(pen);
    p.setBrush(alpha(c, 16));
    p.drawRoundedRect(r, 10, 10);

    // 标题条
    QPainterPath clip;
    clip.addRoundedRect(r, 10, 10);
    p.save();
    p.setClipPath(clip);
    p.fillRect(QRectF(r.left(), r.top(), r.width(), HEAD), alpha(c, 215));
    p.restore();
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r, 10, 10);

    QFont tf = font();
    tf.setPixelSize(14);
    tf.setBold(true);
    p.setFont(tf);
    p.setPen(Qt::white);
    p.drawText(QRectF(r.left() + 14, r.top(), 160, HEAD), Qt::AlignVCenter | Qt::AlignLeft, d->title);
    QFont sf = font();
    sf.setPixelSize(12);
    p.setFont(sf);
    p.setPen(QColor(255, 255, 255, 235));
    const QString summary = m_prog->summary(b.node);
    const double sx = r.left() + 14 + QFontMetricsF(tf).horizontalAdvance(d->title) + 12;
    p.drawText(QRectF(sx, r.top(), r.right() - sx - 12, HEAD), Qt::AlignVCenter | Qt::AlignLeft,
               QFontMetricsF(sf).elidedText(summary, Qt::ElideRight, r.right() - sx - 12));
}

// ============================================================ 命中测试

int FlowCanvas::blockAt(const QPointF &sp) const
{
    int best = -1;
    for (int i = 0; i < m_blocks.size(); ++i) {
        const Block &b = m_blocks[i];
        const QRectF hit = b.headerH < b.rect.height() ? QRectF(b.rect.left(), b.rect.top(), b.rect.width(), b.headerH) : b.rect;
        if (hit.contains(sp))
            best = i; // 后面的（更深的）优先
    }
    return best;
}

bool FlowCanvas::validTarget(const Slot &s, Node *moving) const
{
    if (!moving)
        return true;
    if (m_prog->isAncestorOrSelf(moving, s.parent))
        return false; // 不能放进自己里面
    if (s.parent == moving->parent && s.slot == moving->slot) {
        const int cur = m_prog->indexOf(moving);
        if (s.index == cur || s.index == cur + 1)
            return false; // 原地不动
    }
    return true;
}

int FlowCanvas::slotAt(const QPointF &sp, bool forDrop, Node *exclude) const
{
    int best = -1;
    double bestD = 46.0;
    for (int i = 0; i < m_slots.size(); ++i) {
        const Slot &s = m_slots[i];
        if (!forDrop) {
            if (s.hit.contains(sp))
                return i;
            continue;
        }
        if (!validTarget(s, exclude))
            continue;
        const double d = std::hypot(sp.x() - s.center.x(), (sp.y() - s.center.y()) * 1.4);
        if (d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

// ============================================================ 鼠标

void FlowCanvas::mousePressEvent(QMouseEvent *e)
{
    setFocus();
    const QPointF sp = toScene(mpos(e));
    if (e->button() == Qt::LeftButton) {
        m_pressPos = mpos(e);
        m_pressSlot = -1;
        m_pressNode = nullptr;
        const int bi = blockAt(sp);
        if (bi >= 0) {
            m_pressNode = m_blocks[bi].node;
            select(m_pressNode, true);
        } else {
            const int si = slotAt(sp, false, nullptr);
            if (si >= 0)
                m_pressSlot = si;
            else
                select(nullptr, true);
        }
    } else if (e->button() == Qt::RightButton) {
        const int bi = blockAt(sp);
        if (bi >= 0) {
            select(m_blocks[bi].node, true);
            showBlockMenu(m_blocks[bi].node, e->globalPos());
        } else {
            const int si = slotAt(sp, false, nullptr);
            if (si >= 0)
                showInsertMenu(m_slots[si].parent, m_slots[si].slot, m_slots[si].index, e->globalPos());
        }
    }
}

void FlowCanvas::mouseMoveEvent(QMouseEvent *e)
{
    const QPointF sp = toScene(mpos(e));
    if (m_pressNode && !m_locked && (e->buttons() & Qt::LeftButton) && !m_dragging &&
        (mpos(e) - m_pressPos).manhattanLength() > 8) {
        m_dragging = true;
        m_dragNode = m_pressNode;
        setCursor(Qt::ClosedHandCursor);
    }
    if (m_dragging) {
        m_dragPos = sp;
        m_dropSlot = slotAt(sp, true, m_dragNode);
        update();
        return;
    }
    const int hs = slotAt(sp, false, nullptr);
    const int hb = blockAt(sp);
    if (hs != m_hoverSlot || hb != m_hoverBlock) {
        m_hoverSlot = hs;
        m_hoverBlock = hb;
        setCursor(hs >= 0 ? Qt::PointingHandCursor : (hb >= 0 ? Qt::OpenHandCursor : Qt::ArrowCursor));
        update();
    }
}

void FlowCanvas::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton)
        return;
    if (m_dragging) {
        Node *dragged = m_dragNode;
        const int drop = m_dropSlot;
        m_dragging = false;
        m_dragNode = nullptr;
        m_dropSlot = -1;
        unsetCursor();
        if (drop >= 0 && drop < m_slots.size() && dragged)
            moveNodeTo(dragged, m_slots[drop]);
        update();
    } else if (m_pressSlot >= 0 && m_pressSlot < m_slots.size()) {
        const Slot s = m_slots[m_pressSlot];
        if (slotAt(toScene(mpos(e)), false, nullptr) == m_pressSlot)
            showInsertMenu(s.parent, s.slot, s.index, e->globalPos());
    }
    m_pressSlot = -1;
    m_pressNode = nullptr;
}

void FlowCanvas::mouseDoubleClickEvent(QMouseEvent *e)
{
    const int bi = blockAt(toScene(mpos(e)));
    if (bi >= 0)
        Q_EMIT editRequested(m_blocks[bi].node);
}

void FlowCanvas::leaveEvent(QEvent *)
{
    m_hoverSlot = m_hoverBlock = -1;
    update();
}

void FlowCanvas::wheelEvent(QWheelEvent *e)
{
    if (e->modifiers() & Qt::ControlModifier) {
        setZoom(m_zoom * (e->angleDelta().y() > 0 ? 1.1 : 1.0 / 1.1));
        e->accept();
        return;
    }
    // 默认 QWidget::wheelEvent 会 accept，滚动区收不到事件。忽略后交给 QScrollArea。
    e->ignore();
}

bool FlowCanvas::event(QEvent *e)
{
    if (e->type() == QEvent::ToolTip) {
        auto *he = static_cast<QHelpEvent *>(e);
        const int bi = blockAt(toScene(he->pos()));
        if (bi >= 0) {
            const Node *n = m_blocks[bi].node;
            QString tip = n->def() ? n->def()->help : QString();
            const QString issues = issueText(n);
            if (!issues.isEmpty())
                tip += QStringLiteral("\n\n⚠ ") + issues;
            QToolTip::showText(he->globalPos(), tip, this);
        } else {
            QToolTip::hideText();
        }
        return true;
    }
    return QWidget::event(e);
}

// ============================================================ 拖放（调色板 → 画布）

void FlowCanvas::dragEnterEvent(QDragEnterEvent *e)
{
    if (!m_locked && e->mimeData()->hasFormat(blockMime()))
        e->acceptProposedAction();
}

void FlowCanvas::dragMoveEvent(QDragMoveEvent *e)
{
    if (!e->mimeData()->hasFormat(blockMime()))
        return;
    m_dropSlot = slotAt(toScene(dpos(e)), true, nullptr);
    e->acceptProposedAction();
    update();
}

void FlowCanvas::dragLeaveEvent(QDragLeaveEvent *)
{
    m_dropSlot = -1;
    update();
}

void FlowCanvas::dropEvent(QDropEvent *e)
{
    if (m_locked || !e->mimeData()->hasFormat(blockMime()))
        return;
    const QString kind = QString::fromUtf8(e->mimeData()->data(blockMime()));
    int si = slotAt(toScene(dpos(e)), true, nullptr);
    m_dropSlot = -1;
    if (si < 0) { // 没落在任何插入点附近：加到最后
        for (int i = m_slots.size() - 1; i >= 0; --i)
            if (m_slots[i].parent == m_prog->root()) {
                si = i;
                break;
            }
    }
    if (si >= 0)
        insertKind(m_slots[si].parent, m_slots[si].slot, m_slots[si].index, kind);
    e->acceptProposedAction();
    setFocus();
}

// ============================================================ 编辑

Node *FlowCanvas::insertKind(Node *parent, int slot, int index, const QString &kind)
{
    if (m_locked)
        return nullptr;
    Node *n = m_prog->create(kind);
    if (!n)
        return nullptr;
    m_prog->insert(parent, slot, index, n);
    if (kind == QLatin1String("Repeat")) { // 嵌套时换一个计数变量名
        static const char *names[] = {"i", "j", "k", "m", "n"};
        n->set(QStringLiteral("var"), QLatin1String(names[qMin(m_prog->loopDepth(n), 4)]));
    }
    if (kind == QLatin1String("Path")) { // 空的连续轨迹没意义：带一段
        Node *seg = m_prog->create(QStringLiteral("PathLine"));
        m_prog->insert(n, 0, 0, seg);
    }
    relayout();
    setSelected(n);
    Q_EMIT structureChanged(tr("插入「%1」").arg(n->def()->title));
    return n;
}

void FlowCanvas::insertAfterSelection(const QString &kind)
{
    Node *sel = selected();
    if (sel && sel->parent)
        insertKind(sel->parent, sel->slot, m_prog->indexOf(sel) + 1, kind);
    else
        insertKind(m_prog->root(), 0, m_prog->root()->body[0].size(), kind);
}

void FlowCanvas::moveNodeTo(Node *n, const Slot &s)
{
    if (m_locked)
        return;
    if (!validTarget(s, n))
        return;
    // 同一列表里向后移动时，取下会让后面的下标 -1
    int idx = s.index;
    if (n->parent == s.parent && n->slot == s.slot && m_prog->indexOf(n) < idx)
        --idx;
    const QString title = n->def() ? n->def()->title : QString();
    Node *target = s.parent;
    const int slot = s.slot;
    m_prog->detach(n);
    m_prog->insert(target, slot, idx, n);
    relayout();
    setSelected(n);
    Q_EMIT structureChanged(tr("移动「%1」").arg(title));
}

void FlowCanvas::deleteSelected()
{
    if (m_locked)
        return;
    Node *n = selected();
    if (!n || !n->parent)
        return;
    const QString title = n->def() ? n->def()->title : QString();
    // 删除后选中同一列表里相邻的积木（没有就不选）
    Node *par = n->parent;
    const int slot = n->slot;
    const int idx = m_prog->indexOf(n);
    delete m_prog->detach(n);
    const QList<Node *> &sib = par->body[slot];
    Node *next = sib.isEmpty() ? nullptr : sib[qMin(idx, int(sib.size()) - 1)];
    relayout();
    m_selId.clear();
    setSelected(next);
    if (!next)
        Q_EMIT selectionChanged(nullptr);
    Q_EMIT structureChanged(tr("删除「%1」").arg(title));
    Q_EMIT breakpointsChanged();
}

void FlowCanvas::copySelected()
{
    if (Node *n = selected()) {
        s_clipboard = m_prog->exportNode(n);
        QApplication::clipboard()->setText(QString::fromUtf8(s_clipboard));
    }
}

void FlowCanvas::cutSelected()
{
    copySelected();
    deleteSelected();
}

bool FlowCanvas::hasClipboard() const { return !s_clipboard.isEmpty(); }

QPoint FlowCanvas::blockCenter(const Node *n) const
{
    for (const Block &b : m_blocks)
        if (b.node == n) {
            const QPointF c(b.rect.center().x() + offX(), b.rect.top() + qMin(b.headerH, b.rect.height()) / 2);
            return (c * m_zoom).toPoint();
        }
    return QPoint();
}

QPoint FlowCanvas::slotPoint(const Node *parent, int slot, int index) const
{
    for (const Slot &s : m_slots)
        if (s.parent == parent && s.slot == slot && s.index == index)
            return (QPointF(s.center.x() + offX(), s.center.y()) * m_zoom).toPoint();
    return QPoint();
}

void FlowCanvas::pasteAfterSelection()
{
    if (m_locked)
        return;
    QByteArray data = s_clipboard;
    if (data.isEmpty())
        data = QApplication::clipboard()->text().toUtf8();
    Node *n = m_prog->importNode(data);
    if (!n)
        return;
    Node *sel = selected();
    if (sel && sel->parent)
        m_prog->insert(sel->parent, sel->slot, m_prog->indexOf(sel) + 1, n);
    else
        m_prog->insert(m_prog->root(), 0, m_prog->root()->body[0].size(), n);
    relayout();
    setSelected(n);
    Q_EMIT structureChanged(tr("粘贴"));
}

void FlowCanvas::duplicateSelected()
{
    if (m_locked)
        return;
    Node *sel = selected();
    if (!sel || !sel->parent)
        return;
    Node *n = m_prog->clone(sel);
    m_prog->insert(sel->parent, sel->slot, m_prog->indexOf(sel) + 1, n);
    relayout();
    setSelected(n);
    Q_EMIT structureChanged(tr("复制一份"));
}

void FlowCanvas::moveSelected(int delta)
{
    if (m_locked)
        return;
    Node *n = selected();
    if (!n || !n->parent)
        return;
    const int idx = m_prog->indexOf(n);
    const int to = idx + delta;
    if (to < 0 || to >= n->parent->body[n->slot].size())
        return;
    n->parent->body[n->slot].move(idx, to);
    relayout();
    setSelected(n);
    Q_EMIT structureChanged(delta < 0 ? tr("上移") : tr("下移"));
}

void FlowCanvas::toggleDisabled()
{
    if (m_locked)
        return;
    if (Node *n = selected()) {
        n->disabled = !n->disabled;
        update();
        Q_EMIT structureChanged(n->disabled ? tr("禁用") : tr("启用"));
    }
}

void FlowCanvas::toggleBreakpoint()
{
    if (Node *n = selected()) {
        n->breakpoint = !n->breakpoint;
        update();
        Q_EMIT breakpointsChanged();
    }
}

Node *FlowCanvas::neighbor(int delta) const
{
    const QList<Node *> all = m_prog->flatten();
    const Node *sel = selected();
    if (all.isEmpty())
        return nullptr;
    int i = sel ? all.indexOf(const_cast<Node *>(sel)) : -1;
    i = qBound(0, i + delta, int(all.size()) - 1);
    return all[i];
}

// ============================================================ 菜单

void FlowCanvas::showInsertMenu(Node *parent, int slot, int index, const QPoint &globalPos)
{
    if (m_locked)
        return;
    QMenu menu(this);
    for (const QString &g : flow::groupNames()) {
        QMenu *sub = menu.addMenu(g);
        for (const flow::KindDef &d : flow::kinds()) {
            if (d.group != g)
                continue;
            QAction *a = sub->addAction(d.title);
            a->setToolTip(d.help);
            QPixmap pm(12, 12);
            pm.fill(d.color);
            a->setIcon(QIcon(pm));
            const QString id = d.id;
            connect(a, &QAction::triggered, this, [=] { insertKind(parent, slot, index, id); });
        }
    }
    if (hasClipboard() || !QApplication::clipboard()->text().isEmpty()) {
        menu.addSeparator();
        QAction *paste = menu.addAction(tr("粘贴到这里"));
        connect(paste, &QAction::triggered, this, [=] {
            Node *n = m_prog->importNode(s_clipboard.isEmpty() ? QApplication::clipboard()->text().toUtf8() : s_clipboard);
            if (!n)
                return;
            m_prog->insert(parent, slot, index, n);
            relayout();
            setSelected(n);
            Q_EMIT structureChanged(tr("粘贴"));
        });
    }
    menu.exec(globalPos);
}

void FlowCanvas::showBlockMenu(Node *n, const QPoint &globalPos)
{
    QMenu menu(this);
    auto act = [&](const QString &text, const QKeySequence &ks, const std::function<void()> &fn) {
        QAction *a = menu.addAction(text);
        a->setShortcut(ks);
        connect(a, &QAction::triggered, this, [fn] { fn(); });
        return a;
    };
    act(tr("编辑参数"), QKeySequence(Qt::Key_Return), [this, n] { Q_EMIT editRequested(n); });
    menu.addSeparator();
    act(tr("复制"), QKeySequence::Copy, [this] { copySelected(); });
    act(tr("剪切"), QKeySequence::Cut, [this] { cutSelected(); });
    act(tr("粘贴到后面"), QKeySequence::Paste, [this] { pasteAfterSelection(); })
        ->setEnabled(hasClipboard() || !QApplication::clipboard()->text().isEmpty());
    act(tr("复制一份"), QKeySequence(Qt::CTRL | Qt::Key_D), [this] { duplicateSelected(); });
    menu.addSeparator();
    act(tr("上移"), QKeySequence(Qt::ALT | Qt::Key_Up), [this] { moveSelected(-1); });
    act(tr("下移"), QKeySequence(Qt::ALT | Qt::Key_Down), [this] { moveSelected(+1); });
    act(n->disabled ? tr("启用") : tr("禁用（跳过不执行）"), QKeySequence(Qt::CTRL | Qt::Key_E), [this] { toggleDisabled(); });
    act(n->breakpoint ? tr("取消断点") : tr("设置断点"), QKeySequence(Qt::Key_F9), [this] { toggleBreakpoint(); });
    menu.addSeparator();
    act(tr("删除"), QKeySequence::Delete, [this] { deleteSelected(); });
    menu.exec(globalPos);
}

// ============================================================ 键盘

void FlowCanvas::keyPressEvent(QKeyEvent *e)
{
    const bool ctrl = e->modifiers() & Qt::ControlModifier;
    const bool alt = e->modifiers() & Qt::AltModifier;
    switch (e->key()) {
    case Qt::Key_Delete:
    case Qt::Key_Backspace: deleteSelected(); return;
    case Qt::Key_C: if (ctrl) { copySelected(); return; } break;
    case Qt::Key_X: if (ctrl) { cutSelected(); return; } break;
    case Qt::Key_V: if (ctrl) { pasteAfterSelection(); return; } break;
    case Qt::Key_D: if (ctrl) { duplicateSelected(); return; } break;
    case Qt::Key_E: if (ctrl) { toggleDisabled(); return; } break;
    case Qt::Key_F9: toggleBreakpoint(); return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_F2: if (Node *n = selected()) Q_EMIT editRequested(n); return;
    case Qt::Key_Up:
        if (alt) moveSelected(-1); else setSelected(neighbor(-1));
        return;
    case Qt::Key_Down:
        if (alt) moveSelected(+1); else setSelected(neighbor(+1));
        return;
    case Qt::Key_Escape:
        if (m_dragging) {
            m_dragging = false;
            m_dragNode = nullptr;
            m_dropSlot = -1;
            unsetCursor();
            update();
            return;
        }
        break;
    default: break;
    }
    QWidget::keyPressEvent(e);
}
