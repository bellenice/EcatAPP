#ifndef ETCAPP_SCRIPT_RUNNER_H
#define ETCAPP_SCRIPT_RUNNER_H

#include <QObject>
#include <QSet>
#include <QString>
#include <QVariantMap>

class QProcess;
class QTemporaryFile;

namespace etcapp {

/**
 * 通过 python3 -u rtsys_dbg.py 跑用户脚本。
 * 启动前由调用方断开 Studio 网关会话；结束后再 reconnect。
 */
class ScriptRunner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)

public:
    explicit ScriptRunner(QObject *parent = nullptr);
    ~ScriptRunner() override;

    bool isRunning() const;
    int bootstrapLineCount() const { return m_bootstrapLines; }

    /**
     * 读 userScriptPath 文本，前置 bootstrap 写入临时 .py 后启动。
     * breakpoints1based：用户脚本行号（不含 bootstrap）；内部会加 offset。
     */
    bool start(const QString &userScriptPath,
               const QString &pyLibDir,
               const QString &host,
               quint16 port,
               const QString &machineEnv,
               const QSet<int> &breakpoints1based,
               int bootstrapLineCount = 4);

    /** 与 start 相同，但源码由调用方直接传入。 */
    bool startWithSource(const QString &source,
                         const QString &pyLibDir,
                         const QString &host,
                         quint16 port,
                         const QString &machineEnv,
                         const QSet<int> &breakpoints1based,
                         int bootstrapLineCount = 4);

    void stop();
    void sendDbg(const QString &jsonLine);
    void setBreakpoints(const QSet<int> &userLines1based);
    void go();
    void pause();
    void step();
    /** GUI 当前 RT 在运行时置真：脚本进程里重新 open 的机型默认没有 RT，需要自动启动。 */
    void setAutoStart(bool on) { m_autoStart = on; }

Q_SIGNALS:
    void logMessage(const QString &line);
    void stoppedAt(int userLine);
    /** 流程图运行：脚本执行到某个积木（r.trace 输出的 @@NODE:id） */
    void nodeEntered(const QString &nodeId);
    void variables(const QVariantMap &vars);
    void finished(int code);
    void runningChanged(bool running);

private:
    QString makeBootstrap(const QString &pyLibDir) const;
    bool launch(const QString &fullSource,
                const QString &pyLibDir,
                const QString &host,
                quint16 port,
                const QString &machineEnv,
                const QSet<int> &breakpoints1based,
                int bootstrapLineCount);
    void setRunning(bool on);
    void onReadyRead();
    void onFinished(int exitCode, int exitStatus);
    void handleDbgJson(const QByteArray &json);
    void flushStdoutBuffer();

    bool m_autoStart = false;
    QProcess *m_proc = nullptr;
    QTemporaryFile *m_tmp = nullptr;
    QByteArray m_stdoutBuf;
    int m_bootstrapLines = 4;
    bool m_running = false;
    int m_exitCode = 0;
};

} // namespace etcapp

#endif
