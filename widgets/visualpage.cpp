#include "visualpage.h"

#include "core/robot_session.h"
#include "editor/highlighter.h"
#include "flowcanvas.h"
#include "flowprops.h"
#include "icons.h"

#include <QApplication>
#include <QDialog>
#include <QDrag>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QScrollBar>
#include <QSplitter>
#include <QStyle>
#include <QTextBrowser>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

using flow::Node;

namespace {

/** 调色板：双击插入，或按住拖进画布。 */
class PaletteTree : public QTreeWidget
{
public:
    using QTreeWidget::QTreeWidget;

protected:
    void mousePressEvent(QMouseEvent *e) override
    {
        m_kind.clear();
        if (e->button() == Qt::LeftButton)
            if (QTreeWidgetItem *it = itemAt(e->pos()))
                m_kind = it->data(0, Qt::UserRole).toString();
        m_press = e->pos();
        QTreeWidget::mousePressEvent(e);
    }

    void mouseMoveEvent(QMouseEvent *e) override
    {
        if ((e->buttons() & Qt::LeftButton) && !m_kind.isEmpty() &&
            (e->pos() - m_press).manhattanLength() >= QApplication::startDragDistance()) {
            const flow::KindDef *d = flow::kindDef(m_kind);
            if (d) {
                auto *drag = new QDrag(this);
                auto *mime = new QMimeData;
                mime->setData(FlowCanvas::blockMime(), m_kind.toUtf8());
                drag->setMimeData(mime);
                QPixmap pm(170, 30);
                pm.fill(Qt::transparent);
                QPainter p(&pm);
                p.setRenderHint(QPainter::Antialiasing);
                p.setBrush(d->color);
                p.setPen(Qt::NoPen);
                p.setOpacity(0.92);
                p.drawRoundedRect(QRectF(1, 1, 168, 28), 7, 7);
                p.setOpacity(1);
                p.setPen(Qt::white);
                QFont f = font();
                f.setBold(true);
                p.setFont(f);
                p.drawText(QRectF(12, 0, 150, 30), Qt::AlignVCenter | Qt::AlignLeft, d->title);
                p.end();
                drag->setPixmap(pm);
                drag->setHotSpot(QPoint(20, 15));
                m_kind.clear();
                drag->exec(Qt::CopyAction);
                return;
            }
        }
        QTreeWidget::mouseMoveEvent(e);
    }

private:
    QString m_kind;
    QPoint m_press;
};

QIcon colorChip(const QColor &c)
{
    QPixmap pm(28, 28);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(c);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(6, 6, 16, 16), 4, 4);
    return QIcon(pm);
}

} // namespace

VisualPage::VisualPage(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("visualPage"));
    buildUi();
    m_regenTimer = new QTimer(this);
    m_regenTimer->setSingleShot(true);
    m_regenTimer->setInterval(150);
    connect(m_regenTimer, &QTimer::timeout, this, &VisualPage::regen);
    afterLoad();
}

VisualPage::~VisualPage() = default;

QToolButton *VisualPage::makeTool(const QString &tip, int icon, bool checkable)
{
    auto *b = new QToolButton;
    b->setObjectName(QStringLiteral("flowTool"));
    b->setIcon(icons::make(static_cast<icons::Id>(icon)));
    b->setIconSize(QSize(18, 18));
    b->setToolTip(tip);
    b->setAutoRaise(true);
    b->setCheckable(checkable);
    b->setCursor(Qt::PointingHandCursor);
    b->setFixedSize(30, 30);
    return b;
}

