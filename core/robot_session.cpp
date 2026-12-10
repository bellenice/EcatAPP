#include "core/robot_session.h"

#include "core/gateway_client.h"

#include <QFile>
#include <QThread>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QVector>
#include <QTimer>
#include <QtGlobal>

namespace etcapp {

RobotSession::RobotSession(QObject *parent)
    : QObject(parent)
    , m_client(new GatewayClient(this))
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setInterval(100);
    QObject::connect(m_pollTimer, &QTimer::timeout, this, [this] {
        if (m_handleId >= 0)
            fetchSnapshot();
    });
    QObject::connect(m_client, &GatewayClient::transportError, this,
                     [this](const QString &msg) {
                         setError(msg);
                         Q_EMIT logMessage(QStringLiteral("[transport] %1").arg(msg));
                     });
    QObject::connect(m_client, &GatewayClient::connectionChanged, this,
                     [this](bool on) {
                         if (!on && m_phase != SessionPhase::Disconnected) {
                             m_handleId = -1;
                             m_pollTimer->stop();
                             setPhase(SessionPhase::Disconnected);
                             Q_EMIT logMessage(QStringLiteral("网关连接已断开"));
                         }
                     });
}

RobotSession::~RobotSession()
{
    disconnectGateway();
}

void RobotSession::setPhase(SessionPhase p)
{
    if (m_phase == p)
        return;
    m_phase = p;
    Q_EMIT phaseChanged(p);
}

void RobotSession::setError(const QString &msg)
{
    m_lastError = msg;
    Q_EMIT errorOccurred(msg);
}

CommandResult RobotSession::cmd(const QString &line)
{
    return m_client->transact(line);
}

bool RobotSession::requireHandle()
{
    if (m_handleId < 0) {
        setError(QStringLiteral("ERR no_handle"));
        return false;
    }
    return true;
}

bool RobotSession::runChecked(const QString &command, const QString &what)
{
    const CommandResult r = cmd(command);
    if (r.ok) {
        Q_EMIT logMessage(QStringLiteral("%1 → OK%2")
                              .arg(what, r.payload.isEmpty()
                                             ? QString()
                                             : QStringLiteral(" %1").arg(r.payload)));
        return true;
    }
    setError(r.payload);
    Q_EMIT logMessage(QStringLiteral("%1 → %2").arg(what, r.payload));
    return false;
}

bool RobotSession::connectGateway(const QString &host, quint16 port)
{
    if (m_phase != SessionPhase::Disconnected)
        disconnectGateway();

    Q_EMIT logMessage(QStringLiteral("正在连接 %1:%2 …").arg(host).arg(port));
    if (!m_client->connectToHost(host, port)) {
        if (m_lastError.isEmpty())
            setError(QStringLiteral("TCP 连接失败"));
        return false;
    }
    const CommandResult ping = cmd(QStringLiteral("PING"));
    if (!ping.ok || ping.raw != QLatin1String("OK PONG")) {
        setError(ping.payload.isEmpty() ? QStringLiteral("PING 失败") : ping.payload);
        m_client->disconnectFromHost();
        setPhase(SessionPhase::Disconnected);
        return false;
    }
    m_host = host;
    m_port = port;
    setPhase(SessionPhase::TcpConnected);
    Q_EMIT logMessage(QStringLiteral("已连接网关 %1").arg(m_client->peerString()));
    return true;
}

