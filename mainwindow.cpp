#include "mainwindow.h"

#include "core/robot_session.h"
#include "core/script_bridge.h"
#include "core/script_runner.h"
#include "editor/scriptpage.h"
#include "widgets/connectdialog.h"
#include "widgets/icons.h"
#include "widgets/manualpage.h"
#include "widgets/outputpanel.h"
#include "widgets/projecttree.h"
#include "widgets/scopewidget.h"
#include "widgets/statuspanel.h"
#include "widgets/visualpage.h"

#include "editor/codeeditor.h"

#include <DockAreaWidget.h>
#include <DockManager.h>
#include <DockWidget.h>

#include <QAbstractItemView>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIODevice>
#include <QInputDialog>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSizePolicy>
#include <QStatusBar>
#include <QStackedWidget>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QThread>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QPushButton>
#include <QVBoxLayout>

#include <vector>

using etcapp::SessionPhase;

namespace {

QString phaseText(SessionPhase phase)
{
    switch (phase) {
    case SessionPhase::Disconnected:
        return QObject::tr("未连接");
    case SessionPhase::TcpConnected:
        return QObject::tr("已连网关");
    case SessionPhase::Opened:
        return QObject::tr("已打开机型");
    case SessionPhase::Running:
        return QObject::tr("RT 运行");
    }
    return QObject::tr("未知");
}

/** 状态栏右侧的简短状态：使能 / 运动。 */
QString summaryText(const etcapp::Snapshot &snap, const char **level)
{
    if (snap.fault() || snap.state == 5) {
        *level = "bad";
        return QObject::tr("故障 / 急停");
    }
    static const char *motion[] = {"空闲", "运动中", "点动中", "回零中", "停止中", "故障"};
    const QString m = QObject::tr(snap.state >= 0 && snap.state <= 5 ? motion[snap.state] : "未知");
    *level = snap.enabled() ? "ok" : "idle";
    return QObject::tr("%1 · %2").arg(snap.enabled() ? QObject::tr("已使能") : QObject::tr("未使能"), m);
}

void fillVarTable(QTableWidget *table, const QVariantMap &vars)
{
    if (!table)
        return;
    table->setRowCount(0);
    int row = 0;
    for (auto it = vars.cbegin(); it != vars.cend(); ++it, ++row) {
        table->insertRow(row);
        table->setItem(row, 0, new QTableWidgetItem(it.key()));
        table->setItem(row, 1, new QTableWidgetItem(it.value().toString()));
    }
}

} // namespace

