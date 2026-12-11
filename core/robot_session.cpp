#include "core/robot_session.h"

#include "core/gateway_client.h"

#include <QFile>
#include <QMetaObject>
#include <QMutexLocker>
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
{
    qRegisterMetaType<Snapshot>();
    qRegisterMetaType<SessionPhase>();
    m_ioThread = new QThread();
    m_hub = new QObject();
    m_hub->moveToThread(m_ioThread);
    m_ioThread->start();
    QMetaObject::invokeMethod(m_hub, [this] {
        m_client = new GatewayClient(m_hub);
        m_pollTimer = new QTimer(m_hub);
        m_pollTimer->setInterval(100);
        QObject::connect(m_pollTimer, &QTimer::timeout, m_hub, [this] {
            if (handleId() >= 0 && !m_relay.load())
                fetchSnapshot();
        });
        QObject::connect(m_client, &GatewayClient::transportError, m_hub,
                         [this](const QString &msg) {
                             setError(msg);
                             Q_EMIT logMessage(QStringLiteral("[transport] %1").arg(msg));
                         });
        QObject::connect(m_client, &GatewayClient::connectionChanged, m_hub,
                         [this](bool on) {
                             if (!on && phase() != SessionPhase::Disconnected) {
                                 publishHandle(-1);
                                 m_faultAnnounced = false;
                                 if (m_pollTimer)
                                     m_pollTimer->stop();
                                 setPhase(SessionPhase::Disconnected);
                                 Q_EMIT logMessage(QStringLiteral("网关连接已断开"));
                             }
                         });
    }, Qt::BlockingQueuedConnection);
}

RobotSession::~RobotSession()
{
    if (ioBusy())
        abortIo();
    if (m_hub && m_ioThread && m_ioThread->isRunning()) {
        QMetaObject::invokeMethod(m_hub, [this] {
            if (m_pollTimer)
                m_pollTimer->stop();
            m_relay.store(false);
            m_aborting.store(true);
            if (m_client && m_client->isConnected())
                m_client->disconnectFromHost();
            publishHandle(-1);
            setPhase(SessionPhase::Disconnected);
            delete m_client;
            m_client = nullptr;
            delete m_pollTimer;
            m_pollTimer = nullptr;
            m_hub->moveToThread(this->thread());
        }, Qt::BlockingQueuedConnection);
    }
    delete m_hub;
    m_hub = nullptr;
    if (m_ioThread) {
        m_ioThread->quit();
        m_ioThread->wait();
        delete m_ioThread;
        m_ioThread = nullptr;
    }
}

bool RobotSession::onIo() const
{
    return m_ioThread && QThread::currentThread() == m_ioThread;
}

bool RobotSession::offIoBool(const std::function<bool()> &fn)
{
    if (m_blockCalls.load()) {
        bool ok = false;
        QMetaObject::invokeMethod(m_hub, [&] { ok = fn(); }, Qt::BlockingQueuedConnection);
        return ok;
    }
    QMetaObject::invokeMethod(m_hub, [fn] { fn(); }, Qt::QueuedConnection);
    return true;
}

void RobotSession::offIoVoid(const std::function<void()> &fn)
{
    if (onIo()) {
        fn();
        return;
    }
    if (m_blockCalls.load())
        QMetaObject::invokeMethod(m_hub, [fn] { fn(); }, Qt::BlockingQueuedConnection);
    else
        QMetaObject::invokeMethod(m_hub, [fn] { fn(); }, Qt::QueuedConnection);
}

void RobotSession::post(const std::function<void()> &fn)
{
    offIoVoid(fn);
}

bool RobotSession::ioBusy() const
{
    return m_client && m_client->ioBusy();
}

void RobotSession::abortIo()
{
    m_aborting.store(true);
    if (m_client)
        m_client->wakeReader();
}

void RobotSession::publishHandle(qint64 id)
{
    QMutexLocker lk(&m_stateMu);
    m_handleId = id;
}

void RobotSession::publishLink(const QString &host, quint16 port, OpenMode mode, const QString &path, bool have)
{
    QMutexLocker lk(&m_stateMu);
    m_host = host;
    m_port = port;
    m_openMode = mode;
    m_machinePath = path;
    m_haveLastSettings = have;
}

SessionPhase RobotSession::phase() const
{
    QMutexLocker lk(&m_stateMu);
    return m_phase;
}

qint64 RobotSession::handleId() const
{
    QMutexLocker lk(&m_stateMu);
    return m_handleId;
}