void VisualPage::buildUi()
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    // 三栏可拖动：窄屏时可以把积木栏 / 属性栏拖窄或折叠起来，给画布让地方
    auto *hsplit = new QSplitter(Qt::Horizontal);
    hsplit->setObjectName(QStringLiteral("flowSplit"));
    hsplit->setChildrenCollapsible(true);
    hsplit->setHandleWidth(1);
    root->addWidget(hsplit);

    // ---------------- 左：调色板
    auto *left = new QWidget;
    left->setObjectName(QStringLiteral("flowPalette"));
    left->setMinimumWidth(150);
    left->setMaximumWidth(300);
    auto *ll = new QVBoxLayout(left);
    ll->setContentsMargins(8, 8, 8, 8);
    ll->setSpacing(6);
    auto *ptitle = new QLabel(tr("积木"));
    ptitle->setObjectName(QStringLiteral("cardTitle"));
    ll->addWidget(ptitle);
    m_search = new QLineEdit;
    m_search->setPlaceholderText(tr("搜索积木…"));
    m_search->setClearButtonEnabled(true);
    ll->addWidget(m_search);
    m_palette = new PaletteTree;
    m_palette->setObjectName(QStringLiteral("blockPalette"));
    m_palette->setHeaderHidden(true);
    m_palette->setIconSize(QSize(18, 18));
    m_palette->setIndentation(10);
    m_palette->setRootIsDecorated(true);
    m_palette->setFocusPolicy(Qt::NoFocus);
    m_palette->setExpandsOnDoubleClick(false);
    ll->addWidget(m_palette, 1);
    auto *hint = new QLabel(tr("双击插入到选中积木之后，\n或拖到画布的 ＋ 位置"));
    hint->setObjectName(QStringLiteral("mutedLabel"));
    hint->setWordWrap(true);
    ll->addWidget(hint);
    hsplit->addWidget(left);
    populatePalette();
    connect(m_search, &QLineEdit::textChanged, this, &VisualPage::filterPalette);
    connect(m_palette, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *it, int) {
        const QString kind = it->data(0, Qt::UserRole).toString();
        if (kind.isEmpty()) {
            it->setExpanded(!it->isExpanded());
            return;
        }
        m_canvas->insertAfterSelection(kind);
    });

    // ---------------- 中：工具栏 + 画布 + 代码预览
    auto *center = new QWidget;
    auto *cl = new QVBoxLayout(center);
    cl->setContentsMargins(0, 0, 0, 0);
    cl->setSpacing(0);

    auto *tb = new QWidget;
    tb->setObjectName(QStringLiteral("flowToolbar"));
    auto *th = new QHBoxLayout(tb);
    th->setContentsMargins(10, 6, 10, 6);
    th->setSpacing(4);

    m_btnRun = new QToolButton;
    m_btnRun->setObjectName(QStringLiteral("flowRunBtn"));
    m_btnRun->setText(tr(" 运行"));
    m_btnRun->setIcon(icons::make(icons::Play, Qt::white, Qt::white));
    m_btnRun->setIconSize(QSize(16, 16));
    m_btnRun->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_btnRun->setCursor(Qt::PointingHandCursor);
    m_btnRun->setToolTip(tr("运行流程（F5）。当前执行的积木会高亮"));
    m_btnPause = makeTool(tr("暂停"), icons::Pause);
    m_btnStep = makeTool(tr("单步：执行一个积木后暂停"), icons::Step);
    m_btnStop = makeTool(tr("停止运行"), icons::Stop);
    m_btnStop->setIcon(icons::make(icons::Stop, QColor(0xC0, 0x50, 0x4D), QColor(0xD6, 0x45, 0x45)));
    th->addWidget(m_btnRun);
    th->addWidget(m_btnPause);
    th->addWidget(m_btnStep);
    th->addWidget(m_btnStop);

    auto sep = [&] {
        auto *f = new QFrame;
        f->setFrameShape(QFrame::VLine);
        f->setObjectName(QStringLiteral("flowSep"));
        th->addSpacing(4);
        th->addWidget(f);
        th->addSpacing(4);
    };
    sep();
    m_btnUndo = makeTool(tr("撤销 (Ctrl+Z)"), icons::Undo);
    m_btnRedo = makeTool(tr("重做 (Ctrl+Y)"), icons::Redo);
    th->addWidget(m_btnUndo);
    th->addWidget(m_btnRedo);
    sep();

    auto *exBtn = new QToolButton;
    exBtn->setObjectName(QStringLiteral("flowTextTool"));
    exBtn->setText(tr("示例"));
    exBtn->setIcon(icons::make(icons::Flow));
    exBtn->setIconSize(QSize(16, 16));
    exBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    exBtn->setPopupMode(QToolButton::InstantPopup);
    exBtn->setCursor(Qt::PointingHandCursor);
    auto *exMenu = new QMenu(exBtn);
    for (int i = 0; i < flow::examples().size(); ++i) {
        QAction *a = exMenu->addAction(flow::examples()[i].title);
        a->setToolTip(flow::examples()[i].description);
        a->setStatusTip(flow::examples()[i].description);
        connect(a, &QAction::triggered, this, [this, i] { loadExample(i); });
    }
    exBtn->setMenu(exMenu);
    th->addWidget(exBtn);

    auto *btnClear = makeTool(tr("清空流程"), icons::Trash);
    th->addWidget(btnClear);
    connect(btnClear, &QToolButton::clicked, this, &VisualPage::clearAll);

    auto *btnExport = new QToolButton;
    btnExport->setObjectName(QStringLiteral("flowTextTool"));
    btnExport->setIcon(icons::make(icons::Code));
    btnExport->setIconSize(QSize(18, 18));
    btnExport->setToolButtonStyle(Qt::ToolButtonIconOnly);
    btnExport->setFixedSize(30, 30);
    btnExport->setToolTip(tr("生成到程序页：把流程生成的 Python 放进「程序」页，可以继续手工编辑、单独保存"));
    btnExport->setCursor(Qt::PointingHandCursor);
    th->addWidget(btnExport);
    connect(btnExport, &QToolButton::clicked, this, &VisualPage::generatePython);

    th->addStretch(1);
    m_btnCode = makeTool(tr("显示/隐藏 Python 代码预览"), icons::Terminal, true);
    auto *btnHelp = makeTool(tr("使用帮助"), icons::Help);
    th->addWidget(m_btnCode);
    th->addWidget(btnHelp);
    cl->addWidget(tb);

    m_split = new QSplitter(Qt::Vertical);
    m_split->setChildrenCollapsible(false);
    m_scroll = new QScrollArea;
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_canvas = new FlowCanvas(&m_prog);
    m_scroll->setWidget(m_canvas);
    m_split->addWidget(m_scroll);

    m_code = new QPlainTextEdit;
    m_code->setObjectName(QStringLiteral("codePreview"));
    m_code->setReadOnly(true);
    m_code->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_code->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    new PythonHighlighter(m_code->document());
    m_code->hide();
    m_split->addWidget(m_code);
    m_split->setStretchFactor(0, 4);
    m_split->setStretchFactor(1, 1);
    cl->addWidget(m_split, 1);

    // 画布底部状态条：积木数 / 运行状态 / 问题 / 缩放
    auto *footer = new QWidget;
    footer->setObjectName(QStringLiteral("flowFooter"));
    auto *fh = new QHBoxLayout(footer);
    fh->setContentsMargins(10, 3, 10, 3);
    fh->setSpacing(4);
    m_status = new QLabel;
    m_status->setObjectName(QStringLiteral("mutedLabel"));
    fh->addWidget(m_status);
    m_issuesBtn = new QToolButton;
    m_issuesBtn->setObjectName(QStringLiteral("flowIssuesBtn"));
    m_issuesBtn->setCursor(Qt::PointingHandCursor);
    fh->addWidget(m_issuesBtn);
    fh->addStretch(1);
    auto *zOut = makeTool(tr("缩小"), icons::Minus);
    m_zoomLabel = new QLabel(QStringLiteral("100%"));
    m_zoomLabel->setObjectName(QStringLiteral("mutedLabel"));
    m_zoomLabel->setMinimumWidth(40);
    m_zoomLabel->setAlignment(Qt::AlignCenter);
    auto *zIn = makeTool(tr("放大"), icons::Plus);
    auto *zFit = makeTool(tr("适应宽度"), icons::Fit);
    for (QToolButton *z : {zOut, zIn, zFit})
        z->setFixedSize(24, 24);
    fh->addWidget(zOut);
    fh->addWidget(m_zoomLabel);
    fh->addWidget(zIn);
    fh->addWidget(zFit);
    cl->addWidget(footer);
    connect(m_issuesBtn, &QToolButton::clicked, this, &VisualPage::showIssuesMenu);
    hsplit->addWidget(center);

    // ---------------- 右：属性
    auto *right = new QWidget;
    right->setObjectName(QStringLiteral("flowRight"));
    right->setMinimumWidth(240);
    right->setMaximumWidth(460);
    auto *rl = new QVBoxLayout(right);
    rl->setContentsMargins(0, 0, 0, 0);
    m_props = new FlowProps(&m_prog);
    rl->addWidget(m_props);
    hsplit->addWidget(right);
    hsplit->setStretchFactor(0, 0);
    hsplit->setStretchFactor(1, 1);
    hsplit->setStretchFactor(2, 0);
    hsplit->setSizes({176, 520, 280});

    // ---------------- 连接
    connect(m_canvas, &FlowCanvas::selectionChanged, this, [this](Node *n) {
        m_props->showNode(n);
        highlightCodeFor(n);
    });
    connect(m_canvas, &FlowCanvas::structureChanged, this, &VisualPage::commit);
    connect(m_canvas, &FlowCanvas::editRequested, this, [this](Node *n) {
        m_props->showNode(n);
        m_props->focusFirstField();
    });
    connect(m_canvas, &FlowCanvas::breakpointsChanged, this, [this] {
        m_cur = m_prog.toJson(); // 断点不进撤销栈
        if (m_runState != 0)
            Q_EMIT breakpointsChanged(breakpointLines());
    });
    connect(m_canvas, &FlowCanvas::zoomChanged, this, [this](double z) {
        m_zoomLabel->setText(QStringLiteral("%1%").arg(qRound(z * 100)));
    });
    connect(m_props, &FlowProps::edited, this, [this](const QString &, bool done) {
        m_canvas->update();
        m_regenTimer->start();
        if (done)
            commit(tr("修改参数"));
    });
    connect(m_props, &FlowProps::settingsEdited, this, [this] { commit(tr("修改设置")); });
    connect(m_props, &FlowProps::status, this, [this](const QString &s) { Q_EMIT logMessage(s); });

    connect(m_btnRun, &QToolButton::clicked, this, [this] {
        if (m_runState == 2) {
            m_stepping = false;
            Q_EMIT resumeRequested();
        } else {
            runFlow();
        }
    });
    connect(m_btnPause, &QToolButton::clicked, this, [this] { Q_EMIT pauseRequested(); });
    connect(m_btnStep, &QToolButton::clicked, this, [this] {
        m_stepping = true;
        if (m_runState == 0) {
            m_stepFromIdle = true;
            runFlow();
        } else {
            Q_EMIT stepRequested();
        }
    });
    connect(m_btnStop, &QToolButton::clicked, this, [this] {
        m_stepping = false;
        Q_EMIT stopRequested();
    });
    connect(m_btnUndo, &QToolButton::clicked, this, &VisualPage::undo);
    connect(m_btnRedo, &QToolButton::clicked, this, &VisualPage::redo);
    connect(zOut, &QToolButton::clicked, this, [this] { m_canvas->setZoom(m_canvas->zoom() / 1.15); });
    connect(zIn, &QToolButton::clicked, this, [this] { m_canvas->setZoom(m_canvas->zoom() * 1.15); });
    connect(zFit, &QToolButton::clicked, this, [this] { m_canvas->fitWidth(m_scroll->viewport()->width()); });
    connect(m_btnCode, &QToolButton::toggled, this, [this](bool on) {
        m_code->setVisible(on);
        if (on) {
            m_split->setSizes({qMax(300, height() - 260), 220});
            regen();
            highlightCodeFor(m_canvas->selected());
        }
    });
    connect(btnHelp, &QToolButton::clicked, this, &VisualPage::showHelp);

    // 快捷键：撤销 / 重做 / 运行
    auto addKey = [this](const QKeySequence &ks, const std::function<void()> &fn) {
        auto *a = new QAction(this);
        a->setShortcut(ks);
        a->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        addAction(a);
        connect(a, &QAction::triggered, this, [fn] { fn(); });
    };
    addKey(QKeySequence::Undo, [this] { undo(); });
    addKey(QKeySequence::Redo, [this] { redo(); });
    addKey(QKeySequence(Qt::CTRL | Qt::Key_Y), [this] { redo(); });
}