bool RobotSession::openMachine(OpenMode mode, const QString &machinePath,
                               bool startRtAfterOpen)
{
    if (m_phase == SessionPhase::Disconnected) {
        setError(QStringLiteral("请先连接网关"));
        return false;
    }
    if (m_handleId >= 0) {
        setError(QStringLiteral("已有机型句柄，请先断开"));
        return false;
    }

    CommandResult r;
    QString label;
    if (mode == OpenMode::Mock) {
        label = QStringLiteral("打开机型(MOCK)");
        r = m_client->openSimple(QStringLiteral("MOCK"));
    } else if (mode == OpenMode::Default) {
        label = QStringLiteral("打开机型(DEFAULT)");
        r = m_client->openSimple(QStringLiteral("DEFAULT"));
    } else {
        QFile f(machinePath);
        if (!f.open(QIODevice::ReadOnly)) {
            setError(QStringLiteral("无法读取机型: %1").arg(machinePath));
            return false;
        }
        const QByteArray json = f.readAll();
        label = QStringLiteral("打开机型 %1").arg(machinePath);
        r = m_client->openJson(json);
    }

    if (!r.ok) {
        setError(r.payload);
        Q_EMIT logMessage(QStringLiteral("%1 → %2").arg(label, r.payload));
        return false;
    }

    bool ok = false;
    m_handleId = r.payload.trimmed().toLongLong(&ok);
    if (!ok || m_handleId < 0) {
        setError(QStringLiteral("ERR bad_handle_id: %1").arg(r.payload));
        m_handleId = -1;
        return false;
    }
    setPhase(SessionPhase::Opened);
    Q_EMIT logMessage(QStringLiteral("%1 → OK id=%2").arg(label).arg(m_handleId));

    m_openMode = mode;
    m_machinePath = machinePath;
    m_haveLastSettings = true;
    if (startRtAfterOpen) {
        if (!startRt())
            return false;
    }
    setPollingEnabled(true);
    fetchSnapshot();
    return true;
}

QString RobotSession::machineEnvValue() const
{
    switch (m_openMode) {
    case OpenMode::Mock:
        return QString();
    case OpenMode::Default:
        return QStringLiteral("DEFAULT");
    case OpenMode::MachineFile:
        return m_machinePath;
    }
    return QString();
}

bool RobotSession::reconnectLast()
{
    if (!m_haveLastSettings || m_host.isEmpty()) {
        setError(QStringLiteral("没有可恢复的连接设置"));
        return false;
    }
    if (!connectGateway(m_host, m_port))
        return false;
    const bool autoStart = (m_openMode == OpenMode::Mock);
    return openMachine(m_openMode, m_machinePath, autoStart);
}

void RobotSession::disconnectGateway()
{
    m_pollTimer->stop();
    if (m_client->isConnected() && m_handleId >= 0) {
        const CommandResult r =
            cmd(QStringLiteral("CLOSE %1").arg(m_handleId));
        Q_EMIT logMessage(r.ok ? QStringLiteral("关闭 → OK")
                               : QStringLiteral("关闭 → %1").arg(r.payload));
    }
    m_handleId = -1;
    m_client->disconnectFromHost();
    setPhase(SessionPhase::Disconnected);
    Q_EMIT logMessage(QStringLiteral("已断开"));
}

bool RobotSession::startRt()
{
    if (!requireHandle())
        return false;
    // ecs_start 真机：每轮最多约 4s，未齐再激活，最多 8 轮。读超时必须盖住这段。
    const int prev = m_client->ioTimeoutMs();
    m_client->setIoTimeoutMs(50000);
    Q_EMIT logMessage(QStringLiteral("启动RT：真机可能等待从站进 OP（最长约数十秒）…"));
    const bool ok = runChecked(QStringLiteral("START %1").arg(m_handleId),
                               QStringLiteral("启动RT"));
    m_client->setIoTimeoutMs(prev);
    if (!ok) {
        const QString err = m_lastError;
        if (err.contains(QLatin1String("CAP_SYS_NICE")) ||
            err.contains(QStringLiteral("实时调度"))) {
            setError(QStringLiteral(
                "START 失败：网关没有实时调度权限（ecs.h 的 ECS_ERR_STATE）。"
                "这份机型要求硬实时。请先停掉当前网关，在终端用 sudo 启动："
                "sudo ./build/bin/controller_ecs_gateway"
                "；或给二进制提权后普通用户再开："
                "sudo setcap cap_sys_nice,cap_ipc_lock+ep ./build/bin/controller_ecs_gateway"
                "。上位机不能替网关提权。"));
            Q_EMIT logMessage(err);
        } else if (err.contains(QLatin1String("timeout"), Qt::CaseInsensitive) ||
            err.contains(QLatin1String("closed"), Qt::CaseInsensitive) ||
            err.contains(QLatin1String("refused"), Qt::CaseInsensitive)) {
            setError(QStringLiteral(
                "START 等待期间连接断开。ecs_start 未齐会返回 ECS_ERR_STATE；"
                "若网关进程已退出，请在终端重新启动 controller_ecs_gateway，并用 ethercat slaves 核对站号。"));
            Q_EMIT logMessage(m_lastError);
        }
        return false;
    }
    setPhase(SessionPhase::Running);
    return true;
}

