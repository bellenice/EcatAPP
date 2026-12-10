#ifndef VISUALPAGE_H
#define VISUALPAGE_H

#include "widgets/flowmodel.h"

#include <QByteArray>
#include <QSet>
#include <QStringList>
#include <QWidget>

class FlowCanvas;
class FlowProps;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QScrollArea;
class QSplitter;
class QToolButton;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;

namespace etcapp {
class RobotSession;
}

/**
 * 图形化编程页（结构化流程图）。
 *
 *   左：积木调色板（可搜索，双击插入，或拖进画布）
 *   中：流程图画布 + 工具栏（运行 / 暂停 / 单步 / 停止 / 撤销 / 示例 / 缩放 / 代码预览）
 *   右：选中积木的参数（含示教取点、该积木生成的 Python）
 *
 * 运行直接在本页完成：当前执行的积木高亮，可设断点、单步。
 */
class VisualPage : public QWidget
{
    Q_OBJECT

public:
    explicit VisualPage(QWidget *parent = nullptr);
    ~VisualPage() override;

    void setSession(etcapp::RobotSession *session);

    // 工程文件读写（兼容旧版连线格式：打开时自动转换）
    QByteArray graphJson() const;
    bool setGraphJson(const QByteArray &json, QString *error = nullptr);
    void resetGraph();

    /** 把流程生成的 Python 交给「程序」页（可单独编辑、保存）。 */
    void generatePython();

    // 供测试/自动化
    flow::Program *program() { return &m_prog; }
    FlowCanvas *canvas() { return m_canvas; }
    QString lastRunCode() const { return m_lastGen.code; }

    int runState() const { return m_runState; }
    QString statusText() const;
    void loadExample(int index);

public Q_SLOTS:
    void runFlow();
    void setRunState(int state); // 0 空闲 1 运行中 2 暂停
    void onNodeEntered(const QString &nodeId);
    void onStoppedAt(int userLine);
    void onRunFinished(int exitCode);
    void undo();
    void redo();

Q_SIGNALS:
    void pythonGenerated(const QString &code);
    void runRequested(const QString &code, const QSet<int> &breakpointLines);
    void stopRequested();
    void pauseRequested();
    void resumeRequested();
    void stepRequested();
    void breakpointsChanged(const QSet<int> &lines);
    void logMessage(const QString &line);

protected:
    void resizeEvent(QResizeEvent *e) override;

private:
    void buildUi();
    QToolButton *makeTool(const QString &tip, int icon, bool checkable = false);
    void populatePalette();
    void filterPalette(const QString &text);
    void commit(const QString &label);
    void restore(const QByteArray &json);
    void afterLoad();
    void regen();
    void updateStatus();
    void updateButtons();
    void showIssuesMenu();
    void showHelp();
    void clearAll();
    void syncAxisNames();
    int axisCount() const;
    QSet<int> breakpointLines() const;
    void highlightCodeFor(const flow::Node *n);
    bool checkPython(const flow::GenResult &g);

    flow::Program m_prog;
    flow::GenResult m_genView;  // 预览用（不含 trace）
    flow::GenResult m_lastGen;  // 最近一次运行用（含 trace）
    FlowCanvas *m_canvas = nullptr;
    FlowProps *m_props = nullptr;
    QScrollArea *m_scroll = nullptr;
    QSplitter *m_split = nullptr;
    QTreeWidget *m_palette = nullptr;
    QLineEdit *m_search = nullptr;
    QPlainTextEdit *m_code = nullptr;
    QLabel *m_status = nullptr;
    QToolButton *m_issuesBtn = nullptr;
    QLabel *m_zoomLabel = nullptr;
    QToolButton *m_btnRun = nullptr, *m_btnPause = nullptr, *m_btnStep = nullptr, *m_btnStop = nullptr;
    QToolButton *m_btnUndo = nullptr, *m_btnRedo = nullptr, *m_btnCode = nullptr;
    QTimer *m_regenTimer = nullptr;

    etcapp::RobotSession *m_session = nullptr;
    QStringList m_unitSig;

    QList<QByteArray> m_undo, m_redo;
    QByteArray m_cur;

    int m_runState = 0;
    bool m_stepping = false;
    bool m_stepFromIdle = false;
    QString m_runningNode;
    QString m_runningTitle;
    QString m_resultText; // 最近一次运行的结果提示；下次编辑或运行前一直保留
};

#endif