// ============================================================ 调色板

void VisualPage::populatePalette()
{
    m_palette->clear();
    for (const QString &g : flow::groupNames()) {
        auto *gi = new QTreeWidgetItem(m_palette, {g});
        QFont f = gi->font(0);
        f.setBold(true);
        gi->setFont(0, f);
        gi->setFlags(Qt::ItemIsEnabled);
        for (const flow::KindDef &d : flow::kinds()) {
            if (d.group != g)
                continue;
            auto *it = new QTreeWidgetItem(gi, {d.title});
            it->setIcon(0, colorChip(d.color));
            it->setData(0, Qt::UserRole, d.id);
            it->setToolTip(0, d.help);
        }
        gi->setExpanded(true);
    }
}

void VisualPage::filterPalette(const QString &text)
{
    const QString q = text.trimmed().toLower();
    for (int g = 0; g < m_palette->topLevelItemCount(); ++g) {
        QTreeWidgetItem *gi = m_palette->topLevelItem(g);
        int visible = 0;
        for (int i = 0; i < gi->childCount(); ++i) {
            QTreeWidgetItem *it = gi->child(i);
            const flow::KindDef *d = flow::kindDef(it->data(0, Qt::UserRole).toString());
            const bool match = q.isEmpty() || (d && (d->title.toLower().contains(q) || d->id.toLower().contains(q) ||
                                                      d->help.toLower().contains(q) || d->group.contains(q)));
            it->setHidden(!match);
            visible += match;
        }
        gi->setHidden(visible == 0);
        if (!q.isEmpty())
            gi->setExpanded(true);
    }
}