QString RobotSession::lastError() const
{
    QMutexLocker lk(&m_stateMu);
    return m_lastError;
}

Snapshot RobotSession::lastSnapshot() const
{
    QMutexLocker lk(&m_stateMu);
    return m_lastSnapshot;
}

bool RobotSession::hasMachine() const
{
    return handleId() >= 0;
}

QString RobotSession::host() const
{
    QMutexLocker lk(&m_stateMu);
    return m_host;
}

quint16 RobotSession::port() const
{
    QMutexLocker lk(&m_stateMu);
    return m_port;
}

RobotSession::OpenMode RobotSession::openMode() const
{
    QMutexLocker lk(&m_stateMu);
    return m_openMode;
}

QString RobotSession::machinePath() const
{
    QMutexLocker lk(&m_stateMu);
    return m_machinePath;
}

void RobotSession::setPhase(SessionPhase p)
{
    {
        QMutexLocker lk(&m_stateMu);
        if (m_phase == p)
            return;
        m_phase = p;
    }
    Q_EMIT phaseChanged(p);
}

void RobotSession::setError(const QString &msg)
{
    {
        QMutexLocker lk(&m_stateMu);
        m_lastError = msg;
    }
    Q_EMIT errorOccurred(msg);
}

CommandResult RobotSession::cmd(const QString &line)
{
    if (m_relay.load()) {
        CommandResult r;
        r.ok = false;
        r.code = -1;
        r.payload = QStringLiteral("ERR script_relay");
        r.raw = r.payload;
        return r;
    }
    return m_client->transact(line);
}

bool RobotSession::beginRelay()
{
    if (!onIo()) {
        bool ok = false;
        QMetaObject::invokeMethod(m_hub, [&] { ok = beginRelay(); }, Qt::BlockingQueuedConnection);
        return ok;
    }
    if (!m_client || !m_client->isConnected() || handleId() < 0 || m_relay.load())
        return false;
    m_pollTimer->stop();
    m_relay.store(true);
    m_client->setInjectEnabled(true);
    return true;
}

void RobotSession::endRelay()
{
    if (!onIo()) {
        QMetaObject::invokeMethod(m_hub, [this] { endRelay(); }, Qt::BlockingQueuedConnection);
        return;
    }
    if (m_client)
        m_client->setInjectEnabled(false);
    const bool was = m_relay.exchange(false);
    if (handleId() >= 0 && phase() != SessionPhase::Disconnected && m_pollTimer)
        m_pollTimer->start();
    if (was)
        fetchSnapshot();
}

CommandResult RobotSession::relayExchange(const QString &line, int timeoutMs)
{
    if (!onIo()) {
        CommandResult r;
        QMetaObject::invokeMethod(m_hub, [&] { r = relayExchange(line, timeoutMs); },
                                  Qt::BlockingQueuedConnection);
        return r;
    }
    if (!m_client) {
        CommandResult r;
        r.payload = QStringLiteral("ERR not_connected");
        r.raw = r.payload;
        r.code = -1;
        return r;
    }
    const int prev = m_client->ioTimeoutMs();
    m_client->setIoTimeoutMs(timeoutMs);
    m_client->clearDidInject();
    CommandResult r = m_client->transact(line, 2);
    for (int i = 0; i < 4 && m_client->didInject(); ++i) {
        m_client->clearDidInject();
        m_client->readOne();
    }
    m_client->setIoTimeoutMs(prev);
    return r;
}

void RobotSession::flushPendingInject()
{
    if (!onIo()) {
        QMetaObject::invokeMethod(m_hub, [this] { flushPendingInject(); }, Qt::BlockingQueuedConnection);
        return;
    }
    if (!m_client || !m_client->hasPendingInject())
        return;
    const QString line = m_client->takePendingInject();
    if (line.isEmpty())
        return;
    m_client->clearDidInject();
    m_client->transact(line, 0);
    for (int i = 0; i < 4 && m_client->didInject(); ++i) {
        m_client->clearDidInject();
        m_client->readOne();
    }
}

void RobotSession::postInject(const QString &line)
{
    if (m_client)
        m_client->postInject(line);
}

