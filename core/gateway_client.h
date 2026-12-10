#ifndef ETCAPP_GATEWAY_CLIENT_H
#define ETCAPP_GATEWAY_CLIENT_H

#include "core/gateway_types.h"

#include <QByteArray>
#include <QMutex>
#include <QObject>
#include <QString>

#include <atomic>

class QTcpSocket;

namespace etcapp {

/**
 * 行文本 TCP 网关客户端（与 controller_ecs_gateway 协议一致）。
 * 同步收发，调用方必须在通讯线程上。单连接由 RobotSession 独占。
 */
class GatewayClient : public QObject
{
    Q_OBJECT

public:
    explicit GatewayClient(QObject *parent = nullptr);
    ~GatewayClient() override;

    bool isConnected() const;
    QString peerString() const;

    bool connectToHost(const QString &host, quint16 port, int timeoutMs = 3000);
    void disconnectFromHost();

    /** 发一行命令并读一行回复。BUSY(-2) 时短暂重试。 */
    CommandResult transact(const QString &line, int busyRetries = 8);

    /** START / WAIT_IDLE 会占住连接；调用前把超时调到大于等待时间。 */
    void setIoTimeoutMs(int ms);
    int ioTimeoutMs() const { return m_ioTimeoutMs; }

    /**
     * 脚本转发时打开：读回复按短间隔轮询，便于在 WAIT_IDLE 期间插入急停/减速停。
     * 只在拥有该套接字的线程上开关。
     */
    void setInjectEnabled(bool on);
    /** 任意线程。下一条读回复时把这一行写进同一条网关连接。 */
    void postInject(const QString &line);
    bool hasPendingInject() const;
    QString takePendingInject();
    bool didInject() const { return m_didInject; }
    void clearDidInject() { m_didInject = false; }
    /** 再读一行回复（急停插入后网关还会回一条 OK）。 */
    CommandResult readOne();

    /** 正在等套接字。关窗口或断开时用来打断这次等待。 */
    bool ioBusy() const { return m_busy.load() > 0; }
    void wakeReader();

    /** OPEN MOCK / OPEN DEFAULT */
    CommandResult openSimple(const QString &mode);

    /** OPEN\\n + 整份 JSON 字节（机型文件内容） */
    CommandResult openJson(const QByteArray &jsonUtf8);

Q_SIGNALS:
    void connectionChanged(bool connected);
    void transportError(const QString &message);

private:
    CommandResult readReply();
    CommandResult parseReply(const QString &line) const;
    bool writeLine(const QString &line);
    bool writeRaw(const QByteArray &bytes);

    void pumpInject();

    QTcpSocket *m_socket = nullptr;
    QByteArray m_recvBuf;
    int m_ioTimeoutMs = 10000;
    bool m_injectEnabled = false;
    bool m_didInject = false;
    mutable QMutex m_injectMu;
    QString m_injectLine;
    std::atomic<int> m_fd{-1};
    std::atomic<int> m_busy{0};
};

} // namespace etcapp

#endif