// ============================================================ 状态 / 撤销

void VisualPage::setSession(etcapp::RobotSession *session)
{
    m_session = session;
    m_props->setSession(session);
    if (!session)
        return;
    connect(session, &etcapp::RobotSession::snapshotUpdated, this, [this](const etcapp::Snapshot &) { syncAxisNames(); });
    connect(session, &etcapp::RobotSession::phaseChanged, this, [this](etcapp::SessionPhase) { syncAxisNames(); });
}

int VisualPage::axisCount() const
{
    if (m_session && m_session->hasMachine()) {
        const auto s = m_session->lastSnapshot();
        const int n = qMax(s.axes, int(s.joints.size()));
        if (n > 0)
            return n;
    }
    return -1;
}

void VisualPage::syncAxisNames()
{
    if (!m_session)
        return;
    const auto s = m_session->lastSnapshot();
    const int n = m_session->hasMachine() ? qMax(s.axes, int(s.joints.size())) : 0;
    QStringList sig;
    sig << QString::number(n);
    for (const QString &u : s.units)
        sig << u;
    if (sig == m_unitSig)
        return;
    m_unitSig = sig;
    QStringList names;
    for (int i = 0; i < n; ++i)
        names << (s.isCartesianStage() && i < 3 ? QString(QLatin1Char("XYZ"[i])) : QStringLiteral("J%1").arg(i + 1));
    m_prog.axisNames = names;
    m_canvas->update();
    m_props->refreshAxes();
    regen();
}