bool RobotSession::stopRt()
{
    if (!requireHandle())
        return false;
    if (!runChecked(QStringLiteral("STOP %1").arg(m_handleId), QStringLiteral("停止RT")))
        return false;
    setPhase(SessionPhase::Opened);
    return true;
}

bool RobotSession::enable()
{
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("ENABLE %1").arg(m_handleId), QStringLiteral("使能"));
}

bool RobotSession::disable()
{
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("DISABLE %1").arg(m_handleId), QStringLiteral("禁能"));
}

bool RobotSession::estop()
{
    if (!requireHandle())
        return false;
    // 不要再逐条发 JOG/MOVE 去"模拟"急停：插补进行中 SDK 会拒绝（ERR -5）
    // 或直接忽略，运动停不下来。只有 ESTOP 能可靠停住。
    const bool ok = runChecked(QStringLiteral("ESTOP %1").arg(m_handleId),
                               QStringLiteral("急停"));
    fetchSnapshot();
    if (ok)
        Q_EMIT logMessage(QStringLiteral("急停已触发：驱动器已禁能。恢复请先「清故障」，再「使能」。"));
    return ok;
}

bool RobotSession::stopJog()
{
    if (!requireHandle())
        return false;
    fetchSnapshot();
    const int n = qMax(m_lastSnapshot.axes, m_lastSnapshot.joints.size());
    bool ok = cmd(QStringLiteral("JOG_CART %1 0 0 0 0 0 0").arg(m_handleId)).ok;
    for (int i = 0; i < n; ++i)
        ok = cmd(QStringLiteral("JOG_AXIS %1 %2 0").arg(m_handleId).arg(i)).ok || ok;
    fetchSnapshot();
    // state==1(MOVING)：点动停止对插补无效
    if (m_lastSnapshot.state == 1) {
        setError(QStringLiteral("插补运动中，无法减速停止，请使用急停"));
        return false;
    }
    return true;
}

bool RobotSession::resyncCartesian()
{
    if (m_handleId < 0)
        return false;
    const bool ok = cmd(QStringLiteral("ENABLE %1").arg(m_handleId)).ok;
    // ENABLE 之后立刻发 MOVE_LINE，这条直线会被 enable 内部的位姿同步吞掉
    // （Mock 实测 6/10 次不动；留 ≥5 ms 即全部正常）。这里留 80 ms 余量。
    QThread::msleep(80);
    return ok;
}

QString RobotSession::controllerLastError()
{
    if (m_handleId < 0)
        return QString();
    const CommandResult r = cmd(QStringLiteral("LASTERR %1").arg(m_handleId));
    return r.ok ? r.payload.trimmed() : QString();
}

bool RobotSession::clearFault()
{
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("CLEAR_FAULT %1").arg(m_handleId),
                      QStringLiteral("清故障"));
}

bool RobotSession::home()
{
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("HOME %1").arg(m_handleId), QStringLiteral("回零"));
}

bool RobotSession::moveAbs(int axis, double pos)
{
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("MOVE_ABS %1 %2 %3")
            .arg(m_handleId)
            .arg(axis)
            .arg(pos, 0, 'g', 10),
        QStringLiteral("MOVE_ABS"));
}

bool RobotSession::moveRel(int axis, double delta)
{
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("MOVE_REL %1 %2 %3")
            .arg(m_handleId)
            .arg(axis)
            .arg(delta, 0, 'g', 10),
        QStringLiteral("MOVE_REL"));
}

bool RobotSession::jogAxis(int axis, double velocity)
{
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("JOG_AXIS %1 %2 %3")
            .arg(m_handleId)
            .arg(axis)
            .arg(velocity, 0, 'g', 10),
        QStringLiteral("JOG_AXIS"));
}

bool RobotSession::jogCart(double vx, double vy, double vz,
                           double va, double vb, double vc)
{
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("JOG_CART %1 %2 %3 %4 %5 %6 %7")
            .arg(m_handleId)
            .arg(vx, 0, 'g', 10)
            .arg(vy, 0, 'g', 10)
            .arg(vz, 0, 'g', 10)
            .arg(va, 0, 'g', 10)
            .arg(vb, 0, 'g', 10)
            .arg(vc, 0, 'g', 10),
        QStringLiteral("JOG_CART"));
}