ads::CDockWidget *MainWindow::createDock(const QString &title, QWidget *content)
{
    auto *dock = m_dockManager->createDockWidget(title);
    dock->setWidget(content);
    return dock;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_session(new etcapp::RobotSession(this))
    , m_runner(new etcapp::ScriptRunner(this))
    , m_bridge(new etcapp::ScriptBridge(this))
{
    setWindowTitle(tr("EtCATapp"));
    resize(1480, 900);

    ads::CDockManager::setConfigFlags(ads::CDockManager::DefaultOpaqueConfig);
    ads::CDockManager::setConfigFlag(ads::CDockManager::FocusHighlighting, true);
    ads::CDockManager::setConfigFlag(ads::CDockManager::MiddleMouseButtonClosesTab, false);
    m_dockManager = new ads::CDockManager(this);

    m_scriptPage = new ScriptPage;
    m_scriptPage->setSourceText(QStringLiteral(
        "# 全局已有 robot 对象 r。界面已连接时，脚本经本机转发，不另开网关。\n"
        "r.enable()\n"
        "r.home()\n"
        "r.wait_idle(8000)\n"
        "print(r.positions())\n"));
    m_visualPage = new VisualPage;
    m_visualPage->setSession(m_session);
    m_manualPage = new ManualPage(m_session);

    m_centerTabs = new QTabWidget;
    m_centerTabs->setObjectName(QStringLiteral("centerTabs"));
    m_centerTabs->setDocumentMode(true);
    m_centerTabs->setTabsClosable(false);
    m_centerTabs->setMovable(false);
    m_centerTabs->addTab(m_scriptPage, tr("程序"));
    m_centerTabs->addTab(m_visualPage, tr("可视化"));
    m_centerTabs->addTab(m_manualPage, tr("手动"));
    m_centerTabs->setTabIcon(0, icons::make(icons::Code));
    m_centerTabs->setTabIcon(1, icons::make(icons::Flow));
    m_centerTabs->setTabIcon(2, icons::make(icons::Move));
    m_centerTabs->setIconSize(QSize(16, 16));

    auto *centerDock = createDock(tr("工作区"), m_centerTabs);
    centerDock->setObjectName(QStringLiteral("centerDock"));
    m_dockManager->setCentralWidget(centerDock);

    auto *projectHost = new QWidget;
    projectHost->setObjectName(QStringLiteral("projectHost"));
    auto *projectLay = new QVBoxLayout(projectHost);
    projectLay->setContentsMargins(4, 4, 4, 4);
    projectLay->setSpacing(4);
    // 项目树工具栏：去掉按钮边框，改成 3 个扁平图标（悬停高亮 + tooltip）。
    // 「保存脚本」与「保存」重复（保存已包含脚本），只留在文件菜单里。
    auto *projectTools = new QWidget(projectHost);
    projectTools->setObjectName(QStringLiteral("projectTools"));
    auto *toolLay = new QHBoxLayout(projectTools);
    toolLay->setContentsMargins(2, 0, 2, 0);
    toolLay->setSpacing(2);
    auto addProjectBtn = [this, projectTools, toolLay](icons::Id icon, const QString &tip,
                                                        const QString &name, void (MainWindow::*slot)()) {
        auto *button = new QToolButton(projectTools);
        button->setObjectName(name);
        button->setIcon(icons::make(icon));
        button->setIconSize(QSize(18, 18));
        button->setToolTip(tip);
        button->setAutoRaise(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(28, 28);
        QObject::connect(button, &QToolButton::clicked, this, slot);
        toolLay->addWidget(button);
        return button;
    };
    addProjectBtn(icons::New, tr("新建工程 (Ctrl+N)"), QStringLiteral("projBtnNew"), &MainWindow::onNewProject);
    addProjectBtn(icons::Open, tr("打开工程 (Ctrl+O)"), QStringLiteral("projBtnOpen"), &MainWindow::onOpenProject);
    addProjectBtn(icons::Save, tr("保存工程、脚本和流程图 (Ctrl+S)"), QStringLiteral("projBtnSave"), &MainWindow::onSaveProject);
    toolLay->addStretch(1);
    m_projectTree = new ProjectTree(projectHost);
    projectLay->addWidget(projectTools);
    projectLay->addWidget(m_projectTree, 1);
    auto *projectDock = createDock(tr("工程"), projectHost);
    m_dockManager->addDockWidget(ads::LeftDockWidgetArea, projectDock);

    m_status = new StatusPanel;
    auto *statusDock = createDock(tr("状态"), m_status);
    m_dockManager->addDockWidget(ads::RightDockWidgetArea, statusDock);
    // 流程图的积木参数面板现在内嵌在「可视化」页右侧，不再占用停靠区。
    // （原来的「轴参数」面板是写死的 ZMotion 风格占位数据，与控制器无关，已移除；
    //   真实的轴限幅在手动页「运动参数」里读写。）
    QObject::connect(m_status, &StatusPanel::clearFaultRequested, this, &MainWindow::onClearFault);

    m_output = new OutputPanel;
    m_varTable = new QTableWidget(0, 2);
    m_varTable->setHorizontalHeaderLabels({tr("变量"), tr("值")});
    m_varTable->horizontalHeader()->setStretchLastSection(true);
    m_varTable->verticalHeader()->setVisible(false);
    m_varTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_varTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_scope = new ScopeWidget;
    m_bottomTabs = new QTabWidget;
    m_bottomTabs->setDocumentMode(true);
    m_bottomTabs->setTabsClosable(false);
    m_bottomTabs->addTab(m_output, tr("输出"));
    m_bottomTabs->addTab(m_varTable, tr("变量"));
    m_bottomTabs->addTab(m_scope, tr("示波"));
    m_bottomTabs->setMinimumHeight(160);
    m_bottomDock = createDock(tr("信息"), m_bottomTabs);
    m_bottomDock->setFeature(ads::CDockWidget::NoTab, true);
    m_dockManager->addDockWidget(ads::BottomDockWidgetArea, m_bottomDock);

    // 底部「信息」区默认压矮，把纵向空间留给工作区和右侧状态面板
    QTimer::singleShot(0, this, [this] {
        if (m_bottomDock && m_bottomDock->dockAreaWidget())
            m_dockManager->setSplitterSizes(m_bottomDock->dockAreaWidget(), {height() - 190, 170});
        // 分割条调整后视图常回到顶部，强制滚到最新输出
        if (m_output)
            m_output->scrollToLatest();
    });

    createRibbon();
    createMenus();
    wireSession();
    wireRunner();

    QObject::connect(m_scriptPage, &ScriptPage::breakpointsChanged, this,
                     &MainWindow::onBreakpointsChanged);
    QObject::connect(m_scriptPage, &ScriptPage::recordingChanged, m_manualPage,
                     &ManualPage::setRecordChecked);
    QObject::connect(m_manualPage, &ManualPage::recordToggled, m_scriptPage, &ScriptPage::setRecording);
    QObject::connect(m_manualPage, &ManualPage::motionRecorded, this, &MainWindow::onMotionRecorded);
    QObject::connect(m_visualPage, &VisualPage::pythonGenerated, this, &MainWindow::onPythonGenerated);
    // 流程图的运行 / 调试：复用脚本运行器
    QObject::connect(m_visualPage, &VisualPage::runRequested, this, &MainWindow::onFlowRunRequested);
    QObject::connect(m_visualPage, &VisualPage::stopRequested, this, &MainWindow::onStopScript);
    QObject::connect(m_visualPage, &VisualPage::pauseRequested, this, &MainWindow::onDbgPause);
    QObject::connect(m_visualPage, &VisualPage::resumeRequested, this, [this] {
        m_visualPage->setRunState(1);
        onDbgGo();
    });
    QObject::connect(m_visualPage, &VisualPage::stepRequested, this, [this] {
        m_visualPage->setRunState(1);
        onDbgStep();
    });
    QObject::connect(m_visualPage, &VisualPage::breakpointsChanged, this, [this](const QSet<int> &lines) {
        if (m_flowRun && m_runner->isRunning())
            m_runner->setBreakpoints(lines);
    });
    QObject::connect(m_visualPage, &VisualPage::logMessage, this, [this](const QString &s) { log(s); });
    QObject::connect(m_projectTree, &ProjectTree::scriptActivated, this, &MainWindow::onScriptActivated);

    m_sbConn = new QLabel(tr("未连接"), this);
    m_sbFlags = new QLabel(QString(), this);
    m_sbConn->setObjectName(QStringLiteral("statusConn"));
    m_sbFlags->setObjectName(QStringLiteral("statusFlags"));
    // 都放右侧永久区：左侧留给临时消息（showMessage 会盖住普通控件，导致文字重叠）
    statusBar()->addPermanentWidget(m_sbConn);
    statusBar()->addPermanentWidget(m_sbFlags);
    refreshStatusBar();
    updateActionEnable();

}

MainWindow::~MainWindow()
{
    if (m_session && m_session->ioBusy())
        m_session->abortIo();
    if (m_bridge && m_bridge->active())
        m_bridge->requestStop(true);
    if (m_runner && m_runner->isRunning())
        m_runner->stop();
    if (m_bridge)
        m_bridge->stop();
    if (m_session) {
        // 先断开信号再断网关：~RobotSession 还会再 disconnect 一次并发 logMessage，
        // 那时 MainWindow 已析构一半，log() 里的 statusBar() 会崩溃。
        QObject::disconnect(m_session, nullptr, this, nullptr);
        m_session->disconnectGateway();
    }
}

QString MainWindow::pythonLibDir() const
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir(appDir).filePath(QStringLiteral("python")),
        QDir(appDir).filePath(QStringLiteral("../python")),
        QDir::current().filePath(QStringLiteral("python")),
    };
    for (const QString &candidate : candidates) {
        if (QFileInfo::exists(candidate + QStringLiteral("/robot_gateway.py")))
            return QFileInfo(candidate).absoluteFilePath();
    }
    return candidates.front();
}

