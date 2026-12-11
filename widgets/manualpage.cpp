#include "manualpage.h"

#include "core/robot_session.h"
#include "icons.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFontDatabase>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

using namespace etcapp;

namespace {

QString gnum(double v)
{
    return QString::number(v, 'g', 10);
}

QString listOf(const QVector<double> &v)
{
    QStringList s;
    for (double d : v)
        s << gnum(d);
    return s.join(QStringLiteral(", "));
}

QDoubleSpinBox *makeSpin(double min, double max, int decimals, double value,
                         const QString &suffix = QString(), int minWidth = 92)
{
    auto *s = new QDoubleSpinBox;
    s->setRange(min, max);
    s->setDecimals(decimals);
    s->setValue(value);
    s->setAlignment(Qt::AlignRight);
    s->setKeyboardTracking(false);
    s->setButtonSymbols(QAbstractSpinBox::NoButtons);
    s->setMinimumWidth(minWidth);
    if (!suffix.isEmpty())
        s->setSuffix(QStringLiteral(" ") + suffix);
    return s;
}

QLabel *makeLabel(const QString &text, const char *objectName = nullptr)
{
    auto *l = new QLabel(text);
    if (objectName)
        l->setObjectName(QLatin1String(objectName));
    return l;
}

void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
}

QPushButton *makeButton(const QString &text, const QString &role = QString(),
                        icons::Id icon = icons::IdCount)
{
    auto *b = new QPushButton(text);
    if (!role.isEmpty())
        b->setProperty("role", role);
    if (icon != icons::IdCount) {
        QColor n(0x4B, 0x5B, 0x6E);
        if (role == QLatin1String("primary"))
            n = Qt::white;
        b->setIcon(icons::make(icon, n, role == QLatin1String("primary") ? QColor(Qt::white) : QColor(0x1F, 0x5F, 0xA8)));
        b->setIconSize(QSize(16, 16));
    }
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

} // namespace

// ============================================================ 构建

ManualPage::ManualPage(RobotSession *session, QWidget *parent) : QWidget(parent), m_session(session)
{
    setObjectName(QStringLiteral("manualPage"));
    buildUi();

    connect(m_session, &RobotSession::phaseChanged, this, &ManualPage::onPhase);
    connect(m_session, &RobotSession::snapshotUpdated, this, &ManualPage::onSnapshot);
    connect(m_session, &RobotSession::limitsUpdated, this, &ManualPage::onLimits);

    // Esc：立即停止点动（不是急停）
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, [this] {
        stopAllJogs();
        m_session->stopJog();
    });

    setMotionEnabled(false, false);
    refreshReadiness();
}

QFrame *ManualPage::makeCard(const QString &title, QVBoxLayout **body, QWidget **titleExtra)
{
    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("card"));
    auto *v = new QVBoxLayout(card);
    v->setContentsMargins(14, 10, 14, 12);
    v->setSpacing(8);
    auto *head = new QHBoxLayout;
    head->setSpacing(8);
    head->addWidget(makeLabel(title, "cardTitle"));
    head->addStretch(1);
    if (titleExtra) {
        auto *extra = new QWidget;
        auto *eh = new QHBoxLayout(extra);
        eh->setContentsMargins(0, 0, 0, 0);
        eh->setSpacing(6);
        head->addWidget(extra);
        *titleExtra = extra;
    }
    v->addLayout(head);
    *body = v;
    return card;
}

void ManualPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ---------------- 就绪条
    auto *bar = new QFrame;
    bar->setObjectName(QStringLiteral("pageHeader"));
    auto *bh = new QHBoxLayout(bar);
    bh->setContentsMargins(14, 8, 14, 8);
    bh->setSpacing(6);
    auto makeStep = [&](const QString &t) {
        auto *l = makeLabel(t, "stepChip");
        l->setProperty("state", QStringLiteral("todo"));
        bh->addWidget(l);
        return l;
    };
    m_stepLink = makeStep(tr("① 连接机型"));
    m_stepRt = makeStep(tr("② 启动 RT"));
    m_stepEn = makeStep(tr("③ 使能"));
    m_hint = makeLabel(QString(), "hintLabel");
    bh->addSpacing(8);
    bh->addWidget(m_hint, 1);
    m_record = new QCheckBox(tr("录制到程序"));
    m_record->setToolTip(tr("勾选后，手动操作会以 Python 语句写入「程序」页"));
    connect(m_record, &QCheckBox::toggled, this, &ManualPage::recordToggled);
    bh->addWidget(m_record);
    root->addWidget(bar);

    // ---------------- 滚动区
    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("pageScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("pageContent"));
    auto *cv = new QVBoxLayout(content);
    cv->setContentsMargins(12, 12, 12, 12);
    cv->setSpacing(10);
    scroll->setWidget(content);
    root->addWidget(scroll, 1);

    QVBoxLayout *body = nullptr;

    // ======== 卡片 1：单轴控制
    m_axisCard = makeCard(tr("单轴控制"), &body);
    {
        auto *mode = new QHBoxLayout;
        mode->setSpacing(0);
        mode->addWidget(makeLabel(tr("点动方式"), "mutedLabel"));
        mode->addSpacing(8);
        m_stepGroup = new QButtonGroup(this);
        m_stepGroup->setExclusive(true);
        for (int i = 0; i < 5; ++i) {
            auto *b = new QToolButton;
            b->setCheckable(true);
            b->setObjectName(QStringLiteral("segButton"));
            b->setProperty("pos", i == 0 ? "first" : i == 4 ? "last" : "mid");
            b->setCursor(Qt::PointingHandCursor);
            m_stepGroup->addButton(b, i);
            m_stepBtns << b;
            mode->addWidget(b);
        }
        m_stepBtns[0]->setChecked(true);
        m_stepBtns[0]->setText(tr("连续"));
        m_stepBtns[0]->setToolTip(tr("按住 − / ＋ 持续运动，松开即停"));
        mode->addSpacing(8);
        mode->addWidget(makeLabel(tr("步进模式下，点一次走一个步长（轴单位）"), "mutedLabel"));
        mode->addStretch(1);
        body->addLayout(mode);

        m_axisGrid = new QGridLayout;
        m_axisGrid->setHorizontalSpacing(10);
        m_axisGrid->setVerticalSpacing(6);
        body->addLayout(m_axisGrid);

        auto *btns = new QHBoxLayout;
        btns->setSpacing(8);
        m_btnMoveAll = makeButton(tr("全部轴同步移动"), QStringLiteral("primary"), icons::Play);
        m_btnMoveAll->setToolTip(tr("所有轴按各自「目标位置」同时出发（关节联动 move_joints）"));
        m_btnFill = makeButton(tr("目标 ← 当前位置"), QString(), icons::Crosshair);
        m_btnHome = makeButton(tr("回零"), QString(), icons::Home);
        m_btnHome->setToolTip(tr("控制器回零流程（SDK 回零功能仍在开发中）"));
        btns->addWidget(m_btnMoveAll);
        btns->addWidget(m_btnFill);
        btns->addStretch(1);
        btns->addWidget(m_btnHome);
        body->addLayout(btns);
        connect(m_btnMoveAll, &QPushButton::clicked, this, &ManualPage::moveAllToTargets);
        connect(m_btnFill, &QPushButton::clicked, this, &ManualPage::fillTargetsFromFeedback);
        connect(m_btnHome, &QPushButton::clicked, this, &ManualPage::doHome);
    }
    cv->addWidget(m_axisCard);

    // ======== 卡片 2：笛卡尔点动
    m_cartCard = makeCard(tr("笛卡尔点动"), &body);
    {
        auto *row = new QHBoxLayout;
        row->setSpacing(8);
        row->addWidget(makeLabel(tr("速度"), "mutedLabel"));
        m_cartSpeed = makeSpin(0.001, 5000, 3, 10.0, QStringLiteral("mm/s"));
        row->addWidget(m_cartSpeed);
        row->addSpacing(14);

        static const char *names[6] = {"X", "Y", "Z", "A", "B", "C"};
        QWidget *rotHolder = new QWidget;
        auto *rh = new QHBoxLayout(rotHolder);
        rh->setContentsMargins(0, 0, 0, 0);
        rh->setSpacing(14);
        for (int a = 0; a < 6; ++a) {
            auto *grp = new QWidget;
            auto *gh = new QHBoxLayout(grp);
            gh->setContentsMargins(0, 0, 0, 0);
            gh->setSpacing(4);
            auto *nm = makeLabel(QString::fromLatin1(names[a]), "axisBadge");
            gh->addWidget(nm);
            for (int sign : {-1, +1}) {
                auto *b = new QToolButton;
                b->setObjectName(QStringLiteral("jogButton"));
                b->setIcon(icons::make(sign < 0 ? icons::Minus : icons::Plus));
                b->setIconSize(QSize(16, 16));
                b->setToolTip(tr("按住运动，松开即停（步进模式下点一次走一步）"));
                b->setProperty("tid", QStringLiteral("cart%1%2").arg(QLatin1String(names[a]), sign < 0 ? QStringLiteral("-") : QStringLiteral("+")));
                connect(b, &QToolButton::pressed, this, [this, a, sign] { jogCartPress(a, sign, a >= 3); });
                connect(b, &QToolButton::released, this, &ManualPage::jogRelease);
                gh->addWidget(b);
                m_cartBtns << b;
            }
            if (a < 3) {
                row->addWidget(grp);
                row->addSpacing(6);
                if (a == 2)
                    m_zRow = grp;
            } else {
                rh->addWidget(grp);
            }
        }
        row->addStretch(1);
        m_showRot = new QCheckBox(tr("姿态 ABC"));
        m_showRot->setToolTip(tr("显示姿态轴点动。XYZ 直角平台没有姿态轴，无需打开。"));
        row->addWidget(m_showRot);
        body->addLayout(row);

        m_rotRow = new QWidget;
        auto *rr = new QHBoxLayout(m_rotRow);
        rr->setContentsMargins(0, 0, 0, 0);
        rr->setSpacing(8);
        rr->addWidget(makeLabel(tr("角速度"), "mutedLabel"));
        m_rotSpeed = makeSpin(0.001, 360, 3, 5.0, QStringLiteral("deg/s"));
        rr->addWidget(m_rotSpeed);
        rr->addSpacing(14);
        rr->addWidget(rotHolder);
        rr->addStretch(1);
        body->addWidget(m_rotRow);
        m_rotRow->setVisible(false);
        connect(m_showRot, &QCheckBox::toggled, m_rotRow, &QWidget::setVisible);
    }
    cv->addWidget(m_cartCard);

    // ======== 卡片 3：直线插补
    m_lineCard = makeCard(tr("直线插补"), &body);
    {
        auto *g = new QGridLayout;
        g->setHorizontalSpacing(8);
        g->setVerticalSpacing(8);
        const char *axn[6] = {"X", "Y", "Z", "A", "B", "C"};
        const char *unit[6] = {"mm", "mm", "mm", "度", "度", "度"};
        for (int i = 0; i < 6; ++i) {
            auto *h = makeLabel(QString::fromLatin1(axn[i]) + tr(" (%1)").arg(QString::fromUtf8(unit[i])), "gridHeader");
            h->setAlignment(Qt::AlignRight);
            g->addWidget(h, 0, 2 + i);
        }
        m_startCurrent = new QRadioButton(tr("起点：当前位置"));
        m_startManual = new QRadioButton(tr("起点：指定"));
        m_startCurrent->setChecked(true);
        m_startCurrent->setToolTip(tr("从当前指令位置出发（推荐）。SDK 不会自己读取当前位置。"));
        m_startManual->setToolTip(tr("手动输入起点。若与当前位置不一致，指令会瞬间跳到起点，机器会猛冲一下。"));
        g->addWidget(m_startCurrent, 1, 0);
        g->addWidget(m_startManual, 2, 0);
        // 起点显示/输入共用一行，由「当前位置」单选决定是否可编辑
        for (int i = 0; i < 6; ++i) {
            m_start[i] = makeSpin(-1e6, 1e6, i < 3 ? 3 : 2, 0.0);
            g->addWidget(m_start[i], 1, 2 + i);
        }
        m_endAbs = new QRadioButton(tr("终点：绝对坐标"));
        m_endRel = new QRadioButton(tr("终点：增量(相对起点)"));
        m_endAbs->setChecked(true);
        g->addWidget(m_endAbs, 3, 0);
        g->addWidget(m_endRel, 4, 0);
        for (int i = 0; i < 6; ++i) {
            m_end[i] = makeSpin(-1e6, 1e6, i < 3 ? 3 : 2, 0.0);
            g->addWidget(m_end[i], 3, 2 + i);
        }
        m_btnEndFromCur = makeButton(tr("取当前位姿"), QString(), icons::Crosshair);
        g->addWidget(m_btnEndFromCur, 4, 2, 1, 3);
        g->setColumnStretch(1, 1);
        body->addLayout(g);

        auto *grp = new QButtonGroup(this);
        grp->addButton(m_startCurrent);
        grp->addButton(m_startManual);
        auto *grp2 = new QButtonGroup(this);
        grp2->addButton(m_endAbs);
        grp2->addButton(m_endRel);

        auto *sp = new QHBoxLayout;
        sp->setSpacing(8);
        sp->addWidget(makeLabel(tr("速度"), "mutedLabel"));
        m_lvmax = makeSpin(0.001, 5000, 3, 20.0, QStringLiteral("mm/s"));
        sp->addWidget(m_lvmax);
        sp->addSpacing(10);
        sp->addWidget(makeLabel(tr("加速度"), "mutedLabel"));
        m_lamax = makeSpin(0.001, 100000, 3, 200.0, QStringLiteral("mm/s²"), 110);
        sp->addWidget(m_lamax);
        sp->addSpacing(10);
        auto *jn = makeLabel(tr("加加速度 = 加速度 × 10（SDK 固定）"), "mutedLabel");
        sp->addWidget(jn, 1);
        body->addLayout(sp);

        m_linePreview = makeLabel(QString(), "previewLabel");
        body->addWidget(m_linePreview);

        auto *act = new QHBoxLayout;
        act->setSpacing(8);
        m_btnRunLine = makeButton(tr("执行直线插补"), QStringLiteral("primary"), icons::Play);
        act->addWidget(m_btnRunLine);
        act->addSpacing(16);
        m_look = new QCheckBox(tr("多段连续（前瞻）"));
        m_look->setToolTip(tr("打开后，直线先排入队列，点「结束轨迹」才开始走；段间按过渡半径平滑拐角。"));
        act->addWidget(m_look);
        m_blend = makeSpin(0.0, 1000, 2, 1.0, QStringLiteral("mm"), 80);
        m_blend->setToolTip(tr("拐角过渡半径"));
        m_blend->setEnabled(false);
        act->addWidget(m_blend);
        m_btnPathEnd = makeButton(tr("结束轨迹并开始"), QString(), icons::Step);
        m_btnPathEnd->setEnabled(false);
        act->addWidget(m_btnPathEnd);
        m_queueLabel = makeLabel(QString(), "mutedLabel");
        act->addWidget(m_queueLabel);
        act->addStretch(1);
        body->addLayout(act);

        connect(m_btnRunLine, &QPushButton::clicked, this, &ManualPage::doMoveLine);
        connect(m_btnPathEnd, &QPushButton::clicked, this, &ManualPage::doPathEnd);
        connect(m_look, &QCheckBox::toggled, this, &ManualPage::onLookaheadToggled);
        connect(m_btnEndFromCur, &QPushButton::clicked, this, [this] {
            double p[3];
            if (!poseNow(p))
                return;
            m_endAbs->setChecked(true);
            for (int i = 0; i < 3; ++i)
                m_end[i]->setValue(p[i]);
            for (int i = 0; i < 3; ++i)
                m_end[3 + i]->setValue(m_snap.abc[i]);
        });
        auto refreshPrev = [this] {
            syncLineFields();
            updateLinePreview();
        };
        for (QRadioButton *r : {m_startCurrent, m_startManual, m_endAbs, m_endRel})
            connect(r, &QRadioButton::toggled, this, refreshPrev);
        for (int i = 0; i < 6; ++i) {
            connect(m_start[i], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, refreshPrev);
            connect(m_end[i], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, refreshPrev);
        }
        connect(m_lvmax, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, refreshPrev);
        connect(m_lamax, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, refreshPrev);
    }
    cv->addWidget(m_lineCard);

    // ======== 卡片 4：运动参数
    QWidget *extra = nullptr;
    m_limitCard = makeCard(tr("运动参数（轴限幅）"), &body, &extra);
    {
        m_btnReadLim = makeButton(tr("读取"), QString(), icons::Refresh);
        m_btnApplyLim = makeButton(tr("应用"), QStringLiteral("primary"), icons::Download);
        extra->layout()->addWidget(m_btnReadLim);
        extra->layout()->addWidget(m_btnApplyLim);

        body->addWidget(makeLabel(
            tr("决定单轴定位、关节联动的速度，以及点动的加速度。写入控制器后立即生效，重新打开机型后恢复为机型文件里的值。"
               "直线插补的速度在上方「直线插补」里单独设置。"),
            "mutedLabel"));
        static_cast<QLabel *>(body->itemAt(body->count() - 1)->widget())->setWordWrap(true);

        m_limitWarn = makeLabel(QString(), "warnLabel");
        m_limitWarn->setWordWrap(true);
        m_limitWarn->hide();
        body->addWidget(m_limitWarn);

        m_limitGrid = new QGridLayout;
        m_limitGrid->setHorizontalSpacing(10);
        m_limitGrid->setVerticalSpacing(6);
        body->addLayout(m_limitGrid);

        auto *lb = new QHBoxLayout;
        lb->setSpacing(8);
        m_btnDebugLim = makeButton(tr("调试限速"), QString(), icons::Gauge);
        m_btnDebugLim->setToolTip(tr("一键降到安全的调试值（平移轴 100 mm/s、500 mm/s²；旋转轴 1 rad/s、5 rad/s²），并写入控制器"));
        m_btnRestoreLim = makeButton(tr("恢复机型值"), QString(), icons::Reset);
        m_btnRestoreLim->setToolTip(tr("恢复为连接后首次读到的值（机型文件里的原值）"));
        lb->addWidget(m_btnDebugLim);
        lb->addWidget(m_btnRestoreLim);
        lb->addStretch(1);
        body->addLayout(lb);
        connect(m_btnReadLim, &QPushButton::clicked, this, [this] { readLimits(false); });
        connect(m_btnApplyLim, &QPushButton::clicked, this, &ManualPage::applyLimits);
        connect(m_btnDebugLim, &QPushButton::clicked, this, &ManualPage::applyDebugLimits);
        connect(m_btnRestoreLim, &QPushButton::clicked, this, &ManualPage::restoreMachineLimits);
    }
    cv->addWidget(m_limitCard);
    cv->addStretch(1);

    // 测试/自动化用的控件标识（不影响样式）
    m_btnRunLine->setProperty("tid", "runline");
    m_startManual->setProperty("tid", "startManual");
    m_startCurrent->setProperty("tid", "startCurrent");
    m_endRel->setProperty("tid", "endRel");
    m_endAbs->setProperty("tid", "endAbs");
    m_lvmax->setProperty("tid", "lvmax");
    m_lamax->setProperty("tid", "lamax");
    m_look->setProperty("tid", "look");
    m_btnPathEnd->setProperty("tid", "pathend");
    m_btnDebugLim->setProperty("tid", "debuglim");
    m_btnRestoreLim->setProperty("tid", "restorelim");
    m_btnReadLim->setProperty("tid", "readlim");
    m_btnApplyLim->setProperty("tid", "applylim");
    m_btnMoveAll->setProperty("tid", "moveall");
    for (int i = 0; i < 6; ++i) {
        m_start[i]->setProperty("tid", QStringLiteral("start%1").arg(i));
        m_end[i]->setProperty("tid", QStringLiteral("end%1").arg(i));
    }
    for (int i = 1; i < m_stepBtns.size(); ++i)
        m_stepBtns[i]->setProperty("tid", QStringLiteral("step%1").arg(i));
    m_stepBtns[0]->setProperty("tid", "step0");

    // 数值框滚轮保护：不聚焦时不改值，滚轮转给滚动区
    for (QDoubleSpinBox *s : findChildren<QDoubleSpinBox *>()) {
        s->setFocusPolicy(Qt::StrongFocus);
        s->installEventFilter(this);
    }
    updateLinePreview();
}

