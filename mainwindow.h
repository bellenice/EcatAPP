#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "core/gateway_types.h"
#include "core/project.h"

#include <QMainWindow>
#include <QSet>
#include <functional>

class QHBoxLayout;
class QLabel;
class QMenuBar;
class QStackedWidget;
class QTabBar;
class QTabWidget;
class QTableWidget;
class QToolBar;
class QToolButton;
class QWidget;

class OutputPanel;
class StatusPanel;
class ScriptPage;
class VisualPage;
class ManualPage;
class ScopeWidget;
class ProjectTree;

namespace ads {
class CDockManager;
class CDockWidget;
}

namespace etcapp {
class RobotSession;
class ScriptRunner;
class ScriptBridge;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    ads::CDockWidget *createDock(const QString &title, QWidget *content);
    void createRibbon();
    void createMenus();
    void wireSession();
    void wireRunner();
    void updateActionEnable();
    void refreshStatusBar();
    void log(const QString &line);
    QString pythonLibDir() const;

    QWidget *makeRibbonPage();
    QHBoxLayout *beginRibbonGroup(QWidget *page, const QString &title);
    QToolButton *addRibbonButton(QHBoxLayout *row, const QString &text, const QString &tip,
                                 const std::function<void()> &handler,
                                 const QString &objectName = QString());
    void polishButton(QToolButton *button, bool active);

    void showCenter(QWidget *page);
    void showBottomTab(int index);
    void loadScriptFile(const QString &path, bool confirm);
    void saveVisualBesideProject();
    void loadVisualBesideProject();

    void onConnect();
    void onDisconnect();
    void onEnable();
    void onDisable();
    void onEstop();
    void onClearFault();
    void onStartRt();
    void onStopRt();
    void onHome();
    void onNewProject();
    void onOpenProject();
    void onSaveProject();
    void onSaveScript();
    void onRunScript();
    void onFlowRunRequested(const QString &code, const QSet<int> &breakpoints);
    bool startRun(const QString &source, const QSet<int> &breakpoints, bool isFlow);
    void onStopScript();
    void onDbgGo();
    void onDbgPause();
    void onDbgStep();
    void onBreakpointsChanged();
    void onScriptFinished(int code);
    void tryReconnect(int attemptsLeft);
    void onMotionRecorded(const QString &line);
    void onPythonGenerated(const QString &code);
    void onScriptActivated(const QString &path);

    ads::CDockManager *m_dockManager = nullptr;
    QTabWidget *m_centerTabs = nullptr;
    QTabWidget *m_bottomTabs = nullptr;
    QTableWidget *m_varTable = nullptr;
    QToolBar *m_ribbon = nullptr;
    QTabBar *m_categoryTabs = nullptr;
    QStackedWidget *m_ribbonPages = nullptr;
    QMenuBar *m_fileMenuBar = nullptr;
    QMenuBar *m_windowMenuBar = nullptr;

    etcapp::RobotSession *m_session = nullptr;
    etcapp::ScriptRunner *m_runner = nullptr;
    etcapp::ScriptBridge *m_bridge = nullptr;
    etcapp::EtcProject m_project;

    OutputPanel *m_output = nullptr;
    StatusPanel *m_status = nullptr;
    ScriptPage *m_scriptPage = nullptr;
    VisualPage *m_visualPage = nullptr;
    ManualPage *m_manualPage = nullptr;
    ScopeWidget *m_scope = nullptr;
    ProjectTree *m_projectTree = nullptr;
    ads::CDockWidget *m_bottomDock = nullptr;
    bool m_flowRun = false; // 当前运行的是流程图（否则是程序页脚本）

    QLabel *m_sbConn = nullptr;
    QLabel *m_sbFlags = nullptr;

    QToolButton *m_btnConnect = nullptr;
    QToolButton *m_btnDisconnect = nullptr;
    QToolButton *m_btnEnable = nullptr;
    QToolButton *m_btnDisable = nullptr;
    QToolButton *m_btnClearFault = nullptr;
    QToolButton *m_btnStartRt = nullptr;
    QToolButton *m_btnStopRt = nullptr;
    QToolButton *m_btnHome = nullptr;
    QToolButton *m_btnEstop = nullptr;
    QToolButton *m_btnRun = nullptr;
    QToolButton *m_btnStopScript = nullptr;
    QToolButton *m_btnGo = nullptr;
    QToolButton *m_btnPause = nullptr;
    QToolButton *m_btnStep = nullptr;
};

#endif
