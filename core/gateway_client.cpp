#include "core/gateway_client.h"

#include <QAbstractSocket>
#include <QHostAddress>
#include <QTcpSocket>
#include <QThread>
#include <QtGlobal>

namespace etcapp {

GatewayClient::GatewayClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
{
    QObject::connect(m_socket, &QTcpSocket::disconnected, this, [this] {
        m_recvBuf.clear();
        Q_EMIT connectionChanged(false);
    });
}

GatewayClient::~GatewayClient()
{
    disconnectFromHost();
}

bool GatewayClient::isConnected() const
{
    return m_socket && m_socket->state() == QAbstractSocket::ConnectedState;
}

QString GatewayClient::peerString() const
{
    if (!isConnected())
        return QString();
    return QStringLiteral("%1:%2")
        .arg(m_socket->peerAddress().toString())
        .arg(m_socket->peerPort());
}

bool GatewayClient::connectToHost(const QString &host, quint16 port, int timeoutMs)
{
    if (isConnected())
        disconnectFromHost();

    m_recvBuf.clear();
    m_socket->connectToHost(host, port);
    if (!m_socket->waitForConnected(timeoutMs)) {
        QString why = m_socket->errorString();
        if (m_socket->error() == QAbstractSocket::ConnectionRefusedError) {
            why = QStringLiteral(
                "Connection refused：本机 %1:%2 没有进程在听。"
                "请先启动 controller_ecs_gateway。"
                "若刚才连过真机，请确认网关进程还在，必要时重新启动 controller_ecs_gateway。")
                      .arg(host)
                      .arg(port);
        }
        Q_EMIT transportError(why);
        return false;
    }
    Q_EMIT connectionChanged(true);
    return true;
}

void GatewayClient::disconnectFromHost()
{
    if (!m_socket)
        return;
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState)
            m_socket->waitForDisconnected(1000);
    }
    m_recvBuf.clear();
}

bool GatewayClient::writeLine(const QString &line)
{
    QByteArray data = line.toUtf8();
    if (!data.endsWith('\n'))
        data.append('\n');
    return writeRaw(data);
}

bool GatewayClient::writeRaw(const QByteArray &bytes)
{
    if (!isConnected())
        return false;
    const qint64 n = m_socket->write(bytes);
    if (n != bytes.size())
        return false;
    return m_socket->waitForBytesWritten(m_ioTimeoutMs);
}

CommandResult GatewayClient::parseReply(const QString &line) const
{
    CommandResult r;
    r.raw = line;
    if (line.startsWith(QLatin1String("OK"))) {
        r.ok = true;
        r.payload = line.mid(2).trimmed();
        return r;
    }
    if (line.startsWith(QLatin1String("ERR"))) {
        r.ok = false;
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
        const QStringList parts = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
#else
        const QStringList parts = line.split(QLatin1Char(' '), QString::SkipEmptyParts);
#endif
        if (parts.size() >= 2) {
            bool ok = false;
            r.code = parts[1].toInt(&ok);
            if (!ok)
                r.code = -1;
        } else {
            r.code = -1;
        }
        r.payload = line;
        return r;
    }
    r.ok = false;
    r.code = -1;
    r.payload = line.isEmpty() ? QStringLiteral("ERR empty_reply") : line;
    return r;
}

CommandResult GatewayClient::readReply()
{
    CommandResult r;
    if (!isConnected()) {
        r.payload = QStringLiteral("ERR not_connected");
        r.code = -1;
        return r;
    }

    while (true) {
        const int nl = m_recvBuf.indexOf('\n');
        if (nl >= 0) {
            QByteArray one = m_recvBuf.left(nl);
            m_recvBuf.remove(0, nl + 1);
            if (one.endsWith('\r'))
                one.chop(1);
            return parseReply(QString::fromUtf8(one));
        }
        if (!m_socket->waitForReadyRead(m_ioTimeoutMs)) {
            r.payload = QStringLiteral("ERR read_timeout: %1").arg(m_socket->errorString());
            r.code = -1;
            Q_EMIT transportError(r.payload);
            return r;
        }
        m_recvBuf.append(m_socket->readAll());
        if (m_recvBuf.size() > 8 * 1024 * 1024) {
            r.payload = QStringLiteral("ERR reply_too_large");
            r.code = -1;
            return r;
        }
    }
}

void GatewayClient::setIoTimeoutMs(int ms)
{
    m_ioTimeoutMs = qMax(200, ms);
}

CommandResult GatewayClient::transact(const QString &line, int busyRetries)
{
    CommandResult r;
    for (int attempt = 0; attempt <= busyRetries; ++attempt) {
        if (!writeLine(line)) {
            r.payload = QStringLiteral("ERR write_failed");
            r.code = -1;
            return r;
        }
        r = readReply();
        if (r.ok || r.code != -2)
            return r;
        QThread::msleep(5);
    }
    return r;
}

CommandResult GatewayClient::openSimple(const QString &mode)
{
    const QString m = mode.trimmed().toUpper();
    if (m == QLatin1String("MOCK") || m == QLatin1String("0"))
        return transact(QStringLiteral("OPEN MOCK"));
    if (m == QLatin1String("DEFAULT") || m == QLatin1String("FILE"))
        return transact(QStringLiteral("OPEN DEFAULT"));
    CommandResult r;
    r.payload = QStringLiteral("ERR -1 INVALID open_mode");
    r.code = -1;
    return r;
}

CommandResult GatewayClient::openJson(const QByteArray &jsonUtf8)
{
    if (!writeLine(QStringLiteral("OPEN"))) {
        CommandResult r;
        r.payload = QStringLiteral("ERR write_failed");
        r.code = -1;
        return r;
    }
    if (!writeRaw(jsonUtf8)) {
        CommandResult r;
        r.payload = QStringLiteral("ERR write_json_failed");
        r.code = -1;
        return r;
    }
    return readReply();
}

} // namespace etcapp