bool ManualPage::eventFilter(QObject *obj, QEvent *ev)
{
    if (ev->type() == QEvent::Wheel) {
        if (auto *sb = qobject_cast<QAbstractSpinBox *>(obj)) {
            if (!sb->hasFocus()) {
                if (QWidget *p = sb->parentWidget())
                    QApplication::sendEvent(p, ev);
                return true;
            }
        }
    }
    return QWidget::eventFilter(obj, ev);
}

// ============================================================ 轴行重建

QString ManualPage::axisName(int i) const
{
    static const char *xyz = "XYZ";
    if (m_snap.isCartesianStage() && i < 3)
        return QString(QLatin1Char(xyz[i]));
    return QStringLiteral("J%1").arg(i + 1);
}

QString ManualPage::axisUnit(int i) const
{
    return i < m_snap.units.size() && !m_snap.units[i].isEmpty() ? m_snap.units[i] : QStringLiteral("rad");
}

void ManualPage::rebuildAxes(const Snapshot &snap)
{
    m_snap = snap;
    stopAllJogs();
    auto clearGrid = [](QGridLayout *g) {
        while (QLayoutItem *it = g->takeAt(0)) {
            if (QWidget *w = it->widget())
                w->deleteLater();
            delete it;
        }
    };
    clearGrid(m_axisGrid);
    clearGrid(m_limitGrid);
    m_rows.clear();
    m_limRows.clear();
    m_limitsLoaded = false;
    m_limitsBusy = false;
    m_autoLimits = true;

    const int n = qMax(snap.axes, snap.joints.size());
    m_axes = n;

    // 步进量：平移轴 mm，旋转轴 rad
    const bool rad0 = n > 0 && axisUnit(0) == QLatin1String("rad");
    const double base[4] = {0.01, 0.1, 1.0, 10.0};
    for (int i = 0; i < 4; ++i) {
        m_steps[i] = rad0 ? base[i] * 0.1 : base[i];
        m_stepBtns[i + 1]->setText(QString::number(m_steps[i]));
        m_stepBtns[i + 1]->setToolTip(tr("步进：每次 %1 %2").arg(m_steps[i]).arg(rad0 ? QStringLiteral("rad") : QStringLiteral("mm")));
    }

    // ---- 单轴表头
    const QStringList heads = {tr("轴"), tr("反馈位置"), tr("点动"), tr("点动速度"), tr("目标位置"), QString()};
    for (int c = 0; c < heads.size(); ++c) {
        auto *h = makeLabel(heads[c], "gridHeader");
        if (c == 1 || c == 3 || c == 4)
            h->setAlignment(Qt::AlignRight);
        m_axisGrid->addWidget(h, 0, c);
    }
    m_axisGrid->setColumnStretch(1, 1);

    for (int i = 0; i < n; ++i) {
        AxisRow r;
        const QString unit = axisUnit(i);
        const bool rad = unit == QLatin1String("rad");
        const int dec = rad ? 4 : 3;
        r.name = makeLabel(QStringLiteral("<b>%1</b>&nbsp;<span style='color:#8A96A3'>轴%2</span>").arg(axisName(i)).arg(i));
        r.name->setTextFormat(Qt::RichText);
        r.feedback = makeLabel(QStringLiteral("—"), "positionLabel");
        r.feedback->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        r.minus = new QToolButton;
        r.plus = new QToolButton;
        for (QToolButton *b : {r.minus, r.plus}) {
            b->setObjectName(QStringLiteral("jogButton"));
            b->setIconSize(QSize(16, 16));
            b->setToolTip(tr("连续模式：按住运动，松开即停；步进模式：点一次走一步"));
        }
        r.minus->setIcon(icons::make(icons::Minus));
        r.plus->setIcon(icons::make(icons::Plus));
        auto *jog = new QWidget;
        auto *jh = new QHBoxLayout(jog);
        jh->setContentsMargins(0, 0, 0, 0);
        jh->setSpacing(4);
        jh->addWidget(r.minus);
        jh->addWidget(r.plus);
        r.jogSpeed = makeSpin(0.0001, 1e5, rad ? 4 : 3, rad ? 0.2 : 10.0, unit + QStringLiteral("/s"), 96);
        r.jogSpeed->setToolTip(tr("点动速度。受「运动参数」里的最大速度约束。"));
        r.target = makeSpin(-1e6, 1e6, dec, 0.0, unit, 96);
        r.go = makeButton(tr("移动"), QStringLiteral("small"));
        r.go->setToolTip(tr("单轴绝对定位到「目标位置」，速度/加速度见下方「运动参数」"));
        r.jogSpeed->setFocusPolicy(Qt::StrongFocus);
        r.target->setFocusPolicy(Qt::StrongFocus);
        r.jogSpeed->installEventFilter(this);
        r.target->installEventFilter(this);

        r.minus->setProperty("tid", QStringLiteral("jog%1-").arg(i));
        r.plus->setProperty("tid", QStringLiteral("jog%1+").arg(i));
        r.jogSpeed->setProperty("tid", QStringLiteral("jogspd%1").arg(i));
        r.target->setProperty("tid", QStringLiteral("target%1").arg(i));
        r.go->setProperty("tid", QStringLiteral("go%1").arg(i));
        m_axisGrid->addWidget(r.name, i + 1, 0);
        m_axisGrid->addWidget(r.feedback, i + 1, 1);
        m_axisGrid->addWidget(jog, i + 1, 2);
        m_axisGrid->addWidget(r.jogSpeed, i + 1, 3);
        m_axisGrid->addWidget(r.target, i + 1, 4);
        m_axisGrid->addWidget(r.go, i + 1, 5);

        connect(r.minus, &QToolButton::pressed, this, [this, i] { jogAxisPress(i, -1); });
        connect(r.plus, &QToolButton::pressed, this, [this, i] { jogAxisPress(i, +1); });
        connect(r.minus, &QToolButton::released, this, &ManualPage::jogRelease);
        connect(r.plus, &QToolButton::released, this, &ManualPage::jogRelease);
        connect(r.go, &QPushButton::clicked, this, [this, i] { moveAbsAxis(i); });
        m_rows << r;
    }

    // ---- 运动参数表
    const QStringList lh = {tr("轴"), tr("最大速度"), tr("最大加速度"), tr("最大加加速度")};
    for (int c = 0; c < lh.size(); ++c) {
        auto *h = makeLabel(lh[c], "gridHeader");
        if (c > 0)
            h->setAlignment(Qt::AlignRight);
        m_limitGrid->addWidget(h, 0, c);
    }
    for (int i = 0; i < n; ++i) {
        LimitRow r;
        const QString u = axisUnit(i);
        r.name = makeLabel(QStringLiteral("<b>%1</b>&nbsp;<span style='color:#8A96A3'>[%2]</span>").arg(axisName(i), u));
        r.name->setTextFormat(Qt::RichText);
        r.vmax = makeSpin(0.0, 1e6, 3, 0.0, u + QStringLiteral("/s"), 110);
        r.amax = makeSpin(0.0, 1e7, 3, 0.0, u + QStringLiteral("/s²"), 110);
        r.jerk = makeSpin(0.0, 1e8, 3, 0.0, u + QStringLiteral("/s³"), 110);
        for (QDoubleSpinBox *s : {r.vmax, r.amax, r.jerk}) {
            s->setFocusPolicy(Qt::StrongFocus);
            s->installEventFilter(this);
        }
        r.vmax->setProperty("tid", QStringLiteral("limv%1").arg(i));
        r.amax->setProperty("tid", QStringLiteral("lima%1").arg(i));
        r.jerk->setProperty("tid", QStringLiteral("limj%1").arg(i));
        m_limitGrid->addWidget(r.name, i + 1, 0);
        m_limitGrid->addWidget(r.vmax, i + 1, 1);
        m_limitGrid->addWidget(r.amax, i + 1, 2);
        m_limitGrid->addWidget(r.jerk, i + 1, 3);
        m_limRows << r;
    }
    m_limitGrid->setColumnStretch(0, 1);

    if (m_zRow)
        m_zRow->setVisible(n >= 3);
    m_limitWarn->hide();
    refreshLimitWarning();
}