void VisualPage::afterLoad()
{
    m_canvas->relayout();
    m_canvas->setSelected(nullptr);
    m_props->showNode(nullptr);
    m_cur = m_prog.toJson();
    regen();
    updateButtons();
}

void VisualPage::commit(const QString &label)
{
    Q_UNUSED(label);
    const QByteArray now = m_prog.toJson();
    if (now == m_cur)
        return;
    m_resultText.clear();
    m_undo.push_back(m_cur);
    while (m_undo.size() > 100)
        m_undo.pop_front();
    m_redo.clear();
    m_cur = now;
    regen();
    updateButtons();
}

void VisualPage::restore(const QByteArray &json)
{
    const QString sel = m_canvas->selected() ? m_canvas->selected()->id : QString();
    m_prog.fromJson(json);
    m_canvas->relayout();
    m_canvas->setSelected(m_prog.find(sel), false);
    regen();
    updateButtons();
}

void VisualPage::undo()
{
    if (m_runState != 0 || m_undo.isEmpty())
        return;
    m_redo.push_back(m_cur);
    m_cur = m_undo.takeLast();
    restore(m_cur);
}

void VisualPage::redo()
{
    if (m_runState != 0 || m_redo.isEmpty())
        return;
    m_undo.push_back(m_cur);
    m_cur = m_redo.takeLast();
    restore(m_cur);
}

void VisualPage::regen()
{
    flow::GenOptions o;
    o.axisCount = axisCount();
    m_genView = m_prog.generate(o);
    m_canvas->setIssues(m_genView.issues);
    if (m_code->isVisible()) {
        const int sb = m_code->verticalScrollBar()->value();
        m_code->setPlainText(m_genView.code);
        m_code->verticalScrollBar()->setValue(sb);
        highlightCodeFor(m_canvas->selected());
    }
    updateStatus();
}

void VisualPage::updateStatus()
{
    int errs = 0, warns = 0;
    for (const flow::Issue &i : m_genView.issues) {
        if (i.level == flow::Issue::Error) ++errs;
        else if (i.level == flow::Issue::Warning) ++warns;
    }
    if (m_runState == 0)
        m_status->setText(m_resultText.isEmpty() ? tr("%1 个积木").arg(m_prog.nodeCount()) : m_resultText);
    m_issuesBtn->setVisible(errs + warns > 0);
    m_issuesBtn->setText(errs ? tr("✖ %1 个错误").arg(errs) + (warns ? tr(" · ⚠ %1").arg(warns) : QString())
                              : tr("⚠ %1 个提醒").arg(warns));
    m_issuesBtn->setProperty("level", errs ? "bad" : "warn");
    m_issuesBtn->style()->unpolish(m_issuesBtn);
    m_issuesBtn->style()->polish(m_issuesBtn);
}

void VisualPage::updateButtons()
{
    m_btnUndo->setEnabled(m_runState == 0 && !m_undo.isEmpty());
    m_btnRedo->setEnabled(m_runState == 0 && !m_redo.isEmpty());
    m_btnRun->setEnabled(m_runState != 1);
    m_btnRun->setText(m_runState == 2 ? tr(" 继续") : tr(" 运行"));
    m_btnPause->setEnabled(m_runState == 1);
    m_btnStep->setEnabled(m_runState != 1);
    m_btnStop->setEnabled(m_runState != 0);
}

void VisualPage::showIssuesMenu()
{
    QMenu menu(this);
    for (const flow::Issue &i : m_genView.issues) {
        if (i.level == flow::Issue::Info)
            continue;
        const Node *n = m_prog.find(i.nodeId);
        const QString title = n && n->def() ? n->def()->title : tr("程序");
        QAction *a = menu.addAction(QStringLiteral("%1 %2：%3").arg(i.level == flow::Issue::Error ? QStringLiteral("✖") : QStringLiteral("⚠"), title, i.text));
        const QString id = i.nodeId;
        connect(a, &QAction::triggered, this, [this, id] { m_canvas->setSelected(m_prog.find(id)); });
    }
    menu.exec(m_issuesBtn->mapToGlobal(QPoint(0, m_issuesBtn->height())));
}

