#include "core/script_runner.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryFile>
#include <QTextStream>
#include <QTimer>

namespace etcapp {

ScriptRunner::ScriptRunner(QObject *parent)
    : QObject(parent)
    , m_proc(new QProcess(this))
{
    m_proc->setProcessChannelMode(QProcess::MergedChannels);
    QObject::connect(m_proc, &QProcess::readyReadStandardOutput,
                     this, &ScriptRunner::onReadyRead);
    QObject::connect(m_proc,
                     QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                     this, [this](int code, QProcess::ExitStatus st) {
                         onFinished(code, static_cast<int>(st));
                     });
}

ScriptRunner::~ScriptRunner()
{
    stop();
}

bool ScriptRunner::isRunning() const
{
    return m_running;
}

void ScriptRunner::setRunning(bool on)
{
    if (m_running == on)
        return;
    m_running = on;
    Q_EMIT runningChanged(on);
}

QString ScriptRunner::makeBootstrap(const QString &pyLibDir) const
{
    // 与用户约定约 4 行；路径用 repr 风格转义避免反斜杠/引号问题。
    const QString pylib = QDir::toNativeSeparators(pyLibDir);
    QString escaped;
    escaped.reserve(pylib.size() + 8);
    for (QChar c : pylib) {
        if (c == QLatin1Char('\\') || c == QLatin1Char('\''))
            escaped.append(QLatin1Char('\\'));
        escaped.append(c);
    }
    return QStringLiteral(
               "import sys,os; sys.path.insert(0, '%1')\n"
               "from robot_gateway import Robot\n"
               "r=Robot(os.environ['ETCAPP_HOST'], int(os.environ['ETCAPP_PORT'])); "
               "r.connect(); r.open(os.environ.get('ETCAPP_MACHINE',''))\n"
               "if os.environ.get('ETCAPP_AUTOSTART') == '1': r.ensure_started()\n"
               "print('ready', flush=True)\n")
        .arg(escaped);
}

bool ScriptRunner::start(const QString &userScriptPath,
                         const QString &pyLibDir,
                         const QString &host,
                         quint16 port,
                         const QString &machineEnv,
                         const QSet<int> &breakpoints1based,
                         int bootstrapLineCount)
{
    QFile f(userScriptPath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        Q_EMIT logMessage(QStringLiteral("无法读取脚本: %1").arg(userScriptPath));
        return false;
    }
    const QString source = QString::fromUtf8(f.readAll());
    return startWithSource(source, pyLibDir, host, port, machineEnv,
                           breakpoints1based, bootstrapLineCount);
}

bool ScriptRunner::startWithSource(const QString &source,
                                   const QString &pyLibDir,
                                   const QString &host,
                                   quint16 port,
                                   const QString &machineEnv,
                                   const QSet<int> &breakpoints1based,
                                   int bootstrapLineCount)
{
    return launch(source, pyLibDir, host, port, machineEnv, breakpoints1based,
                  bootstrapLineCount);
}

bool ScriptRunner::launch(const QString &fullSource,
                          const QString &pyLibDir,
                          const QString &host,
                          quint16 port,
                          const QString &machineEnv,
                          const QSet<int> &breakpoints1based,
                          int bootstrapLineCount)
{
    if (isRunning()) {
        Q_EMIT logMessage(QStringLiteral("已有脚本在运行"));
        return false;
    }
    if (pyLibDir.isEmpty() || !QDir(pyLibDir).exists()) {
        Q_EMIT logMessage(QStringLiteral("无效的 python 库目录"));
        return false;
    }
    const QString dbg = QDir(pyLibDir).filePath(QStringLiteral("rtsys_dbg.py"));
    if (!QFileInfo::exists(dbg)) {
        Q_EMIT logMessage(QStringLiteral("找不到 rtsys_dbg.py: %1").arg(dbg));
        return false;
    }

    m_bootstrapLines = bootstrapLineCount > 0 ? bootstrapLineCount : 4;
    const QString boot = makeBootstrap(pyLibDir);
    // 若调用方传入的 bootstrapLineCount 与实际行数不一致，以实际为准
    const int actualBoot = boot.count(QLatin1Char('\n'));
    if (actualBoot > 0)
        m_bootstrapLines = actualBoot;

    delete m_tmp;
    m_tmp = new QTemporaryFile(QDir::tempPath() + QStringLiteral("/etcapp_XXXXXX.py"), this);
    if (!m_tmp->open()) {
        Q_EMIT logMessage(QStringLiteral("无法创建临时脚本"));
        delete m_tmp;
        m_tmp = nullptr;
        return false;
    }
    {
        QTextStream out(m_tmp);
        out << boot << fullSource;
        if (!fullSource.endsWith(QLatin1Char('\n')))
            out << QLatin1Char('\n');
        out.flush();
    }
    m_tmp->flush();
    m_tmp->setAutoRemove(true);
    const QString path = m_tmp->fileName();

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("ETCAPP_HOST"), host);
    env.insert(QStringLiteral("ETCAPP_PORT"), QString::number(port));
    env.insert(QStringLiteral("ETCAPP_MACHINE"), machineEnv);
    env.insert(QStringLiteral("ETCAPP_AUTOSTART"), m_autoStart ? QStringLiteral("1") : QStringLiteral("0"));
    const QString oldPy = env.value(QStringLiteral("PYTHONPATH"));
    env.insert(QStringLiteral("PYTHONPATH"),
               oldPy.isEmpty() ? pyLibDir
                               : (pyLibDir + QLatin1Char(':') + oldPy));
    m_proc->setProcessEnvironment(env);
    m_proc->setWorkingDirectory(pyLibDir);