// ============================================================ 状态刷新

void ManualPage::onPhase(SessionPhase phase)
{
    m_phase = phase;
    if (phase != SessionPhase::Running) {
        m_limitsLoaded = false;
        m_limitsBusy = false;
        m_autoLimits = true;
    }
    m_cartStale = true; // 会话状态变化后（含脚本跑完重新接回），内部位姿不可信
    if (phase == SessionPhase::Disconnected) {
        m_haveSnap = false;
        m_snap = Snapshot();
        m_unitSig.clear();
        m_queued = 0;
        m_queueLabel->clear();
        stopAllJogs();
    }
    if (phase != SessionPhase::Running)
        m_ready = false;
    setMotionEnabled(m_ready, phase == SessionPhase::Running);
    refreshReadiness();
}

void ManualPage::onSnapshot(const Snapshot &snap)
{
    // 轴数 / 单位变化 → 重建
    QString sig = QString::number(qMax(snap.axes, snap.joints.size()));
    for (const QString &u : snap.units)
        sig += QLatin1Char('|') + u;
    if (sig != m_unitSig) {
        m_unitSig = sig;
        rebuildAxes(snap);
    }
    m_snap = snap;
    m_haveSnap = true;

    // 反馈位置
    for (int i = 0; i < m_rows.size(); ++i) {
        const bool rad = axisUnit(i) == QLatin1String("rad");
        const double v = i < snap.joints.size() ? snap.joints[i] : 0.0;
        m_rows[i].feedback->setText(QStringLiteral("%1 %2")
                                        .arg(QString::number(std::fabs(v) < 5e-5 ? 0.0 : v, 'f', rad ? 4 : 3), axisUnit(i)));
    }

    const bool running = m_phase == SessionPhase::Running;
    const bool ready = running && snap.enabled() && !snap.fault() && snap.state != 5;
    if (ready != m_ready) {
        m_ready = ready;
        if (!ready)
            stopAllJogs();
        setMotionEnabled(ready, running);
    }

    if (running && !m_limitsLoaded && !m_limitsBusy && m_autoLimits)
        readLimits(true);

    syncLineFields();
    updateLinePreview();
    refreshReadiness();
}