void VisualPage::highlightCodeFor(const Node *n)
{
    if (!m_code->isVisible())
        return;
    QList<QTextEdit::ExtraSelection> sels;
    if (n) {
        int first = -1, last = -1;
        for (auto it = m_genView.lineNode.cbegin(); it != m_genView.lineNode.cend(); ++it)
            if (it.value() == n->id) {
                if (first < 0) first = it.key();
                last = it.key();
            }
        if (first > 0) {
            for (int ln = first; ln <= last && ln - 1 < m_code->document()->blockCount(); ++ln) {
                if (m_genView.lineNode.value(ln) != n->id)
                    continue;
                QTextEdit::ExtraSelection s;
                s.format.setBackground(QColor(0xFF, 0xF1, 0xB8));
                s.format.setProperty(QTextFormat::FullWidthSelection, true);
                s.cursor = QTextCursor(m_code->document()->findBlockByNumber(ln - 1));
                sels << s;
            }
            QTextCursor c(m_code->document()->findBlockByNumber(first - 1));
            m_code->setTextCursor(c);
            m_code->centerCursor();
        }
    }
    m_code->setExtraSelections(sels);
}

// ============================================================ 载入 / 保存

QString VisualPage::statusText() const { return m_status->text(); }

QByteArray VisualPage::graphJson() const { return m_prog.toJson(); }

bool VisualPage::setGraphJson(const QByteArray &json, QString *error)
{
    const bool legacy = json.contains("\"edges\"") && !json.contains("etcapp-flow");
    if (!m_prog.fromJson(json, error))
        return false;
    m_undo.clear();
    m_redo.clear();
    afterLoad();
    if (legacy)
        Q_EMIT logMessage(tr("已把旧版连线流程图转换为结构化流程图。旧图里的环路已替换为注释，请检查（循环请用「重复」「当」积木）。"));
    return true;
}

void VisualPage::resetGraph()
{
    m_prog.clear();
    m_undo.clear();
    m_redo.clear();
    afterLoad();
}

void VisualPage::clearAll()
{
    if (m_runState != 0 || m_prog.nodeCount() == 0)
        return;
    if (QMessageBox::question(this, tr("清空流程"), tr("清空当前流程图？（可用 Ctrl+Z 撤销）")) != QMessageBox::Yes)
        return;
    m_prog.clear();
    m_canvas->relayout();
    m_canvas->setSelected(nullptr);
    commit(tr("清空"));
}

void VisualPage::loadExample(int index)
{
    if (m_runState != 0 || index < 0 || index >= flow::examples().size())
        return;
    if (m_prog.nodeCount() > 0 &&
        QMessageBox::question(this, tr("载入示例"), tr("用示例「%1」替换当前流程图？（可用 Ctrl+Z 撤销）").arg(flow::examples()[index].title)) != QMessageBox::Yes)
        return;
    m_prog.clear();
    flow::examples()[index].build(m_prog);
    m_canvas->relayout();
    m_canvas->setSelected(nullptr);
    commit(tr("载入示例"));
    Q_EMIT logMessage(tr("已载入示例：%1 — %2").arg(flow::examples()[index].title, flow::examples()[index].description));
}

void VisualPage::generatePython()
{
    flow::GenOptions o;
    o.axisCount = axisCount();
    const flow::GenResult g = m_prog.generate(o);
    Q_EMIT pythonGenerated(g.code);
}

// ============================================================ 运行

QSet<int> VisualPage::breakpointLines() const
{
    QSet<int> lines;
    for (Node *n : m_prog.flatten())
        if (n->breakpoint && m_lastGen.headLine.contains(n->id))
            lines.insert(m_lastGen.headLine.value(n->id));
    return lines;
}

bool VisualPage::checkPython(const flow::GenResult &g)
{
    QProcess py;
    py.start(QStringLiteral("python3"), {QStringLiteral("-c"), QStringLiteral("import sys; compile(sys.stdin.read(), 'flow', 'exec')")});
    if (!py.waitForStarted(2000))
        return true; // 没有 python3 就交给运行时报错
    py.write(g.code.toUtf8());
    py.closeWriteChannel();
    py.waitForFinished(5000);
    if (py.exitCode() == 0)
        return true;
    const QString err = QString::fromUtf8(py.readAllStandardError());
    static const QRegularExpression re(QStringLiteral("line (\\d+)"));
    const auto m = re.match(err);
    QString where;
    if (m.hasMatch()) {
        const QString id = g.lineNode.value(m.captured(1).toInt());
        if (Node *n = m_prog.find(id)) {
            m_canvas->setSelected(n);
            where = tr("「%1」").arg(n->def() ? n->def()->title : QString());
        }
    }
    QMessageBox::warning(this, tr("流程有语法错误"),
                         tr("%1的参数写法有问题（多半是表达式不是合法的 Python）：\n\n%2").arg(where, err.trimmed().split(QLatin1Char('\n')).last()));
    return false;
}