void MainWindow::log(const QString &line)
{
    if (m_output)
        m_output->appendLine(line);
    QString status = line;
    if (status.startsWith(QLatin1String("@@OUT:")))
        status = status.mid(6);
    statusBar()->showMessage(status, 4000);
}

void MainWindow::showCenter(QWidget *page)
{
    if (m_centerTabs && page)
        m_centerTabs->setCurrentWidget(page);
}

void MainWindow::showBottomTab(int index)
{
    if (m_bottomTabs)
        m_bottomTabs->setCurrentIndex(index);
    if (m_bottomDock)
        m_bottomDock->toggleView(true);
}

void MainWindow::refreshStatusBar()
{
    const SessionPhase phase = m_session->phase();
    const bool linked = phase != SessionPhase::Disconnected;
    const QString endpoint = linked ? tr("%1:%2").arg(m_session->host()).arg(m_session->port()) : QString();

    // 左：连接状态（一次只说一件事，不再把「未连接」拼两遍）
    QString connText;
    const char *connLevel = "idle";
    if (!linked) {
        connText = tr("● 未连接");
    } else {
        connText = tr("● %1 · %2").arg(endpoint, phaseText(phase));
        connLevel = phase == SessionPhase::Running ? "ok" : "warn";
    }
    m_sbConn->setText(connText);
    m_sbConn->setProperty("level", QLatin1String(connLevel));
    m_sbConn->style()->unpolish(m_sbConn);
    m_sbConn->style()->polish(m_sbConn);

    // 右：使能 / 运动（仅 RT 运行时有意义）
    const char *flagLevel = "idle";
    QString flagText;
    if (phase == SessionPhase::Running)
        flagText = summaryText(m_session->lastSnapshot(), &flagLevel);
    m_sbFlags->setText(flagText);
    m_sbFlags->setProperty("level", QLatin1String(flagLevel));
    m_sbFlags->style()->unpolish(m_sbFlags);
    m_sbFlags->style()->polish(m_sbFlags);

    if (m_status)
        m_status->setEndpoint(linked ? tr("%1 · %2").arg(endpoint, phaseText(phase)) : tr("未连接"));
    if (m_projectTree)
        m_projectTree->setConnectionText(linked ? tr("%1 · %2").arg(endpoint, phaseText(phase)) : tr("未连接"),
                                         connLevel);
}

void MainWindow::wireSession()
{
    QObject::connect(m_session, &etcapp::RobotSession::logMessage, this,
                     [this](const QString &line) { log(line); });
    QObject::connect(m_session, &etcapp::RobotSession::errorOccurred, this,
                     [this](const QString &msg) { log(tr("错误: %1").arg(msg)); });
    QObject::connect(m_session, &etcapp::RobotSession::phaseChanged, this, [this](SessionPhase phase) {
        m_status->setPhase(phase);
        if (phase == SessionPhase::Disconnected)
            m_status->clearSnapshot();
        refreshStatusBar();
        updateActionEnable();
    });
    QObject::connect(m_session, &etcapp::RobotSession::faultDetailReady, this,
                     [this](const QString &detail) { m_status->setFaultDetail(detail); });
    QObject::connect(m_session, &etcapp::RobotSession::snapshotUpdated, this,
                     [this](const etcapp::Snapshot &snap) {
                         m_status->updateSnapshot(snap);
                         if (m_scope) {
                             std::vector<double> values;
                             for (int i = 0; i < snap.joints.size() && i < 8; ++i)
                                 values.push_back(snap.joints[i]);
                             m_scope->setCount(snap.axes);
                             m_scope->push(values);
                         }
                         refreshStatusBar();
                         updateActionEnable();
                     });
}

void MainWindow::wireRunner()
{
    QObject::connect(m_runner, &etcapp::ScriptRunner::logMessage, this,
                     [this](const QString &line) { log(line); });
    QObject::connect(m_runner, &etcapp::ScriptRunner::stoppedAt, this, [this](int line) {
        if (m_flowRun) { // 流程图运行：在流程图上高亮，不跳到程序页
            m_visualPage->onStoppedAt(line);
            return;
        }
        if (m_scriptPage && m_scriptPage->editor())
            m_scriptPage->editor()->setCurrentLine(line);
        showCenter(m_scriptPage);
    });
    QObject::connect(m_runner, &etcapp::ScriptRunner::nodeEntered, this, [this](const QString &id) {
        if (m_flowRun)
            m_visualPage->onNodeEntered(id);
    });
    QObject::connect(m_runner, &etcapp::ScriptRunner::variables, this, [this](const QVariantMap &vars) {
        if (m_scriptPage)
            m_scriptPage->setVariables(vars);
        fillVarTable(m_varTable, vars);
    });
    QObject::connect(m_runner, &etcapp::ScriptRunner::finished, this, &MainWindow::onScriptFinished);
    QObject::connect(m_runner, &etcapp::ScriptRunner::runningChanged, this,
                     [this](bool) { updateActionEnable(); });
    QObject::connect(m_bridge, &etcapp::ScriptBridge::logMessage, this,
                     [this](const QString &line) { log(line); });
}

void MainWindow::updateActionEnable()
{
    const SessionPhase phase = m_session->phase();
    const bool tcp = phase != SessionPhase::Disconnected;
    const bool runningRt = phase == SessionPhase::Running;
    const bool fault = m_session->lastSnapshot().fault();
    const bool scriptOn = m_runner && m_runner->isRunning();

    if (m_btnConnect)
        m_btnConnect->setEnabled(!tcp && !scriptOn);
    if (m_btnDisconnect)
        m_btnDisconnect->setEnabled(tcp && !scriptOn);
    const bool servoOn = m_session->lastSnapshot().enabled();
    if (m_btnEnable) {
        m_btnEnable->setEnabled(runningRt && !fault && !scriptOn && !servoOn);
        polishButton(m_btnEnable, servoOn);
    }
    if (m_btnDisable)
        m_btnDisable->setEnabled(runningRt && !scriptOn);
    if (m_btnClearFault)
        m_btnClearFault->setEnabled(runningRt && !scriptOn);
    if (m_btnStartRt)
        m_btnStartRt->setEnabled(m_session->hasMachine() && !runningRt && !scriptOn);
    if (m_btnStopRt)
        m_btnStopRt->setEnabled(runningRt && !scriptOn);
    if (m_btnHome)
        m_btnHome->setEnabled(runningRt && !scriptOn);
    if (m_btnEstop)
        m_btnEstop->setEnabled(m_session->hasMachine() || scriptOn);
    if (m_btnRun)
        m_btnRun->setEnabled(!scriptOn);
    if (m_btnStopScript)
        m_btnStopScript->setEnabled(scriptOn);
    if (m_btnGo)
        m_btnGo->setEnabled(scriptOn);
    if (m_btnPause)
        m_btnPause->setEnabled(scriptOn);
    if (m_btnStep)
        m_btnStep->setEnabled(scriptOn);
}

