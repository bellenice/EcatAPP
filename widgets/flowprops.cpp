#include "flowprops.h"

#include "core/robot_session.h"
#include "icons.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMetaObject>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include <cmath>
#include <functional>

using flow::Field;
using flow::Node;

namespace {

QString fmtNum(double v, int dec)
{
    const double m = std::pow(10.0, dec);
    double r = std::round(v * m) / m;
    if (r == 0.0)
        r = 0.0; // 避免 -0
    return QString::number(r, 'g', 10);
}

void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
}

} // namespace

FlowProps::FlowProps(flow::Program *prog, QWidget *parent) : QWidget(parent), m_prog(prog)
{
    setObjectName(QStringLiteral("flowProps"));
    m_root = new QVBoxLayout(this);
    m_root->setContentsMargins(0, 0, 0, 0);
    m_root->setSpacing(0);

    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_body = new QWidget;
    m_body->setObjectName(QStringLiteral("flowPropsBody"));
    scroll->setWidget(m_body);
    m_root->addWidget(scroll, 1);

    auto *foot = new QWidget;
    foot->setObjectName(QStringLiteral("flowPropsFoot"));
    auto *fl = new QVBoxLayout(foot);
    fl->setContentsMargins(12, 8, 12, 12);
    fl->setSpacing(4);
    m_previewTitle = new QLabel(tr("这个积木生成的 Python"));
    m_previewTitle->setObjectName(QStringLiteral("mutedLabel"));
    m_preview = new QPlainTextEdit;
    m_preview->setReadOnly(true);
    m_preview->setObjectName(QStringLiteral("codePreview"));
    m_preview->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_preview->setFixedHeight(84);
    m_preview->setLineWrapMode(QPlainTextEdit::NoWrap);
    fl->addWidget(m_previewTitle);
    fl->addWidget(m_preview);
    m_root->addWidget(foot);

    m_codeTimer = new QTimer(this);
    m_codeTimer->setSingleShot(true);
    m_codeTimer->setInterval(600);

    showNode(nullptr);
}

void FlowProps::setReadOnly(bool ro)
{
    m_readOnly = ro;
    if (m_form)
        m_form->setEnabled(!ro);
}

int FlowProps::axisCount() const
{
    if (m_session && m_session->hasMachine()) {
        const auto s = m_session->lastSnapshot();
        const int n = qMax(s.axes, int(s.joints.size()));
        if (n > 0)
            return n;
    }
    return qMax(int(m_prog->axisNames.size()), 6);
}

QString FlowProps::axisLabel(int i) const
{
    return i < m_prog->axisNames.size() ? QStringLiteral("%1  (轴 %2)").arg(m_prog->axisNames[i]).arg(i)
                                         : QStringLiteral("轴 %1").arg(i);
}

bool FlowProps::exprLooksBad(const QString &s) const
{
    int depth = 0;
    for (QChar c : s) {
        if (c == QLatin1Char('#'))
            return true;
        if (c == QLatin1Char('(') || c == QLatin1Char('[') || c == QLatin1Char('{'))
            ++depth;
        else if (c == QLatin1Char(')') || c == QLatin1Char(']') || c == QLatin1Char('}'))
            if (--depth < 0)
                return true;
    }
    return depth != 0;
}

void FlowProps::showNode(Node *n)
{
    m_node = n;
    rebuild();
}

void FlowProps::focusFirstField()
{
    for (const Row &r : m_rows)
        if (r.editor && r.editor->isVisible()) {
            r.editor->setFocus();
            if (auto *le = qobject_cast<QLineEdit *>(r.editor))
                le->selectAll();
            return;
        }
}