void ManualPage::setMotionEnabled(bool ready, bool running)
{
    m_axisCard->setEnabled(ready);
    m_cartCard->setEnabled(ready);
    m_lineCard->setEnabled(ready);
    m_limitCard->setEnabled(running);
}

void ManualPage::refreshReadiness()
{
    auto setStep = [](QLabel *l, const char *state) {
        l->setProperty("state", QLatin1String(state));
        repolish(l);
    };
    const bool opened = m_phase == SessionPhase::Opened || m_phase == SessionPhase::Running;
    const bool running = m_phase == SessionPhase::Running;
    const bool fault = m_haveSnap && (m_snap.fault() || m_snap.state == 5);
    const bool enabled = running && m_haveSnap && m_snap.enabled() && !fault;

    setStep(m_stepLink, opened ? "done" : "active");
    setStep(m_stepRt, running ? "done" : opened ? "active" : "todo");
    setStep(m_stepEn, enabled ? "done" : fault ? "bad" : running ? "active" : "todo");

    QString hint;
    QString level = QStringLiteral("info");
    if (!opened) {
        hint = tr("下一步：在功能区「控制器」页连接网关并打开机型");
    } else if (!running) {
        hint = tr("下一步：启动 RT（实时线程）");
    } else if (fault) {
        hint = tr("控制器处于故障 / 急停状态：请先「清故障」，再「使能」");
        level = QStringLiteral("bad");
    } else if (!enabled) {
        hint = tr("下一步：使能驱动器");
    } else {
        hint = tr("就绪。运动前请确认行程内无障碍；Esc 可立即停止点动");
        level = QStringLiteral("ok");
    }
    m_hint->setText(hint);
    m_hint->setProperty("level", level);
    repolish(m_hint);
}