void VisualPage::runFlow()
{
    if (m_runState != 0)
        return;
    flow::GenOptions o;
    o.trace = true;
    o.axisCount = axisCount();
    const flow::GenResult g = m_prog.generate(o);

    QStringList errs;
    const Node *first = nullptr;
    for (const flow::Issue &i : g.issues)
        if (i.level == flow::Issue::Error) {
            const Node *n = m_prog.find(i.nodeId);
            if (!first)
                first = n;
            if (errs.size() < 8)
                errs << QStringLiteral("• %1：%2").arg(n && n->def() ? n->def()->title : tr("程序"), i.text);
        }
    if (!errs.isEmpty()) {
        if (first)
            m_canvas->setSelected(const_cast<Node *>(first));
        QMessageBox::warning(this, tr("流程里有错误，无法运行"), errs.join(QLatin1Char('\n')));
        m_stepFromIdle = false;
        m_stepping = false;
        return;
    }
    if (m_prog.nodeCount() == 0) {
        QMessageBox::information(this, tr("运行"), tr("流程是空的：点画布上的 ＋，或从「示例」菜单载入一个。"));
        m_stepFromIdle = false;
        return;
    }
    if (!checkPython(g)) {
        m_stepFromIdle = false;
        m_stepping = false;
        return;
    }
    m_lastGen = g;
    m_resultText.clear();
    QSet<int> bps = breakpointLines();
    if (m_stepFromIdle) { // 单步启动：停在第一个积木
        const QList<Node *> all = m_prog.flatten();
        if (!all.isEmpty())
            bps.insert(g.headLine.value(all.first()->id));
        m_stepFromIdle = false;
    }
    m_runningNode.clear();
    Q_EMIT runRequested(g.code, bps);
}

void VisualPage::setRunState(int state)
{
    m_runState = state;
    m_canvas->setLocked(state != 0);
    m_props->setReadOnly(state != 0);
    m_palette->setEnabled(state == 0);
    if (state == 0) {
        m_stepping = false;
        m_stepFromIdle = false;
    }
    if (state == 1)
        m_status->setText(tr("运行中…"));
    updateButtons();
    if (state == 0)
        updateStatus();
}

void VisualPage::onNodeEntered(const QString &id)
{
    m_runningNode = id;
    const Node *n = m_prog.find(id);
    m_runningTitle = n && n->def() ? n->def()->title : QString();
    if (m_runState == 1) {
        m_canvas->setCurrent(id, 1);
        m_status->setText(tr("正在执行：%1").arg(m_runningTitle));
    }
}

void VisualPage::onStoppedAt(int line)
{
    const QString id = m_lastGen.lineNode.value(line);
    // 单步以「积木」为单位：停在积木内部的语句行时，自动再走一步直到下一个积木的开头
    if (m_stepping && (id.isEmpty() || m_lastGen.headLine.value(id) != line)) {
        Q_EMIT stepRequested();
        return;
    }
    m_stepping = false;
    setRunState(2);
    m_runningNode = id;
    const Node *n = m_prog.find(id);
    m_canvas->setCurrent(id, 2);
    m_status->setText(n && n->def() ? tr("已暂停：下一个是「%1」").arg(n->def()->title) : tr("已暂停"));
}

void VisualPage::onRunFinished(int code)
{
    const bool wasRunning = m_runState != 0;
    setRunState(0);
    if (!wasRunning)
        return;
    if (code != 0 && !m_runningNode.isEmpty() && m_prog.find(m_runningNode)) {
        m_canvas->setCurrent(m_runningNode, 3);
        m_resultText = tr("出错于「%1」（详见输出面板）").arg(m_runningTitle);
    } else {
        m_canvas->setCurrent(QString(), 0);
        m_resultText = code == 0 ? tr("运行完成") : tr("已停止");
    }
    m_status->setText(m_resultText);
}

void VisualPage::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    m_canvas->relayout();
}

// ============================================================ 帮助