void FlowProps::buildSettings()
{
    auto *v = new QVBoxLayout(m_form);
    v->setContentsMargins(14, 14, 14, 14);
    v->setSpacing(10);
    auto *title = new QLabel(tr("程序设置"));
    title->setObjectName(QStringLiteral("propTitle"));
    v->addWidget(title);

    auto *row = new QHBoxLayout;
    row->addWidget(new QLabel(tr("等待到位超时")));
    auto *sp = new QSpinBox;
    sp->setRange(1000, 3600000);
    sp->setSingleStep(1000);
    sp->setSuffix(QStringLiteral(" ms"));
    sp->setValue(m_prog->settings.waitTimeoutMs);
    sp->setButtonSymbols(QAbstractSpinBox::NoButtons);
    sp->setAlignment(Qt::AlignRight);
    sp->setToolTip(tr("积木里勾选「完成后等待到位」时，最长等多久。运动很慢或很长时请调大。"));
    connect(sp, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v2) {
        m_prog->settings.waitTimeoutMs = v2;
        Q_EMIT settingsEdited();
    });
    row->addWidget(sp, 1);
    v->addLayout(row);

    auto *tips = new QLabel(tr(
        "<b>快速上手</b><br>"
        "1. 点箭头上的 <b>＋</b>，或把左边的积木<b>拖进来</b>；<br>"
        "2. 点选积木，在这里改参数；运动类积木有<b>示教</b>按钮，先在「手动」页把机器点动到位，再回来一键取点；<br>"
        "3. 拖动积木可调整顺序，右键有更多操作；<br>"
        "4. 点 <b>▶ 运行</b>：当前执行的积木会<b>高亮</b>；在积木上按 <b>F9</b> 设断点；<br>"
        "5. 数值框里可以写表达式，如循环变量 <code>i*10</code>。<br><br>"
        "<b>常用快捷键</b><br>"
        "Ctrl+Z / Y 撤销重做 · Ctrl+C / V / D 复制粘贴 · Delete 删除<br>"
        "Alt+↑ / ↓ 移动 · Ctrl+E 禁用 · F9 断点 · Ctrl+滚轮 缩放"));
    tips->setWordWrap(true);
    tips->setTextFormat(Qt::RichText);
    tips->setObjectName(QStringLiteral("tipsLabel"));
    v->addWidget(tips);
    v->addStretch(1);
}