    m_stdoutBuf.clear();
    m_exitCode = 0;
    setRunning(true);
    m_proc->start(QStringLiteral("python3"),
                  QStringList{QStringLiteral("-u"), dbg, path});
    if (!m_proc->waitForStarted(3000)) {
        Q_EMIT logMessage(QStringLiteral("启动 python3 失败"));
        setRunning(false);
        return false;
    }

    // 稍后再下发断点，避免 dbg 尚未进入 cmd 循环
    QSet<int> bps = breakpoints1based;
    QTimer::singleShot(200, this, [this, bps]() {
        if (isRunning())
            setBreakpoints(bps);
    });
    return true;
}

void ScriptRunner::stop()
{
    if (m_proc->state() == QProcess::NotRunning)
        return;
    m_proc->kill();
    m_proc->waitForFinished(2000);
}

void ScriptRunner::sendDbg(const QString &jsonLine)
{
    if (m_proc->state() == QProcess::NotRunning)
        return;
    QByteArray line = jsonLine.toUtf8();
    if (!line.endsWith('\n'))
        line.append('\n');
    m_proc->write(line);
}

void ScriptRunner::setBreakpoints(const QSet<int> &userLines1based)
{
    QStringList nums;
    nums.reserve(userLines1based.size());
    for (int ln : userLines1based) {
        if (ln >= 1)
            nums << QString::number(ln + m_bootstrapLines);
    }
    sendDbg(QStringLiteral("{\"cmd\":\"breaks\",\"lines\":[%1]}")
                .arg(nums.join(QLatin1Char(','))));
}

void ScriptRunner::go()
{
    sendDbg(QStringLiteral("{\"cmd\":\"go\"}"));
}

void ScriptRunner::pause()
{
    sendDbg(QStringLiteral("{\"cmd\":\"pause\"}"));
}

void ScriptRunner::step()
{
    sendDbg(QStringLiteral("{\"cmd\":\"step\"}"));
}

void ScriptRunner::flushStdoutBuffer()
{
    int idx = 0;
    while ((idx = m_stdoutBuf.indexOf('\n')) >= 0) {
        const QByteArray raw = m_stdoutBuf.left(idx);
        m_stdoutBuf = m_stdoutBuf.mid(idx + 1);
        const QString line = QString::fromUtf8(raw);
        if (line.startsWith(QLatin1String("@@RTSYS:"))) {
            handleDbgJson(raw.mid(8));
            continue;
        }
        if (!line.isEmpty())
            Q_EMIT logMessage(line);
    }
}

void ScriptRunner::onReadyRead()
{
    m_stdoutBuf += m_proc->readAllStandardOutput();
    flushStdoutBuffer();
}

void ScriptRunner::handleDbgJson(const QByteArray &json)
{
    QJsonParseError pe{};
    const QJsonDocument d = QJsonDocument::fromJson(json, &pe);
    if (pe.error != QJsonParseError::NoError || !d.isObject())
        return;
    const QJsonObject o = d.object();
    const QString ev = o.value(QStringLiteral("ev")).toString();
    if (ev == QLatin1String("stdout")) {
        const QString text = o.value(QStringLiteral("text")).toString();
        if (text.startsWith(QLatin1String("@@NODE:")))
            Q_EMIT nodeEntered(text.mid(7).trimmed()); // 节点追踪不进输出面板
        else
            Q_EMIT logMessage(text);
    } else if (ev == QLatin1String("stopped")) {
        const int fileLine = o.value(QStringLiteral("line")).toInt();
        Q_EMIT stoppedAt(fileLine - m_bootstrapLines);
    } else if (ev == QLatin1String("vars")) {
        QVariantMap map;
        const QJsonObject v = o.value(QStringLiteral("vars")).toObject();
        for (auto it = v.begin(); it != v.end(); ++it)
            map.insert(it.key(), it.value().toVariant());
        Q_EMIT variables(map);
    } else if (ev == QLatin1String("done")) {
        m_exitCode = o.value(QStringLiteral("code")).toInt();
        Q_EMIT logMessage(QStringLiteral("脚本结束，exit=%1").arg(m_exitCode));
    } else if (ev == QLatin1String("error")) {
        Q_EMIT logMessage(QStringLiteral("[错误] ") +
                          o.value(QStringLiteral("text")).toString());
    }
}

void ScriptRunner::onFinished(int exitCode, int /*exitStatus*/)
{
    flushStdoutBuffer();
    if (!m_stdoutBuf.isEmpty()) {
        const QString line = QString::fromUtf8(m_stdoutBuf);
        m_stdoutBuf.clear();
        if (!line.isEmpty() && !line.startsWith(QLatin1String("@@RTSYS:")))
            Q_EMIT logMessage(line);
    }
    setRunning(false);
    Q_EMIT finished(exitCode != 0 ? exitCode : m_exitCode);
}

} // namespace etcapp
