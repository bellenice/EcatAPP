#ifndef ETCAPP_SCRIPT_BRIDGE_H
#define ETCAPP_SCRIPT_BRIDGE_H

#include <QMutex>
#include <QObject>
#include <QString>
#include <QWaitCondition>

#include <atomic>

class QByteArray;
class QTcpServer;
class QTcpSocket;

class QThread;

namespace etcapp {

class RobotSession;

/**
 * 界面已经占着网关时，给脚本开一个本机端口。
 * 脚本的行协议从这里过，仍由原来的那条 TCP 发给网关。
 * OPEN / CLOSE / SHUTDOWN 不转发给网关，避免放开主站、停掉实时任务。
 */
class ScriptBridge : public QObject
{
    Q_OBJECT

public:
    explicit ScriptBridge(QObject *parent = nullptr);
    ~ScriptBridge() override;

    /** 界面线程。成功后 port() 可给脚本连接。失败时会话已还原。 */
    bool start(RobotSession *session);
    /** 在当前网关命令进行中插入一行。estop 为真发 ESTOP，否则发 HOLD。 */
    void requestStop(bool estop);
    /** 结束转发并等套接字回到会话。可重复调用。 */
    void stop();

    bool active() const { return m_thread != nullptr; }
    quint16 port() const { return static_cast<quint16>(m_port.load()); }

Q_SIGNALS:
    void logMessage(const QString &line);

private:
    void relay(QTcpServer *server);
    void flushInject();
    QString forward(const QString &line);
    QString replyOpen(QTcpSocket *sock, QByteArray *buf, const QString &line);

    RobotSession *m_session = nullptr;
    QThread *m_thread = nullptr;
    qint64 m_handleId = -1;
    std::atomic<bool> m_quit{false};
    std::atomic<int> m_port{0};
    std::atomic<int> m_scriptFd{-1};
    QMutex m_listenMu;
    QWaitCondition m_listenCv;
    bool m_listenDone = false;
};

} // namespace etcapp

#endif