void FlowProps::rebuild()
{
    m_rows.clear();
    m_grid = nullptr;
    delete m_form;
    m_form = new QWidget;
    auto *bodyLay = qobject_cast<QVBoxLayout *>(m_body->layout());
    if (!bodyLay) {
        bodyLay = new QVBoxLayout(m_body);
        bodyLay->setContentsMargins(0, 0, 0, 0);
    }
    bodyLay->addWidget(m_form);

    if (!m_node) {
        buildSettings();
        m_previewTitle->hide();
        m_preview->hide();
        return;
    }
    m_previewTitle->show();
    m_preview->show();
    const flow::KindDef *d = m_node->def();
    if (!d)
        return;

    auto *v = new QVBoxLayout(m_form);
    v->setContentsMargins(14, 12, 14, 12);
    v->setSpacing(8);

    // 标题：色块 + 名称
    auto *head = new QHBoxLayout;
    auto *chip = new QLabel;
    chip->setFixedSize(6, 22);
    chip->setStyleSheet(QStringLiteral("background:%1;border-radius:3px;").arg(d->color.name()));
    auto *title = new QLabel(d->title);
    title->setObjectName(QStringLiteral("propTitle"));
    head->addWidget(chip);
    head->addWidget(title, 1);
    v->addLayout(head);
    auto *help = new QLabel(d->help);
    help->setObjectName(QStringLiteral("propHint"));
    help->setWordWrap(true);
    v->addWidget(help);

    addTeach(); // 示教最常用，放在参数表单上面，不用滚动就能点到

    m_grid = new QGridLayout;
    m_grid->setHorizontalSpacing(8);
    m_grid->setVerticalSpacing(7);
    m_grid->setColumnStretch(1, 1);
    v->addLayout(m_grid);

    int rowIdx = 0;
    for (const Field &f : d->fields) {
        Row r;
        r.f = f;
        const QString cur = m_node->get(f.key);
        auto *lab = new QLabel(f.label);
        lab->setObjectName(QStringLiteral("mutedLabel"));
        if (!f.tip.isEmpty())
            lab->setToolTip(f.tip);
        r.label = lab;

        switch (f.type) {
        case Field::Axis: {
            auto *cb = new QComboBox;
            const int n = axisCount();
            for (int i = 0; i < n; ++i)
                cb->addItem(axisLabel(i), i);
            bool ok = false;
            const int cv = cur.toInt(&ok);
            if (ok && cv >= n)
                cb->addItem(tr("轴 %1（超出机型）").arg(cv), cv);
            const int idx = ok ? cb->findData(cv) : 0;
            cb->setCurrentIndex(qMax(0, idx));
            connect(cb, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, cb, key = f.key](int) {
                setValue(key, QString::number(cb->currentData().toInt()), true);
            });
            r.editor = cb;
            m_grid->addWidget(lab, rowIdx, 0);
            m_grid->addWidget(cb, rowIdx, 1);
            break;
        }
        case Field::Choice: {
            auto *cb = new QComboBox;
            cb->addItems(f.choices);
            cb->setCurrentIndex(qBound(0, cur.toInt(), int(f.choices.size()) - 1));
            connect(cb, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, key = f.key](int i) {
                setValue(key, QString::number(i), true);
                updateVisibility();
            });
            if (!f.tip.isEmpty())
                cb->setToolTip(f.tip);
            r.editor = cb;
            m_grid->addWidget(lab, rowIdx, 0);
            m_grid->addWidget(cb, rowIdx, 1);
            break;
        }
        case Field::Bool: {
            auto *cb = new QCheckBox(f.label);
            cb->setChecked(cur == QLatin1String("1"));
            if (!f.tip.isEmpty())
                cb->setToolTip(f.tip);
            connect(cb, &QCheckBox::toggled, this, [this, key = f.key](bool on) {
                setValue(key, on ? QStringLiteral("1") : QStringLiteral("0"), true);
            });
            delete lab;
            r.label = nullptr;
            r.editor = cb;
            m_grid->addWidget(cb, rowIdx, 0, 1, 2);
            break;
        }
        case Field::Code: {
            auto *te = new QPlainTextEdit;
            te->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
            te->setPlainText(cur);
            te->setFixedHeight(110);
            te->setLineWrapMode(QPlainTextEdit::NoWrap);
            connect(te, &QPlainTextEdit::textChanged, this, [this, te, key = f.key] {
                setValue(key, te->toPlainText(), false);
                m_codeTimer->start();
            });
            connect(m_codeTimer, &QTimer::timeout, te, [this] { if (m_node) Q_EMIT edited(m_node->id, true); });
            r.editor = te;
            m_grid->addWidget(lab, rowIdx, 0, Qt::AlignTop);
            m_grid->addWidget(te, rowIdx, 1);
            break;
        }
        default: { // Expr / Text / Joints
            auto *wrap = new QWidget;
            auto *hl = new QHBoxLayout(wrap);
            hl->setContentsMargins(0, 0, 0, 0);
            hl->setSpacing(6);
            auto *le = new QLineEdit(cur);
            le->setClearButtonEnabled(false);
            le->setPlaceholderText(f.def);
            if (!f.tip.isEmpty())
                le->setToolTip(f.tip);
            if (f.type == Field::Expr)
                le->setAlignment(Qt::AlignRight);
            le->setProperty("bad", exprLooksBad(cur));
            connect(le, &QLineEdit::textEdited, this, [this, le, key = f.key, isExpr = f.type != Field::Text](const QString &t) {
                setValue(key, t, false);
                if (isExpr) {
                    le->setProperty("bad", exprLooksBad(t));
                    repolish(le);
                }
            });
            connect(le, &QLineEdit::editingFinished, this, [this] { if (m_node) Q_EMIT edited(m_node->id, true); });
            hl->addWidget(le, 1);
            if (!f.unit.isEmpty()) {
                auto *u = new QLabel(f.unit);
                u->setObjectName(QStringLiteral("mutedLabel"));
                hl->addWidget(u);
            }
            r.editor = le;
            m_grid->addWidget(lab, rowIdx, 0);
            m_grid->addWidget(wrap, rowIdx, 1);
            r.editor = le;
            // 条件类字段：给出常用片段，免得用户去记 API
            if (f.key == QLatin1String("cond")) {
                auto *snip = new QComboBox;
                snip->addItem(tr("插入常用表达式…"));
                snip->addItem(tr("X 位置  r.pos(0)"), QStringLiteral("r.pos(0)"));
                snip->addItem(tr("Y 位置  r.pos(1)"), QStringLiteral("r.pos(1)"));
                snip->addItem(tr("Z 位置  r.pos(2)"), QStringLiteral("r.pos(2)"));
                snip->addItem(tr("TCP X  r.cart_pos()[0]"), QStringLiteral("r.cart_pos()[0]"));
                snip->addItem(tr("是否已使能  r.enabled()"), QStringLiteral("r.enabled()"));
                snip->addItem(tr("循环变量  i"), QStringLiteral("i"));
                connect(snip, QOverload<int>::of(&QComboBox::activated), this, [this, le, snip](int i) {
                    if (i <= 0)
                        return;
                    le->insert(snip->itemData(i).toString());
                    setValue(QStringLiteral("cond"), le->text(), true);
                    snip->setCurrentIndex(0);
                });
                ++rowIdx;
                m_grid->addWidget(snip, rowIdx, 1);
            }
            break;
        }
        }
        m_rows.append(r);
        ++rowIdx;
    }

    v->addStretch(1);
    updateVisibility();
    refreshPreview();
    m_form->setEnabled(!m_readOnly);
}

