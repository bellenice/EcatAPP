#ifndef ETCAPP_ROBOT_SESSION_H
#define ETCAPP_ROBOT_SESSION_H

#include "core/gateway_types.h"

#include <QMutex>
#include <QObject>
#include <QString>
#include <QVector>

#include <atomic>
#include <functional>

class QThread;
class QTimer;

namespace etcapp {

class GatewayClient;

/**
 * 独占一条 gateway 连接的会话：连接 → OPEN → START → 命令/快照。
 * 手动点动经本类发到网关。脚本运行时套接字借给 ScriptBridge 转发，不另开连接。
 */
class RobotSession : public QObject
{
    Q_OBJECT

public:
    enum class OpenMode {
        Mock,
        Default,
        MachineFile
    };

    explicit RobotSession(QObject *parent = nullptr);
    ~RobotSession() override;

    SessionPhase phase() const;
    qint64 handleId() const;
    QString lastError() const;
    Snapshot lastSnapshot() const;
    bool hasMachine() const;

    GatewayClient *client() const { return m_client; }

    QString host() const;
    quint16 port() const;
    OpenMode openMode() const;
    QString machinePath() const;

    /** 测试里需要同步等到网关回复。界面上保持关闭，避免卡住。 */
    void setCallsBlocking(bool on) { m_blockCalls.store(on); }
    bool callsBlocking() const { return m_blockCalls.load(); }

    /** 正在等网关回复。关掉窗口或点断开时，用来打断这次等待。 */
    bool ioBusy() const;
    void abortIo();

    /** 把一段只碰会话、不碰界面的工作丢到通讯线程，按提交顺序执行。 */
    void post(const std::function<void()> &fn);

    /** 空=Mock，"DEFAULT"=Default，否则机型文件路径。 */
    QString machineEnvValue() const;

    /** 用上次成功的 host/port/mode/path 重新 connectGateway + openMachine。 */
    bool reconnectLast();

public Q_SLOTS:
    /** TCP 连接并 PING。成功进入 TcpConnected。 */
    bool connectGateway(const QString &host, quint16 port);

    /**
     * OPEN 机型。Mock / Default 不读文件；MachineFile 上传 path 内容。
     * @param startRtAfterOpen 为 true 时接着 START（仿真可开；真机建议 false，由界面单独点启动 RT）
     */
    bool openMachine(OpenMode mode, const QString &machinePath = QString(),
                     bool startRtAfterOpen = false);

    /** CLOSE + 断开 TCP。 */
    void disconnectGateway();

