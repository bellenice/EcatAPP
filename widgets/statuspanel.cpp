#include "statuspanel.h"

#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QStyle>
#include <QVBoxLayout>

#include <cmath>

using namespace etcapp;

namespace {

// 状态级别 → 颜色（与 app.qss 的色板一致）
enum Level { Idle = 0, Ok = 1, Warn = 2, Bad = 3 };

QString levelColor(int lv)
{
    switch (lv) {
    case Ok:   return QStringLiteral("#2E9E6B");
    case Warn: return QStringLiteral("#E0A100");
    case Bad:  return QStringLiteral("#D64545");
    default:   return QStringLiteral("#A3ADB9");
    }
}

QFont monoFont(int px = 12, bool bold = false)
{
    QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setPixelSize(px);
    f.setBold(bold);
    return f;
}

QString fmt(double v, int d = 3)
{
    if (std::fabs(v) < 0.5 * std::pow(10.0, -d))
        v = 0.0; // 避免 "-0.000"
    return QString::number(v, 'f', d);
}

QString axisName(int i, const Snapshot &s)
{
    static const char *xyz = "XYZ";
    if (s.isCartesianStage() && i < 3)
        return QString(QLatin1Char(xyz[i]));
    return QStringLiteral("J%1").arg(i + 1);
}

struct AxisState {
    QString text;
    int level;
};

/** CiA402 状态字（0x6041）解码。 */
AxisState decodeStatusWord(quint16 sw)
{
    if ((sw & 0x4F) == 0x08)  return {QStringLiteral("故障"), Bad};
    if ((sw & 0x4F) == 0x0F)  return {QStringLiteral("故障处理中"), Bad};
    if ((sw & 0x6F) == 0x07)  return {QStringLiteral("快速停机"), Warn};
    if ((sw & 0x6F) == 0x27)  return {QStringLiteral("已使能"), Ok};
    if ((sw & 0x6F) == 0x23)  return {QStringLiteral("已合闸"), Warn};
    if ((sw & 0x6F) == 0x21)  return {QStringLiteral("就绪"), Idle};
    if ((sw & 0x4F) == 0x40)  return {QStringLiteral("未使能"), Idle};
    return {QStringLiteral("未就绪"), Idle};
}

QString motionText(int state, bool *busyLevel = nullptr)
{
    Q_UNUSED(busyLevel);
    switch (state) {
    case 0: return QStringLiteral("空闲");
    case 1: return QStringLiteral("运动中");
    case 2: return QStringLiteral("点动中");
    case 3: return QStringLiteral("回零中");
    case 4: return QStringLiteral("停止中");
    case 5: return QStringLiteral("故障");
    default: return QStringLiteral("未知(%1)").arg(state);
    }
}

} // namespace

/** 一个状态灯：左侧圆点 + 上小标题 + 下粗体值。 */
class StatusChip : public QFrame
{
public:
    explicit StatusChip(const QString &title, QWidget *parent = nullptr) : QFrame(parent)
    {
        setObjectName(QStringLiteral("statusChip"));
        auto *h = new QHBoxLayout(this);
        h->setContentsMargins(10, 6, 8, 6);
        h->setSpacing(8);
        m_dot = new QLabel;
        m_dot->setFixedSize(10, 10);
        h->addWidget(m_dot, 0, Qt::AlignVCenter);
        auto *v = new QVBoxLayout;
        v->setSpacing(0);
        m_title = new QLabel(title);
        m_title->setObjectName(QStringLiteral("chipTitle"));
        m_value = new QLabel(QStringLiteral("—"));
        m_value->setObjectName(QStringLiteral("chipValue"));
        v->addWidget(m_title);
        v->addWidget(m_value);
        h->addLayout(v, 1);
        set(Idle, QStringLiteral("—"));
    }

    void set(int level, const QString &text)
    {
        m_dot->setStyleSheet(QStringLiteral("background:%1;border-radius:5px;").arg(levelColor(level)));
        m_value->setText(text);
    }

private:
    QLabel *m_dot = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_value = nullptr;
};