void FlowProps::updateVisibility()
{
    if (!m_node)
        return;
    for (const Row &r : m_rows) {
        bool show = true;
        if (!r.f.showIf.isEmpty()) {
            const QStringList kv = r.f.showIf.split(QLatin1Char('='));
            show = kv.size() == 2 && m_node->get(kv[0]) == kv[1];
        }
        if (r.label)
            r.label->setVisible(show);
        if (r.editor) {
            if (QWidget *p = r.editor->parentWidget(); p && p != m_form && qobject_cast<QCheckBox *>(r.editor) == nullptr &&
                                                      p->objectName().isEmpty() && p->layout() && qobject_cast<QHBoxLayout *>(p->layout()))
                p->setVisible(show);
            r.editor->setVisible(show);
        }
    }
}

void FlowProps::setValue(const QString &key, const QString &value, bool commit)
{
    if (!m_node)
        return;
    m_node->set(key, value);
    refreshPreview();
    Q_EMIT edited(m_node->id, commit);
}

void FlowProps::refreshPreview()
{
    if (!m_node) {
        m_preview->clear();
        return;
    }
    m_preview->setPlainText(m_prog->codeOf(m_node).join(QLatin1Char('\n')));
}

// ------------------------------------------------------------------ 示教

bool FlowProps::readSnapshot(QVector<double> *joints, double cart[3], QVector<QString> *units, double abc[3]) const
{
    if (!m_session || !m_session->hasMachine())
        return false;
    const etcapp::Snapshot s = m_session->lastSnapshot();
    if (joints)
        *joints = s.target.size() >= s.joints.size() ? s.target : s.joints;
    if (units)
        *units = QVector<QString>(s.units.begin(), s.units.end());
    if (cart)
        s.cartesianPose(cart);
    if (abc) {
        abc[0] = s.abc[0];
        abc[1] = s.abc[1];
        abc[2] = s.abc[2];
    }
    return true;
}