QWidget *MainWindow::makeRibbonPage()
{
    auto *page = new QWidget(m_ribbonPages);
    auto *layout = new QHBoxLayout(page);
    layout->setContentsMargins(4, 2, 4, 2);
    layout->setSpacing(0);
    layout->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return page;
}

QHBoxLayout *MainWindow::beginRibbonGroup(QWidget *page, const QString &title)
{
    auto *box = new QWidget(page);
    box->setObjectName(QStringLiteral("ribbonGroup"));
    auto *column = new QVBoxLayout(box);
    column->setContentsMargins(8, 1, 10, 0);
    column->setSpacing(0);
    auto *row = new QHBoxLayout;
    row->setSpacing(2);
    auto *caption = new QLabel(title, box);
    caption->setObjectName(QStringLiteral("ribbonGroupTitle"));
    caption->setAlignment(Qt::AlignHCenter);
    column->addLayout(row, 1);
    column->addWidget(caption);
    if (auto *layout = qobject_cast<QHBoxLayout *>(page->layout()))
        layout->addWidget(box);
    return row;
}

void MainWindow::polishButton(QToolButton *button, bool active)
{
    if (!button)
        return;
    button->setProperty("active", active);
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->update();
}

QToolButton *MainWindow::addRibbonButton(QHBoxLayout *row, const QString &text, const QString &tip,
                                         const std::function<void()> &handler,
                                         const QString &objectName)
{
    // 按钮 → (图标, 常态颜色)。颜色表达语义：使能绿、清故障琥珀、停止红，其余中性。
    struct Spec { icons::Id icon; const char *color; };
    static const QHash<QString, Spec> specs = {
        {"ribbonNew", {icons::New, nullptr}},          {"ribbonOpen", {icons::Open, nullptr}},
        {"ribbonSave", {icons::Save, nullptr}},        {"ribbonSaveScript", {icons::Code, nullptr}},
        {"ribbonConnect", {icons::Plug, "#1F5FA8"}},   {"ribbonDisconnect", {icons::Unplug, nullptr}},
        {"ribbonEnable", {icons::Power, "#2E9E6B"}},   {"ribbonDisable", {icons::PowerOff, nullptr}},
        {"ribbonClearFault", {icons::Reset, "#D98E04"}},
        {"ribbonStartRt", {icons::Bolt, "#2E9E6B"}},   {"ribbonStopRt", {icons::Stop, "#C0504D"}},
        {"ribbonManual", {icons::Move, "#1F5FA8"}},    {"ribbonHome", {icons::Home, nullptr}},
        {"ribbonFlow", {icons::Flow, "#1F5FA8"}},      {"ribbonGenPy", {icons::Code, nullptr}},
        {"ribbonRun", {icons::Play, "#2E9E6B"}},       {"ribbonStopScript", {icons::Stop, "#C0504D"}},
        {"ribbonGo", {icons::Play, nullptr}},          {"ribbonPause", {icons::Pause, nullptr}},
        {"ribbonStep", {icons::Step, nullptr}},        {"ribbonProgram", {icons::Code, nullptr}},
        {"ribbonOutput", {icons::Terminal, nullptr}},  {"ribbonScope", {icons::Wave, nullptr}},
    };
    auto *button = new QToolButton(row->parentWidget());
    if (!objectName.isEmpty())
        button->setObjectName(objectName);
    button->setText(text);
    button->setToolTip(tip);
    button->setStatusTip(tip);
    button->setAutoRaise(false);
    button->setCursor(Qt::PointingHandCursor);
    button->setAttribute(Qt::WA_StyledBackground, true);
    const auto it = specs.constFind(objectName);
    if (it != specs.constEnd()) {
        const QColor normal = it->color ? QColor(QLatin1String(it->color)) : QColor(0x4B, 0x5B, 0x6E);
        button->setIcon(icons::make(it->icon, normal, normal.lighter(115)));
        button->setIconSize(QSize(24, 24));
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon); // 图标在上、文字在下，无边框
        button->setMinimumSize(58, 54);
    } else {
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setMinimumSize(72, 28);
    }
    button->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    row->addWidget(button);
    QObject::connect(button, &QToolButton::clicked, this, [handler] { handler(); });
    return button;
}

