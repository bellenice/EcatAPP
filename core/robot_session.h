#ifndef ETCAPP_ROBOT_SESSION_H
#define ETCAPP_ROBOT_SESSION_H

#include "core/gateway_types.h"

#include <QObject>
#include <QString>

class QTimer;

namespace etcapp {

class GatewayClient;

/**
 * 独占一条 gateway 连接的会话：连接 → OPEN → START → 命令/快照。
 * 手动点动与后续 Python Runner 都应经本类代发，避免双 TCP。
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

    SessionPhase phase() const { return m_phase; }
    qint64 handleId() const { return m_handleId; }
    QString lastError() const { return m_lastError; }
    Snapshot lastSnapshot() const { return m_lastSnapshot; }
    bool hasMachine() const { return m_handleId >= 0; }

    GatewayClient *client() const { return m_client; }

    QString host() const { return m_host; }
    quint16 port() const { return m_port; }
    OpenMode openMode() const { return m_openMode; }
    QString machinePath() const { return m_machinePath; }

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
    /** 阻塞直到到位、故障或超时。会暂时停住界面线程。 */
    bool waitIdle(int timeoutMs, double tol = 1e-3);
    bool setAxisLimits(int axis, double vmax, double amax, double jerk);
    bool getAxisLimits(int axis, double &vmax, double &amax, double &jerk);
    bool axisInfo(int axis, QString &unit, double &lead);
    bool setLookahead(bool enable, double blendMm);
    bool pathEnd();
    bool fetchSnapshot();

    void setPollingEnabled(bool on);
    void setPollIntervalMs(int ms);

Q_SIGNALS:
    void phaseChanged(etcapp::SessionPhase phase);
    void logMessage(const QString &line);
    void snapshotUpdated(const etcapp::Snapshot &snap);
    void errorOccurred(const QString &message);

private:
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
    SessionPhase m_phase = SessionPhase::Disconnected;
    qint64 m_handleId = -1;
    QString m_lastError;
    Snapshot m_lastSnapshot;

    QString m_host;
    quint16 m_port = 5555;
    OpenMode m_openMode = OpenMode::Mock;
    QString m_machinePath;
    bool m_haveLastSettings = false;
};

} // namespace etcapp

#endif