bool ManualPage::poseNow(double out[3])
{
    if (!m_haveSnap) {
        if (!m_session->hasMachine())
            return false;
        m_snap = m_session->lastSnapshot();
    }
    m_snap.cartesianPose(out);
    return true;
}

// ============================================================ 点动 / 单轴

void ManualPage::jogAxisPress(int axis, int sign)
{
    if (!m_ready || axis < 0 || axis >= m_rows.size())
        return;
    const int mode = m_stepGroup->checkedId();
    if (mode > 0) {
        const double d = sign * m_steps[mode - 1];
        m_cartStale = true;
        if (m_session->moveRel(axis, d))
            Q_EMIT motionRecorded(QStringLiteral("r.move_rel(%1, %2)").arg(axis).arg(gnum(d)));
        return;
    }
    const double spd = m_rows[axis].jogSpeed->value();
    if (spd <= 0.0)
        return;
    m_cartStale = true;
    if (m_session->jogAxis(axis, sign * spd)) {
        m_jogAxis = axis;
        Q_EMIT motionRecorded(QStringLiteral("r.jog_axis(%1, %2)").arg(axis).arg(gnum(sign * spd)));
    }
}

void ManualPage::jogCartPress(int axis, int sign, bool rotation)
{
    if (!m_ready)
        return;
    const int mode = m_stepGroup->checkedId();
    if (mode > 0 && !rotation) {
        // 步进：沿该轴走一小段直线（起点 = 当前位置）
        const Snapshot pre = m_haveSnap ? m_snap : m_session->lastSnapshot();
        if (pre.state != 0 || pre.busy())
            return;
        if (!ensureCartSync())
            return;
        double cur[3];
        if (!poseNow(cur))
            return;
        QVector<double> s{cur[0], cur[1], cur[2], pre.abc[0], pre.abc[1], pre.abc[2]};
        QVector<double> e = s;
        e[axis] += sign * m_steps[mode - 1];
        const double v = m_lvmax->value(), a = m_lamax->value();
        if (m_session->moveLine(s, e, v, a))
            Q_EMIT motionRecorded(QStringLiteral("r.move_line([%1], [%2], %3, %4)")
                                      .arg(listOf(s), listOf(e), gnum(v), gnum(a)));
        return;
    }
    const double spd = rotation ? m_rotSpeed->value() : m_cartSpeed->value();
    double v[6] = {0, 0, 0, 0, 0, 0};
    v[axis] = sign * spd;
    if (m_session->jogCart(v[0], v[1], v[2], v[3], v[4], v[5])) {
        m_jogCart = true;
        Q_EMIT motionRecorded(QStringLiteral("r.jog_cart(%1, %2, %3, %4, %5, %6)")
                                  .arg(gnum(v[0]), gnum(v[1]), gnum(v[2]), gnum(v[3]), gnum(v[4]), gnum(v[5])));
    }
}

void ManualPage::jogRelease()
{
    if (m_jogAxis >= 0) {
        const int ax = m_jogAxis;
        m_jogAxis = -1;
        if (m_session->jogAxis(ax, 0.0))
            Q_EMIT motionRecorded(QStringLiteral("r.jog_axis(%1, 0)").arg(ax));
    }
    if (m_jogCart) {
        m_jogCart = false;
        if (m_session->jogCart(0, 0, 0, 0, 0, 0))
            Q_EMIT motionRecorded(QStringLiteral("r.jog_cart(0, 0, 0, 0, 0, 0)"));
    }
}

void ManualPage::stopAllJogs()
{
    if ((m_jogAxis >= 0 || m_jogCart) && m_session->hasMachine())
        jogRelease();
    m_jogAxis = -1;
    m_jogCart = false;
}

void ManualPage::hideEvent(QHideEvent *e)
{
    stopAllJogs(); // 切走页面时，按住的点动必须停
    QWidget::hideEvent(e);
}

void ManualPage::changeEvent(QEvent *e)
{
    if (e->type() == QEvent::ActivationChange && !isActiveWindow())
        stopAllJogs(); // 窗口失焦后收不到 released，必须主动停
    QWidget::changeEvent(e);
}

void ManualPage::moveAbsAxis(int axis)
{
    if (!m_ready || axis < 0 || axis >= m_rows.size())
        return;
    const double pos = m_rows[axis].target->value();
    m_cartStale = true;
    if (m_session->moveAbs(axis, pos))
        Q_EMIT motionRecorded(QStringLiteral("r.move_abs(%1, %2)").arg(axis).arg(gnum(pos)));
}

void ManualPage::moveAllToTargets()
{
    if (!m_ready)
        return;
    QVector<double> pos;
    for (const AxisRow &r : m_rows)
        pos << r.target->value();
    m_cartStale = true;
    if (m_session->moveJoints(pos))
        Q_EMIT motionRecorded(QStringLiteral("r.move_joints([%1])").arg(listOf(pos)));
}