StatusPanel::StatusPanel(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("statusPanel"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(10);

    // ---- 横幅（故障 / 实时停滞）
    m_banner = new QFrame;
    m_banner->setObjectName(QStringLiteral("alertBanner"));
    auto *bh = new QHBoxLayout(m_banner);
    bh->setContentsMargins(10, 8, 8, 8);
    m_bannerText = new QLabel;
    m_bannerText->setWordWrap(true);
    m_bannerBtn = new QPushButton(tr("清除故障"));
    m_bannerBtn->setObjectName(QStringLiteral("bannerButton"));
    m_bannerBtn->setCursor(Qt::PointingHandCursor);
    connect(m_bannerBtn, &QPushButton::clicked, this, &StatusPanel::clearFaultRequested);
    bh->addWidget(m_bannerText, 1);
    bh->addWidget(m_bannerBtn, 0, Qt::AlignTop);
    root->addWidget(m_banner);
    m_banner->hide();

    // ---- 连接 + 四个状态灯
    auto *secState = new QLabel(tr("控制器"));
    secState->setObjectName(QStringLiteral("sectionTitle"));
    root->addWidget(secState);

    m_endpoint = new QLabel(tr("未连接"));
    m_endpoint->setObjectName(QStringLiteral("mutedLabel"));
    m_endpoint->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_endpoint->setWordWrap(true);
    root->addWidget(m_endpoint);

    auto *grid = new QGridLayout;
    grid->setSpacing(6);
    m_chipLink = new StatusChip(tr("通信"));
    m_chipRt = new StatusChip(tr("实时线程"));
    m_chipEn = new StatusChip(tr("使能"));
    m_chipMotion = new StatusChip(tr("运动"));
    grid->addWidget(m_chipLink, 0, 0);
    grid->addWidget(m_chipRt, 0, 1);
    grid->addWidget(m_chipEn, 1, 0);
    grid->addWidget(m_chipMotion, 1, 1);
    root->addLayout(grid);

    // ---- 轴状态
    auto *secAxes = new QLabel(tr("轴状态"));
    secAxes->setObjectName(QStringLiteral("sectionTitle"));
    root->addWidget(secAxes);

    m_axisTable = new QTableWidget(0, 4);
    m_axisTable->setObjectName(QStringLiteral("axisTable"));
    m_axisTable->setHorizontalHeaderLabels({tr("轴"), tr("状态"), tr("反馈位置"), tr("跟随误差")});
    m_axisTable->verticalHeader()->setVisible(false);
    m_axisTable->verticalHeader()->setDefaultSectionSize(26);
    m_axisTable->horizontalHeader()->setFixedHeight(26);
    m_axisTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_axisTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_axisTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_axisTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_axisTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_axisTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_axisTable->setFocusPolicy(Qt::NoFocus);
    m_axisTable->setShowGrid(false);
    m_axisTable->setAlternatingRowColors(true);
    m_axisTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_axisTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_axisTable->setFixedHeight(28);
    root->addWidget(m_axisTable);

    // ---- TCP 位置
    m_tcpTitle = new QLabel(tr("TCP 位置"));
    m_tcpTitle->setObjectName(QStringLiteral("sectionTitle"));
    root->addWidget(m_tcpTitle);
    auto *tcpRow = new QHBoxLayout;
    tcpRow->setSpacing(6);
    const char *names[3] = {"X", "Y", "Z"};
    for (int i = 0; i < 3; ++i) {
        auto *box = new QFrame;
        box->setObjectName(QStringLiteral("valueBox"));
        auto *bv = new QVBoxLayout(box);
        bv->setContentsMargins(8, 4, 8, 4);
        bv->setSpacing(0);
        auto *cap = new QLabel(QString::fromLatin1(names[i]));
        cap->setObjectName(QStringLiteral("chipTitle"));
        m_tcp[i] = new QLabel(QStringLiteral("—"));
        m_tcp[i]->setFont(monoFont(13, true));
        m_tcp[i]->setAlignment(Qt::AlignRight);
        bv->addWidget(cap);
        bv->addWidget(m_tcp[i]);
        tcpRow->addWidget(box, 1);
    }
    root->addLayout(tcpRow);

    // ---- 诊断
    auto *secDiag = new QLabel(tr("诊断"));
    secDiag->setObjectName(QStringLiteral("sectionTitle"));
    root->addWidget(secDiag);
    auto *dg = new QGridLayout;
    dg->setHorizontalSpacing(10);
    dg->setVerticalSpacing(2);
    auto addRow = [&](int row, const QString &name, QLabel *&val, const QString &tip) {
        auto *k = new QLabel(name);
        k->setObjectName(QStringLiteral("mutedLabel"));
        k->setToolTip(tip);
        val = new QLabel(QStringLiteral("—"));
        val->setFont(monoFont(12));
        val->setAlignment(Qt::AlignRight);
        val->setToolTip(tip);
        dg->addWidget(k, row, 0);
        dg->addWidget(val, row, 1);
    };
    addRow(0, tr("快照序号"), m_seq, tr("每个实时周期 +1。停止增长说明实时线程已停或总线断开。"));
    addRow(1, tr("周期过载"), m_overrun, tr("实时周期超时次数。持续增长说明控制周期来不及，运动会抖动。"));
    addRow(2, tr("EtherCAT 工作计数"), m_wc, tr("PDO 工作计数器。仿真（Mock）下恒为 0。"));
    dg->setColumnStretch(1, 1);
    root->addLayout(dg);

    root->addStretch(1);
    resetChips();
}

void StatusPanel::resetChips()
{
    m_chipLink->set(Idle, tr("未连接"));
    m_chipRt->set(Idle, tr("未启动"));
    m_chipEn->set(Idle, tr("未使能"));
    m_chipMotion->set(Idle, QStringLiteral("—"));
}

void StatusPanel::showBanner(const QString &text, bool isFault)
{
    m_bannerText->setText(text);
    m_bannerBtn->setVisible(isFault);
    m_banner->setProperty("level", isFault ? "bad" : "warn");
    m_banner->style()->unpolish(m_banner);
    m_banner->style()->polish(m_banner);
    m_banner->show();
}

void StatusPanel::hideBanner()
{
    m_banner->hide();
}

void StatusPanel::setFaultDetail(const QString &text)
{
    m_faultDetail = text;
    if (m_banner->isVisible() && m_banner->property("level").toString() == QLatin1String("bad"))
        showBanner(tr("控制器处于故障 / 急停状态，运动已停止。\n清除故障后需重新使能。%1")
                       .arg(text.isEmpty() ? QString() : tr("\n原因：%1").arg(text)), true);
}

void StatusPanel::setEndpoint(const QString &text)
{
    m_endpoint->setText(text);
}

void StatusPanel::setPhase(SessionPhase phase)
{
    m_phase = phase;
    switch (phase) {
    case SessionPhase::Disconnected:
        m_chipLink->set(Idle, tr("未连接"));
        m_chipRt->set(Idle, tr("未启动"));
        break;
    case SessionPhase::TcpConnected:
        m_chipLink->set(Warn, tr("已连网关"));
        m_chipRt->set(Idle, tr("未打开机型"));
        break;
    case SessionPhase::Opened:
        m_chipLink->set(Ok, tr("已连接"));
        m_chipRt->set(Warn, tr("未启动"));
        break;
    case SessionPhase::Running:
        m_chipLink->set(Ok, tr("已连接"));
        break;
    }
}

void StatusPanel::clearSnapshot()
{
    resetChips();
    setPhase(m_phase);
    hideBanner();
    m_faultDetail.clear();
    m_axisTable->setRowCount(0);
    m_axisTable->setFixedHeight(28);
    for (QLabel *l : m_tcp)
        l->setText(QStringLiteral("—"));
    m_seq->setText(QStringLiteral("—"));
    m_overrun->setText(QStringLiteral("—"));
    m_wc->setText(QStringLiteral("—"));
    m_lastSeq = 0;
    m_sameSeq = 0;
    m_haveOverrun = false;
}

void StatusPanel::updateSnapshot(const Snapshot &s)
{
    // ---- RT 停滞检测：seq 连续多次不变
    if (m_phase == SessionPhase::Running && s.rtRunning() && s.seq == m_lastSeq)
        ++m_sameSeq;
    else
        m_sameSeq = 0;
    m_lastSeq = s.seq;
    const bool stale = m_sameSeq >= 8; // 轮询约 100 ms → 0.8 s

    // ---- 状态灯
    m_chipLink->set(s.commOk() ? Ok : Bad, s.commOk() ? tr("正常") : tr("总线异常"));
    m_chipRt->set(s.rtRunning() ? (stale ? Bad : Ok) : Warn,
                  s.rtRunning() ? (stale ? tr("无响应") : tr("运行中")) : tr("已停止"));
    if (s.fault())
        m_chipEn->set(Bad, tr("故障"));
    else
        m_chipEn->set(s.enabled() ? Ok : Idle, s.enabled() ? tr("已使能") : tr("未使能"));

    int mlv = Idle;
    if (s.state == 5) mlv = Bad;
    else if (s.state == 4) mlv = Warn;
    else if (s.state != 0 || s.busy()) mlv = Ok;
    QString mt = motionText(s.state);
    if (s.state == 0 && s.busy())
        mt = tr("到位中"); // 指令已发完，轴规划器仍在运行
    m_chipMotion->set(mlv, mt);

    // ---- 横幅
    if (s.fault() || s.state == 5)
        showBanner(tr("控制器处于故障 / 急停状态，运动已停止。\n清除故障后需重新使能。%1")
                       .arg(m_faultDetail.isEmpty() ? QString() : tr("\n原因：%1").arg(m_faultDetail)), true);
    else if (stale)
        showBanner(tr("实时数据已停止更新（实时线程停止或总线断开），界面数值不再可信。"), false);
    else {
        hideBanner();
        m_faultDetail.clear();
    }

    // ---- 轴表
    const int n = qMax(s.axes, s.joints.size());
    if (m_axisTable->rowCount() != n) {
        m_axisTable->setRowCount(n);
        m_axisTable->setFixedHeight(28 + n * 26 + 2);
    }
    for (int i = 0; i < n; ++i) {
        const QString unit = i < s.units.size() ? s.units[i] : QString();
        const bool rad = (unit == QLatin1String("rad"));
        const int dec = rad ? 4 : 3;
        auto setCell = [&](int col, const QString &text, const QColor &fg = QColor(),
                           bool mono = false, Qt::Alignment al = Qt::AlignLeft | Qt::AlignVCenter) {
            QTableWidgetItem *it = m_axisTable->item(i, col);
            if (!it) {
                it = new QTableWidgetItem;
                m_axisTable->setItem(i, col, it);
            }
            it->setText(text);
            it->setTextAlignment(al);
            if (mono)
                it->setFont(monoFont(12));
            it->setForeground(fg.isValid() ? QBrush(fg) : QBrush());
        };
        const Qt::Alignment right = Qt::AlignRight | Qt::AlignVCenter;
        setCell(0, unit.isEmpty() ? axisName(i, s) : QStringLiteral("%1 [%2]").arg(axisName(i, s), unit));

        if (i < s.sw.size()) {
            const AxisState st = decodeStatusWord(s.sw[i]);
            setCell(1, st.text, QColor(levelColor(st.level)));
            m_axisTable->item(i, 1)->setToolTip(QStringLiteral("状态字 0x%1").arg(s.sw[i], 4, 16, QLatin1Char('0')).toUpper());
        } else {
            setCell(1, QStringLiteral("—"));
        }

        const double fb = i < s.joints.size() ? s.joints[i] : 0.0;
        const double cmd = i < s.target.size() ? s.target[i] : fb;
        const double err = cmd - fb;
        setCell(2, fmt(fb, dec), QColor(), true, right);
        const double warnThr = rad ? 0.02 : 0.5;     // 跟随误差告警阈值（rad / mm）
        const double badThr = rad ? 0.2 : 5.0;
        const double ae = std::fabs(err);
        setCell(3, fmt(err, dec + 1),
                ae > badThr ? QColor(levelColor(Bad)) : ae > warnThr ? QColor(levelColor(Warn)) : QColor(),
                true, right);
        m_axisTable->item(i, 3)->setToolTip(tr("指令位置 %1（跟随误差 = 指令 − 反馈）").arg(fmt(cmd, dec + 1)));
    }

    // ---- TCP
    double p[3];
    s.cartesianPose(p);
    m_tcpTitle->setText(s.isCartesianStage() ? tr("TCP 位置 (mm)") : tr("TCP 位置 (mm，控制器指令位姿)"));
    for (int i = 0; i < 3; ++i)
        m_tcp[i]->setText(fmt(p[i], 3));

    // ---- 诊断
    m_seq->setText(QString::number(s.seq));
    if (m_haveOverrun && s.overrun > m_lastOverrun)
        m_overrun->setStyleSheet(QStringLiteral("color:%1;font-weight:bold;").arg(levelColor(Warn)));
    else if (!m_haveOverrun || s.overrun == m_lastOverrun)
        m_overrun->setStyleSheet(QString());
    m_overrun->setText(QString::number(s.overrun));
    m_lastOverrun = s.overrun;
    m_haveOverrun = true;
    m_wc->setText(QString::number(s.wc));
}