void MainWindow::createRibbon()
{
    auto *topBar = new QWidget(this);
    topBar->setObjectName(QStringLiteral("topMenuBar"));
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(0);
    m_fileMenuBar = new QMenuBar(topBar);
    m_fileMenuBar->setObjectName(QStringLiteral("fileMenuBar"));
    m_categoryTabs = new QTabBar(topBar);
    m_categoryTabs->setObjectName(QStringLiteral("ribbonTabs"));
    m_categoryTabs->setExpanding(false);
    m_categoryTabs->setDrawBase(false);
    m_categoryTabs->setDocumentMode(true);
    m_categoryTabs->addTab(tr("工程"));
    m_categoryTabs->addTab(tr("控制器"));
    m_categoryTabs->addTab(tr("运动"));
    m_categoryTabs->addTab(tr("调试"));
    m_windowMenuBar = new QMenuBar(topBar);
    m_windowMenuBar->setObjectName(QStringLiteral("windowMenuBar"));
    // 顺序：文件 | 工程/控制器/运动/调试 | 窗口 | 弹性空白（窗口紧跟调试，不靠最右）
    topLayout->addWidget(m_fileMenuBar, 0);
    topLayout->addWidget(m_categoryTabs, 0);
    topLayout->addWidget(m_windowMenuBar, 0);
    topLayout->addStretch(1);
    setMenuWidget(topBar);

    m_ribbon = addToolBar(tr("功能区"));
    m_ribbon->setObjectName(QStringLiteral("rtsysRibbon"));
    m_ribbon->setMovable(false);
    m_ribbon->setFloatable(false);

    auto *ribbon = new QWidget(m_ribbon);
    ribbon->setObjectName(QStringLiteral("ribbonContent"));
    auto *ribbonLayout = new QVBoxLayout(ribbon);
    ribbonLayout->setContentsMargins(2, 0, 2, 0);
    ribbonLayout->setSpacing(0);
    m_ribbonPages = new QStackedWidget(ribbon);
    m_ribbonPages->setObjectName(QStringLiteral("ribbonPages"));

    QWidget *pageProject = makeRibbonPage();
    QWidget *pageController = makeRibbonPage();
    QWidget *pageMotion = makeRibbonPage();
    QWidget *pageDebug = makeRibbonPage();
    m_ribbonPages->addWidget(pageProject);
    m_ribbonPages->addWidget(pageController);
    m_ribbonPages->addWidget(pageMotion);
    m_ribbonPages->addWidget(pageDebug);

    auto *projectGroup = beginRibbonGroup(pageProject, tr("工程"));
    addRibbonButton(projectGroup, tr("新建"), tr("新建工程目录和 .etcproj"),
                    [this] { onNewProject(); }, QStringLiteral("ribbonNew"));
    addRibbonButton(projectGroup, tr("打开"), tr("打开 .etcproj"),
                    [this] { onOpenProject(); }, QStringLiteral("ribbonOpen"));
    addRibbonButton(projectGroup, tr("保存"), tr("保存工程、脚本和流程图"),
                    [this] { onSaveProject(); }, QStringLiteral("ribbonSave"));
    addRibbonButton(projectGroup, tr("保存脚本"), tr("把程序页写入文件"),
                    [this] { onSaveScript(); }, QStringLiteral("ribbonSaveScript"));
    if (auto *layout = qobject_cast<QHBoxLayout *>(pageProject->layout()))
        layout->addStretch(1);

    auto *linkGroup = beginRibbonGroup(pageController, tr("连接"));
    m_btnConnect = addRibbonButton(linkGroup, tr("连接"), tr("连接 ecs_gateway 并 OPEN（真机不自动 START）"),
                                   [this] { onConnect(); }, QStringLiteral("ribbonConnect"));
    m_btnDisconnect = addRibbonButton(linkGroup, tr("断开"), tr("CLOSE 并断开 TCP"),
                                      [this] { onDisconnect(); }, QStringLiteral("ribbonDisconnect"));
    auto *powerGroup = beginRibbonGroup(pageController, tr("电源"));
    m_btnEnable = addRibbonButton(powerGroup, tr("使能"), tr("ENABLE"),
                                  [this] { onEnable(); }, QStringLiteral("ribbonEnable"));
    m_btnDisable = addRibbonButton(powerGroup, tr("禁能"), tr("DISABLE"),
                                   [this] { onDisable(); }, QStringLiteral("ribbonDisable"));
    m_btnClearFault = addRibbonButton(powerGroup, tr("清故障"), tr("CLEAR_FAULT"),
                                      [this] { onClearFault(); }, QStringLiteral("ribbonClearFault"));
    m_btnStartRt = addRibbonButton(powerGroup, tr("启动RT"), tr("START 实时任务"),
                                   [this] { onStartRt(); }, QStringLiteral("ribbonStartRt"));
    m_btnStopRt = addRibbonButton(powerGroup, tr("停止RT"), tr("STOP 实时任务"),
                                  [this] { onStopRt(); }, QStringLiteral("ribbonStopRt"));
    if (auto *layout = qobject_cast<QHBoxLayout *>(pageController->layout()))
        layout->addStretch(1);

    auto *manualGroup = beginRibbonGroup(pageMotion, tr("手动"));
    addRibbonButton(manualGroup, tr("手动"), tr("切到手动页"),
                    [this] { showCenter(m_manualPage); }, QStringLiteral("ribbonManual"));
    m_btnHome = addRibbonButton(manualGroup, tr("回零"), tr("HOME"),
                                [this] { onHome(); }, QStringLiteral("ribbonHome"));
    auto *visualGroup = beginRibbonGroup(pageMotion, tr("可视化"));
    addRibbonButton(visualGroup, tr("流程图"), tr("切到可视化页"),
                    [this] { showCenter(m_visualPage); }, QStringLiteral("ribbonFlow"));
    addRibbonButton(visualGroup, tr("生成Python"), tr("沿连线生成脚本"),
                    [this] { m_visualPage->generatePython(); }, QStringLiteral("ribbonGenPy"));
    if (auto *layout = qobject_cast<QHBoxLayout *>(pageMotion->layout()))
        layout->addStretch(1);

    auto *runGroup = beginRibbonGroup(pageDebug, tr("运行"));
    m_btnRun = addRibbonButton(runGroup, tr("运行"), tr("运行当前 Python 脚本 (F5)"),
                               [this] { onRunScript(); }, QStringLiteral("ribbonRun"));
    m_btnStopScript = addRibbonButton(runGroup, tr("停止"), tr("停止脚本"),
                                      [this] { onStopScript(); }, QStringLiteral("ribbonStopScript"));
    m_btnGo = addRibbonButton(runGroup, tr("继续"), tr("调试继续"),
                              [this] { onDbgGo(); }, QStringLiteral("ribbonGo"));
    m_btnPause = addRibbonButton(runGroup, tr("暂停"), tr("调试暂停"),
                                 [this] { onDbgPause(); }, QStringLiteral("ribbonPause"));
    m_btnStep = addRibbonButton(runGroup, tr("单步"), tr("调试单步"),
                                [this] { onDbgStep(); }, QStringLiteral("ribbonStep"));
    auto *viewGroup = beginRibbonGroup(pageDebug, tr("查看"));
    addRibbonButton(viewGroup, tr("程序"), tr("切到程序页"),
                    [this] { showCenter(m_scriptPage); }, QStringLiteral("ribbonProgram"));
    addRibbonButton(viewGroup, tr("输出"), tr("显示输出"),
                    [this] { showBottomTab(0); }, QStringLiteral("ribbonOutput"));
    addRibbonButton(viewGroup, tr("示波"), tr("显示示波"),
                    [this] { showBottomTab(2); }, QStringLiteral("ribbonScope"));
    if (auto *layout = qobject_cast<QHBoxLayout *>(pageDebug->layout()))
        layout->addStretch(1);

    ribbonLayout->addWidget(m_ribbonPages);
    m_ribbon->addWidget(ribbon);

    auto *spacer = new QWidget(m_ribbon);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_ribbon->addWidget(spacer);

    m_btnEstop = new QToolButton(m_ribbon);
    m_btnEstop->setObjectName(QStringLiteral("estopButton"));
    m_btnEstop->setText(tr(" 急停"));
    m_btnEstop->setIcon(icons::make(icons::Estop, Qt::white, Qt::white));
    m_btnEstop->setIconSize(QSize(20, 20));
    m_btnEstop->setToolTip(tr("急停：立即停止所有运动（含插补），驱动器禁能。\n恢复：先「清故障」，再「使能」。"));
    m_btnEstop->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_btnEstop->setAutoRaise(false);
    m_btnEstop->setAttribute(Qt::WA_StyledBackground, true);
    m_btnEstop->setMinimumSize(104, 40);
    m_btnEstop->setCursor(Qt::PointingHandCursor);
    // 样式写在 app.qss（#estopButton）：红色实心，禁用时仍保持红色可辨认
    QObject::connect(m_btnEstop, &QToolButton::clicked, this, &MainWindow::onEstop);
    m_ribbon->addWidget(m_btnEstop);

    QObject::connect(m_categoryTabs, &QTabBar::currentChanged, m_ribbonPages,
                     &QStackedWidget::setCurrentIndex);
    // 启动默认打开「控制器」页（连接 / 使能等）
    m_categoryTabs->setCurrentIndex(1);
}