void ManualPage::fillTargetsFromFeedback()
{
    if (!m_session->hasMachine())
        return;
    const Snapshot s = m_haveSnap ? m_snap : m_session->lastSnapshot();
    for (int i = 0; i < m_rows.size() && i < s.joints.size(); ++i)
        m_rows[i].target->setValue(s.joints[i]);
}

void ManualPage::doHome()
{
    if (!m_ready)
        return;
    m_cartStale = true;
    if (m_session->home())
        Q_EMIT motionRecorded(QStringLiteral("r.home()"));
}

void ManualPage::setRecordChecked(bool on)
{
    QSignalBlocker b(m_record);
    m_record->setChecked(on);
}

// ============================================================ 直线插补

void ManualPage::syncLineFields()
{
    const bool stage = m_snap.isCartesianStage();
    const bool lookCont = m_look->isChecked() && m_queued > 0;

    // 非 XYZ 直角机型拿不到可靠的当前位姿 → 只能手动指定起点
    m_startCurrent->setEnabled(stage && !lookCont);
    if (!stage && m_haveSnap && m_startCurrent->isChecked())
        m_startManual->setChecked(true);
    m_startManual->setEnabled(!lookCont);

    const bool follow = lookCont || m_startCurrent->isChecked();
    double p[3];
    m_snap.cartesianPose(p);
    double cur6[6] = {p[0], p[1], p[2], m_snap.abc[0], m_snap.abc[1], m_snap.abc[2]};
    for (int i = 0; i < 6; ++i) {
        m_start[i]->setReadOnly(follow);
        if (follow) {
            const double v = lookCont ? m_queueEnd[i] : cur6[i];
            if (std::fabs(m_start[i]->value() - v) > 5e-4) {
                QSignalBlocker b(m_start[i]);
                m_start[i]->setValue(v);
            }
        }
    }
    const int vis = m_snap.axes >= 3 || !m_haveSnap ? 3 : qMax(2, m_snap.axes);
    for (int i = 0; i < 6; ++i) {
        const bool on = i >= 3 || i < vis;
        m_start[i]->setEnabled(on);
        m_end[i]->setEnabled(on);
    }
    m_queueLabel->setText(m_queued > 0 ? tr("已排队 %1 段").arg(m_queued) : QString());
}

void ManualPage::updateLinePreview()
{
    double s[6], e[6];
    for (int i = 0; i < 6; ++i) {
        s[i] = m_start[i]->value();
        e[i] = m_endRel->isChecked() ? s[i] + m_end[i]->value() : m_end[i]->value();
    }
    const double L = std::sqrt(std::pow(e[0] - s[0], 2) + std::pow(e[1] - s[1], 2) + std::pow(e[2] - s[2], 2));
    const double ang = std::sqrt(std::pow(e[3] - s[3], 2) + std::pow(e[4] - s[4], 2) + std::pow(e[5] - s[5], 2));
    const double v = m_lvmax->value(), a = m_lamax->value();
    if ((L < 1e-9 && ang < 1e-6) || v <= 0 || a <= 0) {
        m_linePreview->setText(tr("距离 0 mm"));
        return;
    }
    const double path = std::max(L, ang); // 与控制器一致：1 度按 1 毫米计入路程
    const double t = path >= v * v / a ? path / v + v / a : 2.0 * std::sqrt(path / a);
    m_linePreview->setText(tr("终点 (%1, %2, %3, %4, %5, %6) · 距离 %7 mm · 姿态 %8 ° · 约 %9 s")
                               .arg(e[0], 0, 'f', 3).arg(e[1], 0, 'f', 3).arg(e[2], 0, 'f', 3)
                               .arg(e[3], 0, 'f', 2).arg(e[4], 0, 'f', 2).arg(e[5], 0, 'f', 2)
                               .arg(L, 0, 'f', 3).arg(ang, 0, 'f', 2).arg(t, 0, 'f', 2));
}

