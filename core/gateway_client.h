#ifndef ETCAPP_GATEWAY_CLIENT_H
#define ETCAPP_GATEWAY_CLIENT_H

#include "core/gateway_types.h"

#include <QByteArray>
#include <QObject>
#include <QString>

class QTcpSocket;

namespace etcapp {

/**
 * 行文本 TCP 网关客户端（与 controller_ecs_gateway 协议一致）。
 * P0：在 GUI 线程同步收发；单连接由上层 Session 独占。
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

    QTcpSocket *m_socket = nullptr;
    QByteArray m_recvBuf;
    int m_ioTimeoutMs = 10000;
};

} // namespace etcapp

#endif