void MainWindow::createMenus()
{
    auto *fileMenu = m_fileMenuBar->addMenu(tr("文件(&F)"));
    fileMenu->addAction(tr("新建工程"), this, &MainWindow::onNewProject, QKeySequence::New);
    fileMenu->addAction(tr("打开工程"), this, &MainWindow::onOpenProject, QKeySequence::Open);
    fileMenu->addAction(tr("保存工程"), this, &MainWindow::onSaveProject, QKeySequence::Save);
    fileMenu->addAction(tr("保存脚本"), this, &MainWindow::onSaveScript);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("退出"), qApp, &QApplication::quit);

    auto *runMenu = m_fileMenuBar->addMenu(tr("运行(&R)"));
    runMenu->addAction(tr("运行脚本"), this, &MainWindow::onRunScript, QKeySequence(Qt::Key_F5));
    runMenu->addAction(tr("停止脚本"), this, &MainWindow::onStopScript);
    runMenu->addAction(tr("继续"), this, &MainWindow::onDbgGo);
    runMenu->addAction(tr("暂停"), this, &MainWindow::onDbgPause);
    runMenu->addAction(tr("单步"), this, &MainWindow::onDbgStep);
    runMenu->addSeparator();
    runMenu->addAction(tr("回零"), this, &MainWindow::onHome);
    runMenu->addAction(tr("生成 Python"), this, [this] { m_visualPage->generatePython(); });

    auto *viewMenu = m_windowMenuBar->addMenu(tr("窗口(&W)"));
    viewMenu->addAction(tr("程序"), this, [this] { showCenter(m_scriptPage); });
    viewMenu->addAction(tr("可视化"), this, [this] { showCenter(m_visualPage); });
    viewMenu->addAction(tr("手动"), this, [this] { showCenter(m_manualPage); });
    viewMenu->addSeparator();
    for (auto *dock : findChildren<ads::CDockWidget *>()) {
        if (dock->objectName() == QLatin1String("centerDock"))
            continue;
        viewMenu->addAction(dock->toggleViewAction());
    }
}

void MainWindow::onConnect()
{
    ConnectDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted)
        return;
    if (dlg.openMode() == etcapp::RobotSession::OpenMode::Default &&
        !dlg.machinePath().isEmpty()) {
        QMessageBox::information(
            this, tr("连接"),
            tr("已选「网关默认机型 DEFAULT」，下方机型路径不会发送。\n"
               "网关须带 --machine 启动。若要用所选 JSON，请改选「本机机型文件」。"));
    }
    if (dlg.openMode() == etcapp::RobotSession::OpenMode::MachineFile && dlg.machinePath().isEmpty()) {
        QMessageBox::warning(this, tr("连接"), tr("请选择机型 JSON 文件"));
        return;
    }
    const auto mode = dlg.openMode();
    const QString path = dlg.machinePath();
    const QString host = dlg.host();
    const quint16 port = dlg.port();
    const bool autoStart = mode == etcapp::RobotSession::OpenMode::Mock;
    log(tr("正在连接 %1:%2 …").arg(host).arg(port));
    m_session->post([this, host, port, mode, path, autoStart] {
        if (!m_session->connectGateway(host, port))
            return;
        if (!m_session->openMachine(mode, path, autoStart)) {
            m_session->disconnectGateway();
            return;
        }
        const QString done = autoStart
            ? tr("已连接（MOCK）并启动 RT")
            : tr("机型已 OPEN。请确认 ethercat slaves 后再点「启动RT」。不要在从站未齐时 START。");
        QMetaObject::invokeMethod(this, [this, done, mode, path] {
            if (m_project.isOpen() && mode == etcapp::RobotSession::OpenMode::MachineFile)
                m_project.machine = path;
            if (m_projectTree)
                m_projectTree->setProject(m_project);
            log(done);
        }, Qt::QueuedConnection);
    });
}

void MainWindow::onDisconnect()
{
    m_session->disconnectGateway();
}

void MainWindow::onEnable()
{
    if (m_session->enable()) {
        onMotionRecorded(QStringLiteral("r.enable()"));
        polishButton(m_btnEnable, true);
        if (m_btnEnable)
            m_btnEnable->setEnabled(false);
        log(tr("已下发使能"));
    }
}

void MainWindow::onDisable()
{
    if (m_session->disable())
        onMotionRecorded(QStringLiteral("r.disable()"));
}