bool RobotSession::requireHandle()
{
    if (handleId() < 0) {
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
    if (!onIo())
        return offIoBool([this, host, port] { return connectGateway(host, port); });
    if (phase() != SessionPhase::Disconnected)
        disconnectGateway();

    Q_EMIT logMessage(QStringLiteral("正在连接 %1:%2 …").arg(host).arg(port));
    if (!m_client->connectToHost(host, port)) {
        if (lastError().isEmpty())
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
    {
        QMutexLocker lk(&m_stateMu);
        m_host = host;
        m_port = port;
    }
    setPhase(SessionPhase::TcpConnected);
    Q_EMIT logMessage(QStringLiteral("已连接网关 %1").arg(m_client->peerString()));
    return true;
}

bool RobotSession::openMachine(OpenMode mode, const QString &machinePath,
                               bool startRtAfterOpen)
{
    if (!onIo())
        return offIoBool([this, mode, machinePath, startRtAfterOpen] {
            return openMachine(mode, machinePath, startRtAfterOpen);
        });
    if (phase() == SessionPhase::Disconnected) {
        setError(QStringLiteral("请先连接网关"));
        return false;
    }
    if (handleId() >= 0) {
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
    const qint64 id = r.payload.trimmed().toLongLong(&ok);
    if (!ok || id < 0) {
        setError(QStringLiteral("ERR bad_handle_id: %1").arg(r.payload));
        publishHandle(-1);
        return false;
    }
    publishHandle(id);
    setPhase(SessionPhase::Opened);
    Q_EMIT logMessage(QStringLiteral("%1 → OK id=%2").arg(label).arg(id));
    publishLink(host(), port(), mode, machinePath, true);
    const bool started = !startRtAfterOpen || startRt();
    setPollingEnabled(true);
    fetchSnapshot();
    return started;
}

QString RobotSession::machineEnvValue() const
{
    const OpenMode mode = openMode();
    switch (mode) {
    case OpenMode::Mock:
        return QString();
    case OpenMode::Default:
        return QStringLiteral("DEFAULT");
    case OpenMode::MachineFile:
        return machinePath();
    }
    return QString();
}

bool RobotSession::reconnectLast()
{
    if (!onIo())
        return offIoBool([this] { return reconnectLast(); });
    QString host;
    quint16 port = 0;
    OpenMode mode = OpenMode::Mock;
    QString path;
    bool have = false;
    {
        QMutexLocker lk(&m_stateMu);
        have = m_haveLastSettings;
        host = m_host;
        port = m_port;
        mode = m_openMode;
        path = m_machinePath;
    }
    if (!have || host.isEmpty()) {
        setError(QStringLiteral("没有可恢复的连接设置"));
        return false;
    }
    if (!connectGateway(host, port))
        return false;
    const bool autoStart = (mode == OpenMode::Mock);
    return openMachine(mode, path, autoStart);
}

void RobotSession::disconnectGateway()
{
    if (!onIo()) {
        if (!m_relay.load() && ioBusy())
            abortIo();
        offIoVoid([this] { disconnectGateway(); });
        return;
    }
    if (m_relay.load()) {
        setError(QStringLiteral("脚本仍在占用网关连接"));
        return;
    }
    if (m_pollTimer)
        m_pollTimer->stop();
    m_faultAnnounced = false;
    const bool skipClose = m_aborting.exchange(false);
    if (!skipClose && m_client && m_client->isConnected() && handleId() >= 0) {
        const CommandResult r =
            cmd(QStringLiteral("CLOSE %1").arg(handleId()));
        Q_EMIT logMessage(r.ok ? QStringLiteral("关闭 → OK")
                               : QStringLiteral("关闭 → %1").arg(r.payload));
    }
    publishHandle(-1);
    if (m_client)
        m_client->disconnectFromHost();
    setPhase(SessionPhase::Disconnected);
    Q_EMIT logMessage(QStringLiteral("已断开"));
}

bool RobotSession::startRt()
{
    if (!onIo())
        return offIoBool([this] { return startRt(); });
    if (!requireHandle())
        return false;
    // ecs_start 真机：每轮最多约 4s，未齐再激活，最多 8 轮。读超时必须盖住这段。
    const int prev = m_client->ioTimeoutMs();
    m_client->setIoTimeoutMs(50000);
    Q_EMIT logMessage(QStringLiteral("启动RT：真机可能等待从站进 OP（最长约数十秒）…"));
    const bool ok = runChecked(QStringLiteral("START %1").arg(handleId()),
                               QStringLiteral("启动RT"));
    m_client->setIoTimeoutMs(prev);
    if (!ok) {
        if (m_aborting.load())
            return false;
        const QString err = lastError();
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
            Q_EMIT logMessage(lastError());
        }
        return false;
    }
    setPhase(SessionPhase::Running);
    return true;
}

bool RobotSession::stopRt()
{
    if (!onIo())
        return offIoBool([this] { return stopRt(); });
    if (!requireHandle())
        return false;
    if (!runChecked(QStringLiteral("STOP %1").arg(handleId()), QStringLiteral("停止RT")))
        return false;
    setPhase(SessionPhase::Opened);
    return true;
}

bool RobotSession::enable()
{
    if (!onIo())
        return offIoBool([this] { return enable(); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("ENABLE %1").arg(handleId()), QStringLiteral("使能"));
}

bool RobotSession::disable()
{
    if (!onIo())
        return offIoBool([this] { return disable(); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("DISABLE %1").arg(handleId()), QStringLiteral("禁能"));
}

bool RobotSession::estop()
{
    if (!onIo())
        return offIoBool([this] { return estop(); });
    if (!requireHandle())
        return false;
    // 不要再逐条发 JOG/MOVE 去"模拟"急停：插补进行中 SDK 会拒绝（ERR -5）
    // 或直接忽略，运动停不下来。只有 ESTOP 能可靠停住。
    const bool ok = runChecked(QStringLiteral("ESTOP %1").arg(handleId()),
                               QStringLiteral("急停"));
    fetchSnapshot();
    if (ok)
        Q_EMIT logMessage(QStringLiteral("急停已触发：驱动器已禁能。恢复请先「清故障」，再「使能」。"));
    else
        Q_EMIT logMessage(QStringLiteral("急停指令未确认成功，请立即断开驱动器电源！"));
    return ok;
}

bool RobotSession::stopJog()
{
    if (!onIo())
        return offIoBool([this] { return stopJog(); });
    if (!requireHandle())
        return false;
    fetchSnapshot();
    const Snapshot snap = lastSnapshot();
    const int n = qMax(snap.axes, snap.joints.size());
    bool ok = cmd(QStringLiteral("JOG_CART %1 0 0 0 0 0 0").arg(handleId())).ok;
    for (int i = 0; i < n; ++i)
        ok = cmd(QStringLiteral("JOG_AXIS %1 %2 0").arg(handleId()).arg(i)).ok || ok;
    fetchSnapshot();
    // state==1(MOVING)：点动停止对插补无效
    if (lastSnapshot().state == 1) {
        setError(QStringLiteral("插补运动中，无法减速停止，请使用急停"));
        return false;
    }
    return true;
}

bool RobotSession::resyncCartesian()
{
    if (!onIo())
        return offIoBool([this] { return resyncCartesian(); });
    if (handleId() < 0)
        return false;
    const bool ok = cmd(QStringLiteral("ENABLE %1").arg(handleId())).ok;
    // ENABLE 之后立刻发 MOVE_LINE，这条直线会被 enable 内部的位姿同步吞掉
    // （Mock 实测 6/10 次不动；留 ≥5 ms 即全部正常）。这里留 80 ms 余量。
    QThread::msleep(80);
    return ok;
}

QString RobotSession::controllerLastError()
{
    if (!onIo()) {
        QString text;
        QMetaObject::invokeMethod(m_hub, [&] { text = controllerLastError(); }, Qt::BlockingQueuedConnection);
        return text;
    }
    if (handleId() < 0)
        return QString();
    const CommandResult r = cmd(QStringLiteral("LASTERR %1").arg(handleId()));
    return r.ok ? r.payload.trimmed() : QString();
}

bool RobotSession::clearFault()
{
    if (!onIo())
        return offIoBool([this] { return clearFault(); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("CLEAR_FAULT %1").arg(handleId()),
                      QStringLiteral("清故障"));
}

bool RobotSession::home()
{
    if (!onIo())
        return offIoBool([this] { return home(); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("HOME %1").arg(handleId()), QStringLiteral("回零"));
}

bool RobotSession::moveAbs(int axis, double pos)
{
    if (!onIo())
        return offIoBool([this, axis, pos] { return moveAbs(axis, pos); });
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("MOVE_ABS %1 %2 %3")
            .arg(handleId())
            .arg(axis)
            .arg(pos, 0, 'g', 10),
        QStringLiteral("MOVE_ABS"));
}

bool RobotSession::moveRel(int axis, double delta)
{
    if (!onIo())
        return offIoBool([this, axis, delta] { return moveRel(axis, delta); });
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("MOVE_REL %1 %2 %3")
            .arg(handleId())
            .arg(axis)
            .arg(delta, 0, 'g', 10),
        QStringLiteral("MOVE_REL"));
}

bool RobotSession::jogAxis(int axis, double velocity)
{
    if (!onIo())
        return offIoBool([this, axis, velocity] { return jogAxis(axis, velocity); });
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("JOG_AXIS %1 %2 %3")
            .arg(handleId())
            .arg(axis)
            .arg(velocity, 0, 'g', 10),
        QStringLiteral("JOG_AXIS"));
}

bool RobotSession::jogCart(double vx, double vy, double vz,
                           double va, double vb, double vc)
{
    if (!onIo())
        return offIoBool([this, vx, vy, vz, va, vb, vc] {
            return jogCart(vx, vy, vz, va, vb, vc);
        });
    if (!requireHandle())
        return false;
    return runChecked(
        QStringLiteral("JOG_CART %1 %2 %3 %4 %5 %6 %7")
            .arg(handleId())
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
    const QJsonArray abc = o.value(QLatin1String("abc")).toArray();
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
    for (int i = 0; i < 3 && i < abc.size(); ++i)
        s.abc[i] = abc.at(i).toDouble();
    *out = s;
    return true;
}

bool RobotSession::fetchSnapshot()
{
    if (!onIo())
        return offIoBool([this] { return fetchSnapshot(); });
    if (m_relay.load())
        return false;
    if (!requireHandle())
        return false;
    const CommandResult r = cmd(QStringLiteral("SNAPSHOT %1").arg(handleId()));
    if (!r.ok) {
        QMutexLocker lk(&m_stateMu);
        m_lastError = r.payload;
        return false;
    }
    Snapshot s;
    if (!parseSnapshotJson(r.payload, &s)) {
        setError(QStringLiteral("ERR bad_snapshot_json"));
        return false;
    }
    {
        QMutexLocker lk(&m_stateMu);
        m_lastSnapshot = s;
    }
    const bool faultNow = s.fault() || s.state == 5;
    if (faultNow && !m_faultAnnounced) {
        m_faultAnnounced = true;
        Q_EMIT faultDetailReady(controllerLastError());
    } else if (!faultNow) {
        m_faultAnnounced = false;
    }
    Q_EMIT snapshotUpdated(s);
    return true;
}

void RobotSession::refreshLimits()
{
    if (!onIo()) {
        offIoVoid([this] { refreshLimits(); });
        return;
    }
    const Snapshot snap = lastSnapshot();
    const int n = qMax(snap.axes, snap.joints.size());
    QVector<double> vmax, amax, jerk;
    for (int i = 0; i < n; ++i) {
        double v = 0, a = 0, j = 0;
        if (!getAxisLimits(i, v, a, j)) {
            Q_EMIT limitsUpdated({}, {}, {});
            return;
        }
        vmax << v;
        amax << a;
        jerk << j;
    }
    Q_EMIT limitsUpdated(vmax, amax, jerk);
}

void RobotSession::setPollingEnabled(bool on)
{
    if (!onIo()) {
        offIoVoid([this, on] { setPollingEnabled(on); });
        return;
    }
    if (!m_pollTimer)
        return;
    if (on)
        m_pollTimer->start();
    else
        m_pollTimer->stop();
}

void RobotSession::setPollIntervalMs(int ms)
{
    if (!onIo()) {
        offIoVoid([this, ms] { setPollIntervalMs(ms); });
        return;
    }
    if (m_pollTimer)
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
    if (!onIo())
        return offIoBool([this, positions] { return moveJoints(positions); });
    if (!requireHandle())
        return false;
    if (positions.isEmpty()) {
        setError(QStringLiteral("ERR move_joints_empty"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_JOINTS %1 %2").arg(handleId()).arg(packNums(positions)),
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
                             .arg(handleId())
                             .arg(packNums(start))
                             .arg(packNums(end))
                             .arg(vmax, 0, 'g', 10)
                             .arg(amax, 0, 'g', 10);
    return runChecked(line, opcode);
}

bool RobotSession::moveLine(const QVector<double> &start, const QVector<double> &end,
                            double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, start, end, vmax, amax] { return moveLine(start, end, vmax, amax); });
    return movePoseCmd(QStringLiteral("MOVE_LINE"), start, end, vmax, amax);
}

bool RobotSession::moveCart(const QVector<double> &start, const QVector<double> &end,
                            double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, start, end, vmax, amax] { return moveCart(start, end, vmax, amax); });
    return movePoseCmd(QStringLiteral("MOVE_CART"), start, end, vmax, amax);
}

bool RobotSession::waitIdle(int timeoutMs, double tol)
{
    if (!onIo())
        return offIoBool([this, timeoutMs, tol] { return waitIdle(timeoutMs, tol); });
    if (!requireHandle())
        return false;
    Q_EMIT logMessage(QStringLiteral("WAIT_IDLE 等待到位（%1 ms）").arg(timeoutMs));
    const bool wasPolling = m_pollTimer->isActive();
    if (wasPolling)
        m_pollTimer->stop();
    const int prev = m_client->ioTimeoutMs();
    m_client->setIoTimeoutMs(qBound(3000, timeoutMs + 5000, 3600000 + 8000));
    const bool ok = runChecked(QStringLiteral("WAIT_IDLE %1 %2 %3")
                                   .arg(handleId())
                                   .arg(timeoutMs)
                                   .arg(tol, 0, 'g', 10),
                               QStringLiteral("WAIT_IDLE"));
    m_client->setIoTimeoutMs(prev);
    if (wasPolling && handleId() >= 0)
        m_pollTimer->start();
    return ok;
}

bool RobotSession::setAxisLimits(int axis, double vmax, double amax, double jerk)
{
    if (!onIo())
        return offIoBool([this, axis, vmax, amax, jerk] {
            return setAxisLimits(axis, vmax, amax, jerk);
        });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("SET_LIMITS %1 %2 %3 %4 %5")
                          .arg(handleId())
                          .arg(axis)
                          .arg(vmax, 0, 'g', 10)
                          .arg(amax, 0, 'g', 10)
                          .arg(jerk, 0, 'g', 10),
                      QStringLiteral("设置限幅"));
}

bool RobotSession::getAxisLimits(int axis, double &vmax, double &amax, double &jerk)
{
    if (!onIo()) {
        bool ok = false;
        QMetaObject::invokeMethod(m_hub, [&] { ok = getAxisLimits(axis, vmax, amax, jerk); },
                                  Qt::BlockingQueuedConnection);
        return ok;
    }
    if (!requireHandle())
        return false;
    const CommandResult r =
        cmd(QStringLiteral("GET_LIMITS %1 %2").arg(handleId()).arg(axis));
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
    if (!onIo()) {
        bool ok = false;
        QMetaObject::invokeMethod(m_hub, [&] { ok = axisInfo(axis, unit, lead); },
                                  Qt::BlockingQueuedConnection);
        return ok;
    }
    if (!requireHandle())
        return false;
    const CommandResult r =
        cmd(QStringLiteral("AXIS_INFO %1 %2").arg(handleId()).arg(axis));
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
    if (!onIo())
        return offIoBool([this, enable, blendMm] { return setLookahead(enable, blendMm); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("SET_LOOKAHEAD %1 %2 %3")
                          .arg(handleId())
                          .arg(enable ? 1 : 0)
                          .arg(blendMm, 0, 'g', 10),
                      QStringLiteral("SET_LOOKAHEAD"));
}

bool RobotSession::pathEnd()
{
    if (!onIo())
        return offIoBool([this] { return pathEnd(); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("PATH_END %1").arg(handleId()),
                      QStringLiteral("PATH_END"));
}

bool RobotSession::hold()
{
    if (!onIo())
        return offIoBool([this] { return hold(); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("HOLD %1").arg(handleId()), QStringLiteral("HOLD"));
}

bool RobotSession::moveArcR(const QVector<double> &start, const QVector<double> &end,
                            double radius, bool clockwise, double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, start, end, radius, clockwise, vmax, amax] {
            return moveArcR(start, end, radius, clockwise, vmax, amax);
        });
    if (!requireHandle())
        return false;
    if (start.size() != 6 || end.size() != 6) {
        setError(QStringLiteral("ERR MOVE_ARC_R_need_6"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_ARC_R %1 %2 %3 %4 %5 %6 %7")
                          .arg(handleId())
                          .arg(packNums(start))
                          .arg(packNums(end))
                          .arg(radius, 0, 'g', 10)
                          .arg(clockwise ? 1 : 0)
                          .arg(vmax, 0, 'g', 10)
                          .arg(amax, 0, 'g', 10),
                      QStringLiteral("MOVE_ARC_R"));
}

bool RobotSession::moveArcVia(const QVector<double> &start, const QVector<double> &via,
                              const QVector<double> &end, double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, start, via, end, vmax, amax] {
            return moveArcVia(start, via, end, vmax, amax);
        });
    if (!requireHandle())
        return false;
    if (start.size() != 6 || via.size() != 6 || end.size() != 6) {
        setError(QStringLiteral("ERR MOVE_ARC_VIA_need_6"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_ARC_VIA %1 %2 %3 %4 %5 %6")
                          .arg(handleId())
                          .arg(packNums(start))
                          .arg(packNums(via))
                          .arg(packNums(end))
                          .arg(vmax, 0, 'g', 10)
                          .arg(amax, 0, 'g', 10),
                      QStringLiteral("MOVE_ARC_VIA"));
}

bool RobotSession::moveArcCenter(const QVector<double> &start, const QVector<double> &end,
                                 double cx, double cy, double cz, bool clockwise,
                                 double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, start, end, cx, cy, cz, clockwise, vmax, amax] {
            return moveArcCenter(start, end, cx, cy, cz, clockwise, vmax, amax);
        });
    if (!requireHandle())
        return false;
    if (start.size() != 6 || end.size() != 6) {
        setError(QStringLiteral("ERR MOVE_ARC_CENTER_need_6"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_ARC_CENTER %1 %2 %3 %4 %5 %6 %7 %8 %9")
                          .arg(handleId())
                          .arg(packNums(start))
                          .arg(packNums(end))
                          .arg(cx, 0, 'g', 10)
                          .arg(cy, 0, 'g', 10)
                          .arg(cz, 0, 'g', 10)
                          .arg(clockwise ? 1 : 0)
                          .arg(vmax, 0, 'g', 10)
                          .arg(amax, 0, 'g', 10),
                      QStringLiteral("MOVE_ARC_CENTER"));
}

bool RobotSession::moveHelix(const QVector<double> &start, double cx, double cy, double cz,
                             double ax, double ay, double az, double radius, double lead,
                             double turns, double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, start, cx, cy, cz, ax, ay, az, radius, lead, turns, vmax, amax] {
            return moveHelix(start, cx, cy, cz, ax, ay, az, radius, lead, turns, vmax, amax);
        });
    if (!requireHandle())
        return false;
    if (start.size() != 6) {
        setError(QStringLiteral("ERR MOVE_HELIX_need_6"));
        return false;
    }
    const auto g = [](double v) { return QString::number(v, 'g', 10); };
    const QString line = QStringLiteral("MOVE_HELIX %1 %2 %3 %4 %5 %6 %7 %8 %9")
                             .arg(handleId())
                             .arg(packNums(start))
                             .arg(g(cx))
                             .arg(g(cy))
                             .arg(g(cz))
                             .arg(g(ax))
                             .arg(g(ay))
                             .arg(g(az))
                             .arg(g(radius))
                         + QLatin1Char(' ') + g(lead) + QLatin1Char(' ') + g(turns)
                         + QLatin1Char(' ') + g(vmax) + QLatin1Char(' ') + g(amax);
    return runChecked(line, QStringLiteral("MOVE_HELIX"));
}

bool RobotSession::movePoly(const QVector<double> &start, const QVector<double> &end,
                            int order, double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, start, end, order, vmax, amax] {
            return movePoly(start, end, order, vmax, amax);
        });
    if (!requireHandle())
        return false;
    if (start.size() != 6 || end.size() != 6) {
        setError(QStringLiteral("ERR MOVE_POLY_need_6"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_POLY %1 %2 %3 %4 %5 %6")
                          .arg(handleId())
                          .arg(packNums(start))
                          .arg(packNums(end))
                          .arg(order)
                          .arg(vmax, 0, 'g', 10)
                          .arg(amax, 0, 'g', 10),
                      QStringLiteral("MOVE_POLY"));
}

bool RobotSession::moveSpline(const QVector<double> &poses, double vmax, double amax)
{
    if (!onIo())
        return offIoBool([this, poses, vmax, amax] { return moveSpline(poses, vmax, amax); });
    if (!requireHandle())
        return false;
    if (poses.size() < 12 || poses.size() % 6 != 0) {
        setError(QStringLiteral("ERR MOVE_SPLINE_points"));
        return false;
    }
    const int n = poses.size() / 6;
    return runChecked(QStringLiteral("MOVE_SPLINE %1 %2 %3 %4 %5")
                          .arg(handleId())
                          .arg(vmax, 0, 'g', 10)
                          .arg(amax, 0, 'g', 10)
                          .arg(n)
                          .arg(packNums(poses)),
                      QStringLiteral("MOVE_SPLINE"));
}

bool RobotSession::moveT(int axis, double position)
{
    if (!onIo())
        return offIoBool([this, axis, position] { return moveT(axis, position); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("MOVE_T %1 %2 %3")
                          .arg(handleId())
                          .arg(axis)
                          .arg(position, 0, 'g', 10),
                      QStringLiteral("MOVE_T"));
}

bool RobotSession::moveSplineAxis(int axis, const QVector<double> &points)
{
    if (!onIo())
        return offIoBool([this, axis, points] { return moveSplineAxis(axis, points); });
    if (!requireHandle())
        return false;
    if (points.size() < 2) {
        setError(QStringLiteral("ERR MOVE_SPLINE_AXIS_points"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_SPLINE_AXIS %1 %2 %3 %4")
                          .arg(handleId())
                          .arg(axis)
                          .arg(points.size())
                          .arg(packNums(points)),
                      QStringLiteral("MOVE_SPLINE_AXIS"));
}

bool RobotSession::movePvt(int axis, const QVector<double> &posVelTime)
{
    if (!onIo())
        return offIoBool([this, axis, posVelTime] { return movePvt(axis, posVelTime); });
    if (!requireHandle())
        return false;
    if (posVelTime.size() < 6 || posVelTime.size() % 3 != 0) {
        setError(QStringLiteral("ERR MOVE_PVT_points"));
        return false;
    }
    return runChecked(QStringLiteral("MOVE_PVT %1 %2 %3 %4")
                          .arg(handleId())
                          .arg(axis)
                          .arg(posVelTime.size() / 3)
                          .arg(packNums(posVelTime)),
                      QStringLiteral("MOVE_PVT"));
}

bool RobotSession::gear(int slave, int master, double ratio)
{
    if (!onIo())
        return offIoBool([this, slave, master, ratio] { return gear(slave, master, ratio); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("GEAR %1 %2 %3 %4")
                          .arg(handleId())
                          .arg(slave)
                          .arg(master)
                          .arg(ratio, 0, 'g', 10),
                      QStringLiteral("GEAR"));
}

bool RobotSession::cam(int slave, int master, const QVector<double> &table)
{
    if (!onIo())
        return offIoBool([this, slave, master, table] { return cam(slave, master, table); });
    if (!requireHandle())
        return false;
    if (table.size() % 3 != 0) {
        setError(QStringLiteral("ERR CAM_table"));
        return false;
    }
    QString line = QStringLiteral("CAM %1 %2 %3 %4")
                       .arg(handleId())
                       .arg(slave)
                       .arg(master)
                       .arg(table.size() / 3);
    if (!table.isEmpty())
        line += QLatin1Char(' ') + packNums(table);
    return runChecked(line, QStringLiteral("CAM"));
}

bool RobotSession::gantry(int axisA, int axisB, double maxCorrection)
{
    if (!onIo())
        return offIoBool([this, axisA, axisB, maxCorrection] {
            return gantry(axisA, axisB, maxCorrection);
        });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("GANTRY %1 %2 %3 %4")
                          .arg(handleId())
                          .arg(axisA)
                          .arg(axisB)
                          .arg(maxCorrection, 0, 'g', 10),
                      QStringLiteral("GANTRY"));
}

bool RobotSession::cycleStatsReset()
{
    if (!onIo())
        return offIoBool([this] { return cycleStatsReset(); });
    if (!requireHandle())
        return false;
    return runChecked(QStringLiteral("CYCLE_STATS_RESET %1").arg(handleId()),
                      QStringLiteral("CYCLE_STATS_RESET"));
}

bool RobotSession::cycleStats(QString &json)
{
    if (!onIo()) {
        bool ok = false;
        QMetaObject::invokeMethod(m_hub, [&] { ok = cycleStats(json); },
                                  Qt::BlockingQueuedConnection);
        return ok;
    }
    if (!requireHandle())
        return false;
    const CommandResult r = cmd(QStringLiteral("CYCLE_STATS %1").arg(handleId()));
    if (!r.ok) {
        setError(r.payload);
        Q_EMIT logMessage(QStringLiteral("CYCLE_STATS → %1").arg(r.payload));
        return false;
    }
    json = r.payload;
    Q_EMIT logMessage(QStringLiteral("CYCLE_STATS → %1").arg(r.payload));
    return true;
}

} // namespace etcapp