bool RobotSession::parseSnapshotJson(const QString &json, Snapshot *out) const
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QJsonObject o = doc.object();
    Snapshot s;
    s.abi = o.value(QLatin1String("abi")).toInt();
    s.axes = o.value(QLatin1String("axes")).toInt();
    s.flags = static_cast<quint32>(o.value(QLatin1String("flags")).toVariant().toULongLong());
    s.wc = static_cast<quint32>(o.value(QLatin1String("wc")).toVariant().toULongLong());
    s.overrun = o.value(QLatin1String("overrun")).toVariant().toULongLong();
    s.state = o.value(QLatin1String("state")).toInt();
    s.seq = o.value(QLatin1String("seq")).toVariant().toULongLong();

    const QJsonArray joints = o.value(QLatin1String("joints")).toArray();
    const QJsonArray target = o.value(QLatin1String("target")).toArray();
    const QJsonArray sw = o.value(QLatin1String("sw")).toArray();
    const QJsonArray units = o.value(QLatin1String("units")).toArray();
    const QJsonArray xyz = o.value(QLatin1String("xyz")).toArray();
    s.joints.reserve(joints.size());
    for (const auto &v : joints)
        s.joints.push_back(v.toDouble());
    s.target.reserve(target.size());
    for (const auto &v : target)
        s.target.push_back(v.toDouble());
    s.sw.reserve(sw.size());
    for (const auto &v : sw)
        s.sw.push_back(static_cast<quint16>(v.toInt()));
    s.units.reserve(units.size());
    for (const auto &v : units)
        s.units.push_back(v.toString());
    for (int i = 0; i < 3 && i < xyz.size(); ++i)
        s.xyz[i] = xyz.at(i).toDouble();
    *out = s;
    return true;
}

bool RobotSession::fetchSnapshot()
{
    if (!requireHandle())
        return false;
    const CommandResult r = cmd(QStringLiteral("SNAPSHOT %1").arg(m_handleId));
    if (!r.ok) {
        // 轮询失败不刷屏，只记 lastError
        m_lastError = r.payload;
        return false;
    }
    Snapshot s;
    if (!parseSnapshotJson(r.payload, &s)) {
        setError(QStringLiteral("ERR bad_snapshot_json"));
        return false;
    }
    m_lastSnapshot = s;
    Q_EMIT snapshotUpdated(s);
    return true;
}

void RobotSession::setPollingEnabled(bool on)
{
    if (on)
        m_pollTimer->start();
    else
        m_pollTimer->stop();
}

void RobotSession::setPollIntervalMs(int ms)
{
    m_pollTimer->setInterval(qMax(20, ms));
}

namespace {

QStringList splitWs(const QString &text)
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    return text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
#else
    return text.split(QLatin1Char(' '), QString::SkipEmptyParts);
#endif
}

QString packNums(const QVector<double> &values)
{
    QStringList nums;
    nums.reserve(values.size());
    for (double v : values)
        nums << QString::number(v, 'g', 10);
    return nums.join(QLatin1Char(' '));
}

} // namespace