void MainWindow::onEstop()
{
    if (m_runner && m_runner->isRunning()) {
        if (m_bridge && m_bridge->active()) {
            m_bridge->requestStop(true);
            m_runner->stop();
            log(tr("急停：已终止脚本，并在当前连接上急停。实时任务保持。"));
        } else {
            m_runner->stop();
            log(tr("急停：已终止脚本。网关接回后如驱动器仍使能，请再按一次急停。"));
        }
        return;
    }
    if (m_session->hasMachine()) {
        m_session->estop();
        log(tr("已下发急停"));
    } else {
        log(tr("当前无会话句柄，无法急停。"));
    }
}

void MainWindow::onClearFault()
{
    if (m_session->clearFault())
        onMotionRecorded(QStringLiteral("r.clear_fault()"));
}

void MainWindow::onStartRt()
{
    log(tr("正在启动 RT…"));
    m_session->startRt();
}

void MainWindow::onStopRt()
{
    m_session->stopRt();
}

void MainWindow::onHome()
{
    if (m_session->home())
        onMotionRecorded(QStringLiteral("r.home()"));
}

void MainWindow::loadScriptFile(const QString &path, bool confirm)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        log(tr("无法读取脚本：%1").arg(path));
        return;
    }
    const QString text = QString::fromUtf8(file.readAll());
    if (confirm && m_scriptPage && !m_scriptPage->sourceText().trimmed().isEmpty() &&
        m_scriptPage->sourceText() != text) {
        if (QMessageBox::question(this, tr("打开脚本"),
                                  tr("用 %1 替换当前程序？").arg(QFileInfo(path).fileName())) !=
            QMessageBox::Yes)
            return;
    }
    m_scriptPage->setSourceText(text);
    showCenter(m_scriptPage);
}

void MainWindow::onScriptActivated(const QString &path)
{
    loadScriptFile(path, true);
}

void MainWindow::saveVisualBesideProject()
{
    if (!m_project.isOpen() || !m_visualPage)
        return;
    const QString path = QDir(m_project.dir).filePath(QStringLiteral("visual.json"));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        log(tr("无法保存流程图：%1").arg(path));
        return;
    }
    file.write(m_visualPage->graphJson());
}

void MainWindow::loadVisualBesideProject()
{
    if (!m_visualPage)
        return;
    if (!m_project.isOpen()) {
        m_visualPage->resetGraph();
        return;
    }
    const QString path = QDir(m_project.dir).filePath(QStringLiteral("visual.json"));
    if (!QFileInfo::exists(path)) {
        m_visualPage->resetGraph();
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        log(tr("无法读取流程图：%1").arg(path));
        return;
    }
    QString error;
    if (!m_visualPage->setGraphJson(file.readAll(), &error))
        log(tr("流程图无效：%1").arg(error));
}

void MainWindow::onNewProject()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("选择工程目录"));
    if (dir.isEmpty())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("工程名"), tr("名称："), QLineEdit::Normal,
                                               QFileInfo(dir).fileName(), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    m_project = {};
    m_project.dir = dir;
    m_project.name = name.trimmed();
    m_project.mainScript = QStringLiteral("main.py");
    m_project.scripts = QStringList() << m_project.mainScript;

    const QString mainPath = m_project.absPath(m_project.mainScript);
    if (!QFileInfo::exists(mainPath)) {
        QFile file(mainPath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text))
            file.write(m_scriptPage->sourceText().toUtf8());
    } else {
        loadScriptFile(mainPath, false);
    }

    QString error;
    if (!m_project.save(error)) {
        QMessageBox::warning(this, tr("新建工程"), error);
        return;
    }
    saveVisualBesideProject();
    if (m_projectTree)
        m_projectTree->setProject(m_project);
    setWindowTitle(tr("RTSys — %1").arg(m_project.name));
    log(tr("已新建工程：%1").arg(m_project.projFile()));
}

void MainWindow::onOpenProject()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("打开工程"), QString(),
                                                      tr("EtCapp 工程 (*.etcproj)"));
    if (file.isEmpty())
        return;
    etcapp::EtcProject project;
    QString error;
    if (!etcapp::EtcProject::load(file, project, error)) {
        QMessageBox::warning(this, tr("打开工程"), error);
        return;
    }
    m_project = project;
    const QString mainPath = m_project.absPath(
        m_project.mainScript.isEmpty() ? QStringLiteral("main.py") : m_project.mainScript);
    if (QFileInfo::exists(mainPath))
        loadScriptFile(mainPath, false);
    loadVisualBesideProject();
    if (m_projectTree)
        m_projectTree->setProject(m_project);
    setWindowTitle(tr("RTSys — %1").arg(m_project.name));
    log(tr("已打开工程：%1").arg(file));
}

void MainWindow::onSaveProject()
{
    if (!m_project.isOpen()) {
        onNewProject();
        return;
    }
    onSaveScript();
    saveVisualBesideProject();
    QString error;
    if (!m_project.save(error)) {
        QMessageBox::warning(this, tr("保存工程"), error);
        return;
    }
    log(tr("工程已保存：%1").arg(m_project.projFile()));
}

void MainWindow::onSaveScript()
{
    QString path;
    if (m_project.isOpen()) {
        path = m_project.absPath(m_project.mainScript.isEmpty() ? QStringLiteral("main.py")
                                                                : m_project.mainScript);
    } else {
        path = QFileDialog::getSaveFileName(this, tr("保存脚本"), QStringLiteral("main.py"),
                                            tr("Python (*.py)"));
        if (path.isEmpty())
            return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("保存脚本"), tr("无法写入 %1").arg(path));
        return;
    }
    file.write(m_scriptPage->sourceText().toUtf8());
    log(tr("脚本已保存：%1").arg(path));
}

void MainWindow::onRunScript()
{
    // 在「可视化」页按运行（F5 / 功能区「运行」）= 运行流程图；其它页 = 运行程序页的脚本
    if (m_centerTabs && m_centerTabs->currentWidget() == m_visualPage && !m_runner->isRunning()) {
        m_visualPage->runFlow();
        return;
    }
    startRun(m_scriptPage->sourceText(), m_scriptPage->breakpoints(), false);
}

void MainWindow::onFlowRunRequested(const QString &code, const QSet<int> &breakpoints)
{
    startRun(code, breakpoints, true);
}

