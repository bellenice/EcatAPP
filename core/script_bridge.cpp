#include "core/script_bridge.h"

#include "core/robot_session.h"

#include <QByteArray>
#include <QHostAddress>
#include <QMutexLocker>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>

#include <sys/socket.h>
#include <unistd.h>

namespace etcapp {

namespace {

QString firstToken(const QString &line)
{
    const int sp = line.indexOf(QLatin1Char(' '));
    return (sp < 0 ? line : line.left(sp)).trimmed().toUpper();
}

QString restOf(const QString &line)
{
    const int sp = line.indexOf(QLatin1Char(' '));
    return sp < 0 ? QString() : line.mid(sp + 1).trimmed();
}

bool refill(QTcpSocket *sock, QByteArray *buf, const std::atomic<bool> *quit)
{
    while (buf->isEmpty()) {
        if (quit->load())
            return false;
        if (!sock->waitForReadyRead(200)) {
            if (sock->state() != QAbstractSocket::ConnectedState)
                return false;
            continue;
        }
        buf->append(sock->readAll());
    }
    return true;
}

bool discardJson(QTcpSocket *sock, QByteArray *buf, const std::atomic<bool> *quit)
{
    auto next = [&](char *out) -> bool {
        if (!refill(sock, buf, quit))
            return false;
        *out = buf->at(0);
        buf->remove(0, 1);
        return true;
    };
    char c = 0;
    for (;;) {
        if (!next(&c))
            return false;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
            continue;
        break;
    }
    if (c != '{' && c != '[')
        return false;
    int depth = 1;
    bool inStr = false;
    bool esc = false;
    int n = 1;
    while (depth > 0) {
        if (!next(&c))
            return false;
        if (++n > 8 * 1024 * 1024)
            return false;
        if (inStr) {
            if (esc) {
                esc = false;
                continue;
            }
            if (c == '\\') {
                esc = true;
                continue;
            }
            if (c == '"')
                inStr = false;
            continue;
        }
        if (c == '"') {
            inStr = true;
            continue;
        }
        if (c == '{' || c == '[')
            ++depth;
        else if (c == '}' || c == ']')
            --depth;
    }
    return true;
}

bool discardExact(QTcpSocket *sock, QByteArray *buf, int n, const std::atomic<bool> *quit)
{
    while (n > 0) {
        if (!refill(sock, buf, quit))
            return false;
        const int take = qMin(n, buf->size());
        buf->remove(0, take);
        n -= take;
    }
    return true;
}

bool readScriptLine(QTcpSocket *sock, QByteArray *buf, QString *line, const std::atomic<bool> *quit)
{
    while (!quit->load()) {
        const int nl = buf->indexOf('\n');
        if (nl >= 0) {
            QByteArray one = buf->left(nl);
            buf->remove(0, nl + 1);
            if (one.endsWith('\r'))
                one.chop(1);
            *line = QString::fromUtf8(one);
            return true;
        }
        if (!sock->waitForReadyRead(200)) {
            if (sock->state() != QAbstractSocket::ConnectedState)
                return false;
            continue;
        }
        buf->append(sock->readAll());
    }
    return false;
}

int tokenAt(const QString &line, int index, bool *ok)
{
    int seen = 0;
    int i = 0;
    while (i < line.size()) {
        while (i < line.size() && line.at(i).isSpace())
            ++i;
        if (i >= line.size())
            break;
        int j = i;
        while (j < line.size() && !line.at(j).isSpace())
            ++j;
        if (seen == index) {
            const int v = line.mid(i, j - i).toInt(ok);
            return v;
        }
        ++seen;
        i = j;
    }
    if (ok)
        *ok = false;
    return 0;
}

} // namespace

ScriptBridge::ScriptBridge(QObject *parent)
    : QObject(parent)
{
}

ScriptBridge::~ScriptBridge()
{
    stop();
}

bool ScriptBridge::start(RobotSession *session)
{
    stop();
    if (!session)
        return false;

    m_session = session;
    m_handleId = session->handleId();
    m_quit.store(false);
    m_port.store(0);
    m_scriptFd.store(-1);
    m_listenDone = false;

    m_thread = QThread::create([this] {
        if (!m_session->beginRelay()) {
            QMutexLocker lk(&m_listenMu);
            m_port.store(0);
            m_listenDone = true;
            m_listenCv.wakeAll();
            return;
        }
        QTcpServer server;
        const bool ok = server.listen(QHostAddress(QStringLiteral("127.0.0.1")), 0);
        {
            QMutexLocker lk(&m_listenMu);
            if (ok)
                m_port.store(server.serverPort());
            m_listenDone = true;
            m_listenCv.wakeAll();
        }
        if (ok) {
            relay(&server);
            flushInject();
        }
        m_session->endRelay();
    });
    m_thread->start();

    {
        QMutexLocker lk(&m_listenMu);
        while (!m_listenDone)
            m_listenCv.wait(&m_listenMu);
    }
    if (m_port.load() <= 0) {
        stop();
        return false;
    }
    return true;
}

void ScriptBridge::requestStop(bool estop)
{
    if (!m_session || m_handleId < 0)
        return;
    const QString line = estop ? QStringLiteral("ESTOP %1").arg(m_handleId)
                               : QStringLiteral("HOLD %1").arg(m_handleId);
    m_session->postInject(line);
}

void ScriptBridge::stop()
{
    if (!m_thread)
        return;
    m_quit.store(true);
    const int fd = m_scriptFd.load();
    if (fd >= 0)
        ::shutdown(fd, SHUT_RDWR);
    m_thread->wait();
    delete m_thread;
    m_thread = nullptr;
    m_scriptFd.store(-1);
    if (m_session)
        m_session->endRelay();
    m_session = nullptr;
    m_port.store(0);
}

void ScriptBridge::flushInject()
{
    if (m_session)
        m_session->flushPendingInject();
}

QString ScriptBridge::forward(const QString &line)
{
    const QString cmd = firstToken(line);
    int timeout = 10000;
    if (cmd == QLatin1String("START")) {
        timeout = 50000;
    } else if (cmd == QLatin1String("WAIT_IDLE")) {
        bool ok = false;
        const int ms = tokenAt(line, 2, &ok);
        timeout = qBound(3000, (ok ? ms : 5000) + 5000, 3600000 + 8000);
    }
    const CommandResult r = m_session->relayExchange(line, timeout);
    if (!r.raw.isEmpty())
        return r.raw;
    return r.payload.isEmpty() ? QStringLiteral("ERR empty_reply") : r.payload;
}

QString ScriptBridge::replyOpen(QTcpSocket *sock, QByteArray *buf, const QString &line)
{
    const QString arg = restOf(line).toUpper();
    if (arg.isEmpty()) {
        if (!discardJson(sock, buf, &m_quit))
            return QStringLiteral("ERR -1 INVALID open_json");
    } else if (arg != QLatin1String("MOCK") && arg != QLatin1String("0") &&
               arg != QLatin1String("DEFAULT") && arg != QLatin1String("FILE")) {
        bool ok = false;
        const int n = arg.toInt(&ok);
        if (!ok || n <= 0 || !discardExact(sock, buf, n, &m_quit))
            return QStringLiteral("ERR -1 INVALID open");
    }
    return QStringLiteral("OK %1").arg(m_handleId);
}

void ScriptBridge::relay(QTcpServer *server)
{
    while (!m_quit.load()) {
        if (!server->waitForNewConnection(200))
            continue;
        QTcpSocket *sock = server->nextPendingConnection();
        if (!sock)
            continue;
        m_scriptFd.store(static_cast<int>(sock->socketDescriptor()));
        Q_EMIT logMessage(QStringLiteral("脚本已接上本机转发，网关连接保持"));
        QByteArray buf;
        QString line;
        while (readScriptLine(sock, &buf, &line, &m_quit)) {
            if (line.trimmed().isEmpty())
                continue;
            const QString cmd = firstToken(line);
            QString reply;
            if (cmd == QLatin1String("PING"))
                reply = QStringLiteral("OK PONG");
            else if (cmd == QLatin1String("CLOSE") || cmd == QLatin1String("SHUTDOWN"))
                reply = QStringLiteral("OK");
            else if (cmd == QLatin1String("OPEN"))
                reply = replyOpen(sock, &buf, line);
            else {
                flushInject();
                reply = forward(line);
            }
            if (sock->state() != QAbstractSocket::ConnectedState)
                break;
            sock->write(reply.toUtf8());
            sock->write("\n");
            sock->waitForBytesWritten(3000);
        }
        flushInject();
        m_scriptFd.store(-1);
        sock->disconnectFromHost();
        break;
    }
}

} // namespace etcapp