bool RobotSession::moveJoints(const QVector<double> &positions)
{
    if (!requireHandle())
        return false;
    if (positions.isEmpty()) {
        setError(QStringLiteral("ERR move_joints_empty"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_JOINTS %1 %2").arg(m_handleId).arg(packNums(positions)),
                      QStringLiteral("MOVE_JOINTS"));
}

bool RobotSession::movePoseCmd(const QString &opcode, const QVector<double> &start,
                               const QVector<double> &end, double vmax, double amax)
{
    if (!requireHandle())
        return false;
    if (start.size() != 6 || end.size() != 6) {
        setError(QStringLiteral("ERR %1_need_6").arg(opcode));
        return false;
    }
    const QString line = QStringLiteral("%1 %2 %3 %4 %5 %6")
                             .arg(opcode)
                             .arg(m_handleId)
                             .arg(packNums(start))
                             .arg(packNums(end))
                             .arg(vmax, 0, 'g', 10)
                             .arg(amax, 0, 'g', 10);
    return runChecked(line, opcode);
}

bool RobotSession::moveLine(const QVector<double> &start, const QVector<double> &end,
                            double vmax, double amax)
{
    return movePoseCmd(QStringLiteral("MOVE_LINE"), start, end, vmax, amax);
}

bool RobotSession::moveCart(const QVector<double> &start, const QVector<double> &end,
                            double vmax, double amax)
{
    return movePoseCmd(QStringLiteral("MOVE_CART"), start, end, vmax, amax);
}

bool RobotSession::waitIdle(int timeoutMs, double tol)
{
    if (!requireHandle())
        return false;
    Q_EMIT logMessage(QStringLiteral("WAIT_IDLE 等待到位（%1 ms），界面会暂时停在这次调用")
                          .arg(timeoutMs));
    const bool wasPolling = m_pollTimer->isActive();
    if (wasPolling)
        m_pollTimer->stop();
    const int prev = m_client->ioTimeoutMs();
    m_client->setIoTimeoutMs(qBound(3000, timeoutMs + 5000, 3600000 + 8000));
    const bool ok = runChecked(QStringLiteral("WAIT_IDLE %1 %2 %3")
                                   .arg(m_handleId)
                                   .arg(timeoutMs)
                                   .arg(tol, 0, 'g', 10),
                               QStringLiteral("WAIT_IDLE"));
    m_client->setIoTimeoutMs(prev);
    if (wasPolling && m_handleId >= 0)
        m_pollTimer->start();
    return ok;
}

bool RobotSession::setAxisLimits(int axis, double vmax, double amax, double jerk)
{
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("SET_LIMITS %1 %2 %3 %4 %5")
                          .arg(m_handleId)
                          .arg(axis)
                          .arg(vmax, 0, 'g', 10)
                          .arg(amax, 0, 'g', 10)
                          .arg(jerk, 0, 'g', 10),
                      QStringLiteral("设置限幅"));
}

bool RobotSession::getAxisLimits(int axis, double &vmax, double &amax, double &jerk)
{
    if (!requireHandle())
        return false;
    const CommandResult r =
        cmd(QStringLiteral("GET_LIMITS %1 %2").arg(m_handleId).arg(axis));
    if (!r.ok) {
        setError(r.payload);
        Q_EMIT logMessage(QStringLiteral("读取限幅 → %1").arg(r.payload));
        return false;
    }
    const QStringList parts = splitWs(r.payload);
    if (parts.size() < 3) {
        setError(QStringLiteral("ERR bad_limits"));
        Q_EMIT logMessage(QStringLiteral("读取限幅 → ERR bad_limits"));
        return false;
    }
    vmax = parts.at(0).toDouble();
    amax = parts.at(1).toDouble();
    jerk = parts.at(2).toDouble();
    Q_EMIT logMessage(QStringLiteral("读取限幅 → %1").arg(r.payload));
    return true;
}

bool RobotSession::axisInfo(int axis, QString &unit, double &lead)
{
    if (!requireHandle())
        return false;
    const CommandResult r =
        cmd(QStringLiteral("AXIS_INFO %1 %2").arg(m_handleId).arg(axis));
    if (!r.ok) {
        setError(r.payload);
        Q_EMIT logMessage(QStringLiteral("AXIS_INFO → %1").arg(r.payload));
        return false;
    }
    const QStringList parts = splitWs(r.payload);
    if (parts.size() < 2) {
        setError(QStringLiteral("ERR bad_axis_info"));
        Q_EMIT logMessage(QStringLiteral("AXIS_INFO → ERR bad_axis_info"));
        return false;
    }
    unit = parts.at(0);
    lead = parts.at(1).toDouble();
    Q_EMIT logMessage(QStringLiteral("AXIS_INFO → %1").arg(r.payload));
    return true;
}

bool RobotSession::setLookahead(bool enable, double blendMm)
{
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("SET_LOOKAHEAD %1 %2 %3")
                          .arg(m_handleId)
                          .arg(enable ? 1 : 0)
                          .arg(blendMm, 0, 'g', 10),
                      QStringLiteral("SET_LOOKAHEAD"));
}

bool RobotSession::pathEnd()
{
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("PATH_END %1").arg(m_handleId),
                      QStringLiteral("PATH_END"));
}

} // namespace etcapp