bool MainWindow::startRun(const QString &source, const QSet<int> &breakpoints, bool isFlow)
{
    if (m_runner->isRunning()) {
        QMessageBox::warning(this, tr("运行中"), tr("已有脚本在跑"));
        return false;
    }
    const QString pyLib = pythonLibDir();
    if (!QFileInfo::exists(pyLib + QStringLiteral("/robot_gateway.py")) ||
        !QFileInfo::exists(pyLib + QStringLiteral("/rtsys_dbg.py"))) {
        QMessageBox::critical(this, tr("缺 Python 库"),
                              tr("找不到 python/robot_gateway.py 或 rtsys_dbg.py\n路径：%1").arg(pyLib));
        return false;
    }

    const bool had = m_session->hasMachine() || m_session->phase() != SessionPhase::Disconnected;
    QString host = m_session->host().isEmpty() ? QStringLiteral("127.0.0.1") : m_session->host();
    quint16 port = m_session->port() ? m_session->port() : 5555;
    const QString machineEnv = m_session->machineEnvValue();
    // 脚本进程里重新 open 的机型默认没有 RT：界面此刻 RT 在跑，就让脚本自动接着启动
    m_runner->setAutoStart(m_session->phase() == SessionPhase::Running);
    bool proxied = false;
    if (m_session->hasMachine()) {
        if (!m_bridge->start(m_session)) {
            log(tr("无法建立脚本转发，已保持网关连接"));
            return false;
        }
        host = QStringLiteral("127.0.0.1");
        port = m_bridge->port();
        proxied = true;
        log(tr("脚本经本机转发，网关连接保持，实时任务不停止"));
    } else if (had) {
        log(tr("临时释放网关连接，交由脚本独占…"));
        const bool block = m_session->callsBlocking();
        m_session->setCallsBlocking(true);
        m_session->disconnectGateway();
        m_session->setCallsBlocking(block);
    }
    m_flowRun = isFlow;
    if (!m_runner->startWithSource(source, pyLib, host, port, machineEnv, breakpoints, m_runner->bootstrapLineCount())) {
        log(tr("启动脚本失败"));
        m_flowRun = false;
        if (proxied)
            m_bridge->stop();
        else if (had) {
            const bool block = m_session->callsBlocking();
            m_session->setCallsBlocking(true);
            m_session->reconnectLast();
            m_session->setCallsBlocking(block);
        }
        return false;
    }
    m_runner->setProperty("hadSession", had && !proxied);
    m_runner->setProperty("proxied", proxied);
    if (isFlow) {
        log(tr("运行流程图…"));
        m_visualPage->setRunState(1);
    } else {
        if (m_scriptPage->editor())
            m_scriptPage->editor()->setCurrentLine(-1);
        showCenter(m_scriptPage);
    }
    updateActionEnable();
    return true;
}

void MainWindow::onStopScript()
{
    if (m_bridge && m_bridge->active())
        m_bridge->requestStop(false);
    m_runner->stop();
}

void MainWindow::onDbgGo()
{
    m_runner->go();
}

void MainWindow::onDbgPause()
{
    m_runner->pause();
}

void MainWindow::onDbgStep()
{
    m_runner->step();
}

void MainWindow::onBreakpointsChanged()
{
    if (!m_runner->isRunning() || !m_scriptPage || m_flowRun)
        return;
    m_runner->setBreakpoints(m_scriptPage->breakpoints());
}

void MainWindow::onScriptFinished(int code)
{
    if (m_scriptPage && m_scriptPage->editor())
        m_scriptPage->editor()->setCurrentLine(-1);
    log(tr("脚本结束，code=%1").arg(code));
    if (m_flowRun) {
        m_flowRun = false;
        m_visualPage->onRunFinished(code);
    }
    if (m_runner->property("proxied").toBool()) {
        m_runner->setProperty("proxied", false);
        if (m_bridge)
            m_bridge->stop();
        log(tr("脚本结束，网关连接仍由界面保持"));
    } else if (m_runner->property("hadSession").toBool()) {
        tryReconnect(8);
    }
    updateActionEnable();
}

void MainWindow::tryReconnect(int attemptsLeft)
{
    // 脚本刚退出时，网关可能还没释放它的连接。重试放在通讯线程，界面保持可点。
    if (m_session->phase() != SessionPhase::Disconnected || m_runner->isRunning())
        return;
    m_session->post([this, attemptsLeft] {
        for (int left = attemptsLeft; left > 0; --left) {
            if (m_session->phase() != SessionPhase::Disconnected)
                return;
            if (m_session->reconnectLast()) {
                QMetaObject::invokeMethod(this, [this] {
                    log(tr("网关连接已交还"));
                    updateActionEnable();
                }, Qt::QueuedConnection);
                return;
            }
            if (left > 1)
                QThread::msleep(400);
        }
        const QString err = m_session->lastError();
        QMetaObject::invokeMethod(this, [this, err] {
            log(tr("脚本结束，但重新连接网关失败：%1（可手动点「连接」）").arg(err));
        }, Qt::QueuedConnection);
    });
}

void MainWindow::onMotionRecorded(const QString &line)
{
    if (!m_scriptPage || !m_scriptPage->isRecording())
        return;
    m_scriptPage->appendRecordLine(line);
    log(tr("[录制] %1").arg(line));
}

void MainWindow::onPythonGenerated(const QString &code)
{
    if (!m_scriptPage)
        return;
    const QString current = m_scriptPage->sourceText();
    if (!current.trimmed().isEmpty()) {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Question);
        box.setWindowTitle(tr("生成 Python"));
        box.setText(tr("把流程图写入程序页。"));
        auto *replaceBtn = box.addButton(tr("替换"), QMessageBox::AcceptRole);
        auto *appendBtn = box.addButton(tr("追加"), QMessageBox::YesRole);
        box.addButton(QMessageBox::Cancel);
        box.exec();
        if (box.clickedButton() == appendBtn) {
            m_scriptPage->setSourceText(current + QStringLiteral("\n\n") + code);
            showCenter(m_scriptPage);
            log(tr("可视化已追加到程序"));
            return;
        }
        if (box.clickedButton() != replaceBtn)
            return;
    }
    m_scriptPage->setSourceText(code);
    showCenter(m_scriptPage);
    log(tr("可视化已写入程序"));
}