void FlowProps::addTeach()
{
    if (!m_node)
        return;
    const QString k = m_node->kind;
    const bool poseBlock = k == QLatin1String("ArcR") || k == QLatin1String("ArcVia") || k == QLatin1String("ArcCenter") ||
                           k == QLatin1String("Helix") || k == QLatin1String("Poly");
    if (k != QLatin1String("MoveAbs") && k != QLatin1String("MoveJoints") && k != QLatin1String("Line") &&
        k != QLatin1String("PathLine") && k != QLatin1String("Limits") && k != QLatin1String("MoveT") &&
        k != QLatin1String("SplineAxis") && k != QLatin1String("Pvt") && k != QLatin1String("CartSpline") && !poseBlock)
        return;
    auto *lay = qobject_cast<QVBoxLayout *>(m_form->layout());
    auto *box = new QWidget;
    auto *bl = new QVBoxLayout(box);
    bl->setContentsMargins(0, 6, 0, 0);
    bl->setSpacing(6);
    auto *cap = new QLabel(tr("示教（取机器当前位置）"));
    cap->setObjectName(QStringLiteral("propSection"));
    bl->addWidget(cap);

    auto addBtn = [&](const QString &text, const std::function<void()> &fn) {
        auto *b = new QPushButton(text);
        b->setIcon(icons::make(icons::Crosshair));
        b->setIconSize(QSize(16, 16));
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, this, [this, fn] {
            fn();
            rebuild();
            if (m_node)
                Q_EMIT edited(m_node->id, true);
        });
        bl->addWidget(b);
    };
    auto notReady = [this] {
        Q_EMIT status(tr("示教需要先连接机型并启动 RT：到「控制器」页连接，再回来点一次。"));
    };

    auto fillPose = [this, notReady](char pre, const char *modeKey, const QString &modeVal) {
        QVector<double> j;
        double c[3];
        double abc[3];
        if (!readSnapshot(&j, c, nullptr, abc))
            return notReady();
        if (modeKey)
            m_node->set(QLatin1String(modeKey), modeVal);
        const char suf[] = "xyzabc";
        const double vals[6] = {c[0], c[1], c[2], abc[0], abc[1], abc[2]};
        for (int i = 0; i < 6; ++i) {
            const char key[3] = {pre, suf[i], 0};
            m_node->set(QLatin1String(key), fmtNum(vals[i], i < 3 ? 3 : 2));
        }
    };

    if (k == QLatin1String("MoveAbs") || k == QLatin1String("MoveT") || k == QLatin1String("SplineAxis") ||
        k == QLatin1String("Pvt")) {
        const QString teachText = (k == QLatin1String("MoveAbs") || k == QLatin1String("MoveT"))
                                      ? tr("目标位置 ← 该轴当前位置")
                                      : (k == QLatin1String("Pvt") ? tr("追加当前轴位置（速度和时间填 0）")
                                                                   : tr("追加当前轴位置"));
        addBtn(teachText, [this, notReady, k] {
            QVector<double> j; double c[3]; QVector<QString> u;
            if (!readSnapshot(&j, c, &u)) return notReady();
            const int ax = m_node->get(QStringLiteral("axis")).toInt();
            if (ax < 0 || ax >= j.size())
                return;
            const QString num = fmtNum(j[ax], ax < u.size() && u[ax] == QLatin1String("rad") ? 4 : 3);
            if (k == QLatin1String("MoveAbs") || k == QLatin1String("MoveT"))
                m_node->set(QStringLiteral("pos"), num);
            else {
                QString cur = m_node->get(QStringLiteral("points"));
                if (!cur.isEmpty() && !cur.endsWith(QLatin1Char('\n')))
                    cur += QLatin1Char('\n');
                if (k == QLatin1String("Pvt"))
                    cur += num + QStringLiteral(", 0, 0");
                else
                    cur += num;
                m_node->set(QStringLiteral("points"), cur);
            }
        });
    } else if (k == QLatin1String("MoveJoints")) {
        addBtn(tr("各轴目标 ← 所有轴当前位置"), [this, notReady] {
            QVector<double> j; double c[3]; QVector<QString> u;
            if (!readSnapshot(&j, c, &u)) return notReady();
            QStringList parts;
            for (int i = 0; i < j.size(); ++i)
                parts << fmtNum(j[i], i < u.size() && u[i] == QLatin1String("rad") ? 4 : 3);
            m_node->set(QStringLiteral("joints"), parts.join(QStringLiteral(", ")));
        });
    } else if (k == QLatin1String("Line") || k == QLatin1String("PathLine")) {
        addBtn(tr("终点 ← 当前位姿"), [this, notReady] {
            double c[3];
            double abc[3];
            if (!readSnapshot(nullptr, c, nullptr, abc)) return notReady();
            m_node->set(QStringLiteral("endMode"), QStringLiteral("0"));
            m_node->set(QStringLiteral("ex"), fmtNum(c[0], 3));
            m_node->set(QStringLiteral("ey"), fmtNum(c[1], 3));
            m_node->set(QStringLiteral("ez"), fmtNum(c[2], 3));
            m_node->set(QStringLiteral("ea"), fmtNum(abc[0], 2));
            m_node->set(QStringLiteral("eb"), fmtNum(abc[1], 2));
            m_node->set(QStringLiteral("ec"), fmtNum(abc[2], 2));
        });
        if (k == QLatin1String("Line"))
            addBtn(tr("起点 ← 当前位姿"), [this, notReady] {
                double c[3];
                double abc[3];
                if (!readSnapshot(nullptr, c, nullptr, abc)) return notReady();
                m_node->set(QStringLiteral("startMode"), QStringLiteral("1"));
                m_node->set(QStringLiteral("sx"), fmtNum(c[0], 3));
                m_node->set(QStringLiteral("sy"), fmtNum(c[1], 3));
                m_node->set(QStringLiteral("sz"), fmtNum(c[2], 3));
                m_node->set(QStringLiteral("sa"), fmtNum(abc[0], 2));
                m_node->set(QStringLiteral("sb"), fmtNum(abc[1], 2));
                m_node->set(QStringLiteral("sc"), fmtNum(abc[2], 2));
            });
    } else if (poseBlock) {
        addBtn(tr("起点 ← 当前位置"), [this, fillPose] {
            fillPose('s', "startMode", QStringLiteral("1"));
        });
        if (k != QLatin1String("Helix"))
            addBtn(tr("终点 ← 当前位置"), [this, fillPose] {
                fillPose('e', "endMode", QStringLiteral("0"));
            });
        if (k == QLatin1String("ArcVia"))
            addBtn(tr("经过点 ← 当前位置"), [this, fillPose] { fillPose('w', nullptr, QString()); });
        if (k == QLatin1String("ArcCenter") || k == QLatin1String("Helix"))
            addBtn(tr("圆心 ← 当前位置"), [this, notReady] {
                double c[3];
                if (!readSnapshot(nullptr, c, nullptr))
                    return notReady();
                m_node->set(QStringLiteral("ox"), fmtNum(c[0], 3));
                m_node->set(QStringLiteral("oy"), fmtNum(c[1], 3));
                m_node->set(QStringLiteral("oz"), fmtNum(c[2], 3));
            });
    } else if (k == QLatin1String("CartSpline")) {
        addBtn(tr("追加当前位姿"), [this, notReady] {
            double c[3];
            double abc[3];
            if (!readSnapshot(nullptr, c, nullptr, abc))
                return notReady();
            QString cur = m_node->get(QStringLiteral("points"));
            if (!cur.isEmpty() && !cur.endsWith(QLatin1Char('\n')))
                cur += QLatin1Char('\n');
            cur += QStringLiteral("%1, %2, %3, %4, %5, %6")
                       .arg(fmtNum(c[0], 3), fmtNum(c[1], 3), fmtNum(c[2], 3),
                            fmtNum(abc[0], 2), fmtNum(abc[1], 2), fmtNum(abc[2], 2));
            m_node->set(QStringLiteral("points"), cur);
        });
    } else if (k == QLatin1String("Limits")) {
        addBtn(tr("读取该轴当前限幅"), [this, notReady] {
            if (!m_session || !m_session->hasMachine()) return notReady();
            const int ax = m_node->get(QStringLiteral("axis")).toInt();
            QPointer<FlowProps> self(this);
            m_session->post([self, ax] {
                if (!self || !self->m_session)
                    return;
                double v = 0, a = 0, jk = 0;
                const bool ok = self->m_session->getAxisLimits(ax, v, a, jk);
                QMetaObject::invokeMethod(self, [self, ok, v, a, jk] {
                    if (!self || !ok || !self->m_node)
                        return;
                    self->m_node->set(QStringLiteral("vmax"), fmtNum(v, 4));
                    self->m_node->set(QStringLiteral("amax"), fmtNum(a, 4));
                    self->m_node->set(QStringLiteral("jerk"), fmtNum(jk, 4));
                }, Qt::QueuedConnection);
            });
        });
    }
    lay->addWidget(box);
}