    bool startRt();
    bool stopRt();
    bool enable();
    bool disable();
    /**
     * 急停：下发网关 ESTOP（ecs_estop）。任何运动（含插补）立即停住，
     * 驱动器禁能、总控进入故障。恢复要先「清故障」再「使能」。
     */
    bool estop();
    /**
     * 停止点动：单轴点动与笛卡尔点动速度清零，保持使能。
     * 只对点动有效：SDK 目前没有插补（MOVING）时的减速停止接口，
     * 此时返回 false，调用方应提示用急停。
     */
    bool stopJog();
    /**
     * 让笛卡尔控制器的内部指令位姿与当前轴位置重新同步（静默发一次 ENABLE）。
     *
     * 规避 SDK 缺陷：直线运行过之后，若又做了轴级运动（JOG_AXIS / MOVE_ABS / MOVE_REL），
     * 控制器内部位姿过期，下一条 MOVE_LINE 会被判「跟随误差超限」而无提示进入故障。
     * 已使能时 ENABLE 不改变使能状态（Mock 实测）；真机行为请在安全条件下确认。
     * SDK 修复后（moveLineSCurve 入口同步位姿）可删除此函数及调用点。
     */
    bool resyncCartesian();
    bool clearFault();
    /** 控制器最近一次错误文本（LASTERR）。故障时用来告诉用户原因。 */
    QString controllerLastError();
    bool home();
    bool moveAbs(int axis, double pos);
    bool moveRel(int axis, double delta);
    bool jogAxis(int axis, double velocity);
    bool jogCart(double vx, double vy, double vz,
                 double va = 0, double vb = 0, double vc = 0);
    bool moveJoints(const QVector<double> &positions);
    bool moveLine(const QVector<double> &start, const QVector<double> &end,
                  double vmax, double amax);
    bool moveCart(const QVector<double> &start, const QVector<double> &end,
                  double vmax, double amax);
    /** 等到到位、故障或超时。界面调用只是提交，不卡住窗口。 */
    bool waitIdle(int timeoutMs, double tol = 1e-3);
    bool setAxisLimits(int axis, double vmax, double amax, double jerk);
    bool getAxisLimits(int axis, double &vmax, double &amax, double &jerk);
    bool axisInfo(int axis, QString &unit, double &lead);
    bool setLookahead(bool enable, double blendMm);
    bool pathEnd();
    /** 减速停下当前轨迹，周期和使能保持。 */
    bool hold();
    bool moveArcR(const QVector<double> &start, const QVector<double> &end,
                  double radius, bool clockwise, double vmax, double amax);
    bool moveArcVia(const QVector<double> &start, const QVector<double> &via,
                    const QVector<double> &end, double vmax, double amax);
    bool moveArcCenter(const QVector<double> &start, const QVector<double> &end,
                       double cx, double cy, double cz, bool clockwise,
                       double vmax, double amax);
    bool moveHelix(const QVector<double> &start, double cx, double cy, double cz,
                   double ax, double ay, double az, double radius, double lead,
                   double turns, double vmax, double amax);
    bool movePoly(const QVector<double> &start, const QVector<double> &end,
                  int order, double vmax, double amax);
    /** poses 按每 6 个数一个位姿排，至少 2 个位姿。 */
    bool moveSpline(const QVector<double> &poses, double vmax, double amax);
    bool moveT(int axis, double position);
    bool moveSplineAxis(int axis, const QVector<double> &points);
    /** 按位置、速度、时间重复，至少 2 点。 */
    bool movePvt(int axis, const QVector<double> &posVelTime);
    /** ratio 为 0 时脱开从轴。 */
    bool gear(int slave, int master, double ratio);
    /** 每点 3 个数：主轴位置、从轴位置、从轴速度。空表脱开。 */
    bool cam(int slave, int master, const QVector<double> &table);
    /** maxCorrection 小于 0 时脱开。 */
    bool gantry(int axisA, int axisB, double maxCorrection);
    bool cycleStatsReset();
    bool cycleStats(QString &json);
    bool fetchSnapshot();
    /** 读完全部轴限幅后发 limitsUpdated，不占用界面线程。 */
    void refreshLimits();

    void setPollingEnabled(bool on);
    void setPollIntervalMs(int ms);

    /** 脚本转发：暂停快照轮询，命令仍走这条连接。可在通讯线程外调用。 */
    bool beginRelay();
    void endRelay();
    CommandResult relayExchange(const QString &line, int timeoutMs);
    void flushPendingInject();
    void postInject(const QString &line);
    bool relayActive() const { return m_relay.load(); }

Q_SIGNALS:
    void phaseChanged(etcapp::SessionPhase phase);
    void logMessage(const QString &line);
    void snapshotUpdated(const etcapp::Snapshot &snap);
    void faultDetailReady(const QString &detail);
    void limitsUpdated(const QVector<double> &vmax, const QVector<double> &amax, const QVector<double> &jerk);
    void errorOccurred(const QString &message);

private:
    bool onIo() const;
    bool offIoBool(const std::function<bool()> &fn);
    void offIoVoid(const std::function<void()> &fn);
    void publishHandle(qint64 id);
    void publishLink(const QString &host, quint16 port, OpenMode mode, const QString &path, bool have);

    bool requireHandle();
    bool runChecked(const QString &cmd, const QString &what);
    bool movePoseCmd(const QString &opcode, const QVector<double> &start,
                     const QVector<double> &end, double vmax, double amax);
    void setPhase(SessionPhase p);
    void setError(const QString &msg);
    bool parseSnapshotJson(const QString &json, Snapshot *out) const;
    CommandResult cmd(const QString &line);

    GatewayClient *m_client = nullptr;
    QTimer *m_pollTimer = nullptr;
    QThread *m_ioThread = nullptr;
    QObject *m_hub = nullptr;
    mutable QMutex m_stateMu;
    SessionPhase m_phase = SessionPhase::Disconnected;
    qint64 m_handleId = -1;
    QString m_lastError;
    Snapshot m_lastSnapshot;
    bool m_faultAnnounced = false;

    QString m_host;
    quint16 m_port = 5555;
    OpenMode m_openMode = OpenMode::Mock;
    QString m_machinePath;
    bool m_haveLastSettings = false;
    std::atomic<bool> m_relay{false};
    std::atomic<bool> m_blockCalls{false};
    std::atomic<bool> m_aborting{false};
};

} // namespace etcapp

#endif