void ManualPage::doMoveLine()
{
    if (!m_ready)
        return;
    const bool lookOn = m_look->isChecked();
    const Snapshot pre = m_haveSnap ? m_snap : m_session->lastSnapshot();
    // 先判忙，再重同步（重同步只在空闲时做，避免干扰正在进行的运动）
    if (!lookOn && (pre.state != 0 || pre.busy())) {
        QMessageBox::information(this, tr("直线插补"), tr("上一段运动尚未结束，请等它走完再发。"));
        return;
    }
    if (!(lookOn && m_queued > 0) && !ensureCartSync())
        return;
    double cur[3];
    if (!poseNow(cur))
        return;
    const bool lookCont = lookOn && m_queued > 0;
    const bool stage = m_snap.isCartesianStage();
    const Snapshot snap = m_haveSnap ? m_snap : m_session->lastSnapshot();

    double s[6], e[6];
    const double cur6[6] = {cur[0], cur[1], cur[2], snap.abc[0], snap.abc[1], snap.abc[2]};
    for (int i = 0; i < 6; ++i) {
        if (lookCont)
            s[i] = m_queueEnd[i];
        else if (m_startCurrent->isChecked())
            s[i] = cur6[i];
        else
            s[i] = m_start[i]->value();
        e[i] = m_endRel->isChecked() ? s[i] + m_end[i]->value() : m_end[i]->value();
    }

    const double vmax = m_lvmax->value(), amax = m_lamax->value();
    if (vmax <= 0 || amax <= 0)
        return;

    // 起点与当前位置不一致：指令会在一个周期内跳到起点
    if (!lookCont && stage) {
        const double jump = std::sqrt(std::pow(s[0] - cur[0], 2) + std::pow(s[1] - cur[1], 2) + std::pow(s[2] - cur[2], 2));
        if (jump > 0.5) {
            const auto r = QMessageBox::warning(
                this, tr("起点与当前位置不一致"),
                tr("指定的起点距离当前位置 %1 mm。\n\n"
                   "SDK 不会从当前位置平滑过渡：指令会在一个周期内直接跳到起点，驱动器将以最大能力追赶，"
                   "机器会猛冲一下。\n\n是否仍然执行？")
                    .arg(jump, 0, 'f', 2),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (r != QMessageBox::Yes)
                return;
        }
    }

    const QVector<double> sv{s[0], s[1], s[2], s[3], s[4], s[5]};
    const QVector<double> ev{e[0], e[1], e[2], e[3], e[4], e[5]};
    if (!m_session->moveLine(sv, ev, vmax, amax))
        return;
    Q_EMIT motionRecorded(QStringLiteral("r.move_line([%1], [%2], %3, %4)")
                              .arg(listOf(sv), listOf(ev), gnum(vmax), gnum(amax)));
    if (lookOn) {
        ++m_queued;
        for (int i = 0; i < 6; ++i)
            m_queueEnd[i] = e[i];
        syncLineFields();
    }
}

bool ManualPage::ensureCartSync()
{
    if (!m_cartStale)
        return true;
    if (!m_session->resyncCartesian())
        return false;
    m_cartStale = false;
    return true;
}

void ManualPage::onLookaheadToggled(bool on)
{
    if (!m_session->hasMachine()) {
        QSignalBlocker b(m_look);
        m_look->setChecked(false);
        return;
    }
    if (m_session->setLookahead(on, m_blend->value())) {
        Q_EMIT motionRecorded(QStringLiteral("r.set_lookahead(%1, %2)")
                                  .arg(on ? QStringLiteral("True") : QStringLiteral("False"), gnum(m_blend->value())));
    }
    m_blend->setEnabled(on);
    m_btnPathEnd->setEnabled(on);
    m_queued = 0;
    syncLineFields();
}

void ManualPage::doPathEnd()
{
    if (m_session->pathEnd())
        Q_EMIT motionRecorded(QStringLiteral("r.path_end()"));
    m_queued = 0;
    syncLineFields();
}

// ============================================================ 运动参数

bool ManualPage::readLimits(bool quiet)
{
    if (!quiet)
        m_autoLimits = true;
    if (!m_session->hasMachine() || m_limRows.isEmpty())
        return false;
    m_limitsBusy = true;
    m_session->refreshLimits();
    return true;
}

void ManualPage::onLimits(const QVector<double> &vmax, const QVector<double> &amax, const QVector<double> &jerk)
{
    m_limitsBusy = false;
    if (vmax.isEmpty() || m_limRows.isEmpty()) {
        m_autoLimits = false;
        return;
    }
    const bool first = !m_limitsLoaded;
    for (int i = 0; i < m_limRows.size() && i < vmax.size() && i < amax.size() && i < jerk.size(); ++i) {
        LimitRow &r = m_limRows[i];
        r.vmax->setValue(vmax[i]);
        r.amax->setValue(amax[i]);
        r.jerk->setValue(jerk[i]);
        if (first) {
            r.ref[0] = vmax[i];
            r.ref[1] = amax[i];
            r.ref[2] = jerk[i];
        }
        if (i < m_rows.size()) {
            m_rows[i].jogSpeed->setMaximum(qMax(1e-4, vmax[i]));
            if (m_rows[i].jogSpeed->value() > vmax[i] && vmax[i] > 0)
                m_rows[i].jogSpeed->setValue(vmax[i]);
        }
    }
    m_limitsLoaded = true;
    refreshLimitWarning();
}

void ManualPage::applyLimits()
{
    if (!m_session->hasMachine())
        return;
    for (int i = 0; i < m_limRows.size(); ++i) {
        const LimitRow &r = m_limRows[i];
        const double v = r.vmax->value(), a = r.amax->value(), j = r.jerk->value();
        if (v <= 0 || a <= 0 || j <= 0) {
            QMessageBox::warning(this, tr("运动参数"), tr("轴 %1：速度、加速度、加加速度都必须大于 0。").arg(axisName(i)));
            return;
        }
    }
    for (int i = 0; i < m_limRows.size(); ++i) {
        const LimitRow &r = m_limRows[i];
        if (m_session->setAxisLimits(i, r.vmax->value(), r.amax->value(), r.jerk->value()))
            Q_EMIT motionRecorded(QStringLiteral("r.set_limits(%1, %2, %3, %4)")
                                      .arg(i).arg(gnum(r.vmax->value()), gnum(r.amax->value()), gnum(r.jerk->value())));
    }
    m_limitsBusy = true;
    m_session->refreshLimits();
}

void ManualPage::applyDebugLimits()
{
    for (int i = 0; i < m_limRows.size(); ++i) {
        LimitRow &r = m_limRows[i];
        const bool rad = axisUnit(i) == QLatin1String("rad");
        const double dv = rad ? 1.0 : 100.0, da = rad ? 5.0 : 500.0, dj = rad ? 50.0 : 5000.0;
        // 只降不升：机型值本来更小就保持
        r.vmax->setValue(r.ref[0] > 0 ? qMin(dv, r.ref[0]) : dv);
        r.amax->setValue(r.ref[1] > 0 ? qMin(da, r.ref[1]) : da);
        r.jerk->setValue(r.ref[2] > 0 ? qMin(dj, r.ref[2]) : dj);
    }
    applyLimits();
}

void ManualPage::restoreMachineLimits()
{
    for (LimitRow &r : m_limRows) {
        if (r.ref[0] <= 0)
            continue;
        r.vmax->setValue(r.ref[0]);
        r.amax->setValue(r.ref[1]);
        r.jerk->setValue(r.ref[2]);
    }
    applyLimits();
}

bool ManualPage::limitsLookLarge() const
{
    for (int i = 0; i < m_limRows.size(); ++i) {
        const bool rad = axisUnit(i) == QLatin1String("rad");
        if (m_limRows[i].vmax->value() > (rad ? 3.0 : 300.0) || m_limRows[i].amax->value() > (rad ? 30.0 : 3000.0))
            return true;
    }
    return false;
}

void ManualPage::refreshLimitWarning()
{
    if (!m_limitsLoaded || m_limRows.isEmpty() || !limitsLookLarge()) {
        m_limitWarn->hide();
        return;
    }
    const LimitRow &r = m_limRows[0];
    const QString u = axisUnit(0);
    m_limitWarn->setText(tr("当前限幅较大（通常来自机型文件）：轴 %1 最大 %2 %3/s、%4 %3/s²，"
                            "单轴定位和点动加速度会非常猛。首次调试建议点「调试限速」。")
                             .arg(axisName(0)).arg(r.vmax->value(), 0, 'g', 6).arg(u).arg(r.amax->value(), 0, 'g', 6));
    m_limitWarn->show();
}