void VisualPage::showHelp()
{
    QDialog dlg(this);
    dlg.setWindowTitle(tr("图形化编程 · 使用帮助"));
    dlg.resize(640, 640);
    auto *lay = new QVBoxLayout(&dlg);
    auto *tb = new QTextBrowser;
    tb->setOpenExternalLinks(false);
    tb->setHtml(tr(
        "<h3>三步做出第一个程序</h3>"
        "<ol>"
        "<li><b>加积木</b>：点箭头上的 <b>＋</b> 选一个，或把左边的积木<b>拖</b>到 ＋ 位置，或选中积木后<b>双击</b>调色板。</li>"
        "<li><b>改参数</b>：点选积木，在右边填。运动类积木有<b>示教</b>按钮：先在「手动」页把机器点动到位，回来点一下就取到坐标。</li>"
        "<li><b>运行</b>：点 <b>▶ 运行</b>（F5）。当前执行的积木会高亮，输出在下方「输出」面板。</li>"
        "</ol>"
        "<h3>积木分组</h3>"
        "<ul>"
        "<li><b>控制</b>：使能 / 禁能 / 清故障 / 急停。</li>"
        "<li><b>运动</b>：单轴绝对/相对、T 曲线、多轴联动、直线插补、点动、减速停。运动积木默认勾选<b>「完成后等待到位」</b>，走完才执行下一个。</li>"
        "<li><b>曲线</b>：半径圆弧、经过点圆弧、圆心圆弧、螺旋线、多项式、样条。起点默认取运行到这一步时的当前位姿。</li>"
        "<li><b>单轴曲线</b>：单轴样条、PVT。<b>同步</b>：电子齿轮、电子凸轮、龙门纠偏。<b>诊断</b>：周期统计。</li>"
        "<li><b>连续轨迹</b>：把多段「轨迹直线」放进里面，拐角按过渡半径平滑，不停顿。</li>"
        "<li><b>参数</b>：「调试限速」一键降速；「轴限幅」决定单轴运动的速度。</li>"
        "<li><b>等待</b>：等到位、延时、等条件。</li>"
        "<li><b>流程</b>：如果/否则、重复 N 次、当…时重复、跳出、结束。</li>"
        "<li><b>变量</b>：设置变量、输出信息、注释。<b>高级</b>：直接写 Python。</li>"
        "</ul>"
        "<h3>循环与变量</h3>"
        "<p>「重复」积木的计数变量从 0 开始（默认 <code>i</code>，嵌套时依次是 <code>j</code>、<code>k</code>）。里面的数值框可以直接写表达式，例如 X 轴走到 <code>i*10</code>。示例菜单里的「点阵扫描」就是这样做的。</p>"
        "<h3>调试</h3>"
        "<ul>"
        "<li><b>断点</b>：选中积木按 <b>F9</b>（红点），运行到它之前会暂停。</li>"
        "<li><b>单步</b>：每按一次执行一个积木。没在运行时按单步，会从第一个积木开始。</li>"
        "<li><b>禁用</b>（Ctrl+E）：让某个积木暂时不执行，不用删除。</li>"
        "<li>运行时画布被锁定，不能改结构；停止后才能编辑。</li>"
        "</ul>"
        "<h3>安全提示</h3>"
        "<ul>"
        "<li>第一次在真机上跑，先放一个<b>「调试限速」</b>积木，再让它慢慢动。</li>"
        "<li><b>直线插补</b>带位置和姿态：X Y Z 毫米，A B C 度。起点默认是当前位姿。选「指定」起点且与当前位置不一致时，机器会先猛冲到起点。终点姿态填 0 会把姿态收到 0 度。</li>"
        "<li>「急停」积木只在程序里触发；运行中要立刻停机，请按功能区红色<b>急停</b>按钮。</li>"
        "</ul>"
        "<h3>快捷键</h3>"
        "<table cellpadding='3'>"
        "<tr><td>Ctrl+Z / Ctrl+Y</td><td>撤销 / 重做</td></tr>"
        "<tr><td>Ctrl+C / X / V</td><td>复制 / 剪切 / 粘贴</td></tr>"
        "<tr><td>Ctrl+D</td><td>复制一份</td></tr>"
        "<tr><td>Delete</td><td>删除</td></tr>"
        "<tr><td>Alt+↑ / Alt+↓</td><td>上移 / 下移</td></tr>"
        "<tr><td>↑ / ↓</td><td>选择上一个 / 下一个积木</td></tr>"
        "<tr><td>Enter / F2</td><td>编辑参数</td></tr>"
        "<tr><td>Ctrl+E</td><td>禁用 / 启用</td></tr>"
        "<tr><td>F9</td><td>设置 / 取消断点</td></tr>"
        "<tr><td>Ctrl + 滚轮</td><td>缩放画布</td></tr>"
        "</table>"));
    lay->addWidget(tb);
    auto *ok = new QPushButton(tr("关闭"));
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(ok, 0, Qt::AlignRight);
    dlg.exec();
}
