#include "DockWorkspace.h"

#include <QDir>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSettings>
#include <QTableWidget>
#include <QTreeView>
#include <QVBoxLayout>

using namespace ads;

namespace
{
QWidget* placeholderPage(const QString& title, const QString& hint)
{
	auto* w = new QWidget;
	auto* layout = new QVBoxLayout(w);
	auto* heading = new QLabel(QStringLiteral("<h2>%1</h2>").arg(title.toHtmlEscaped()));
	heading->setTextFormat(Qt::RichText);
	auto* body = new QLabel(hint);
	body->setWordWrap(true);
	layout->addWidget(heading);
	layout->addWidget(body);
	layout->addStretch();
	return w;
}
} // namespace

DockWorkspace::DockWorkspace(QWidget* dockManagerParent, QObject* parent)
	: QObject(parent)
{
	configureAds();
	m_dockManager = new CDockManager(dockManagerParent);
	registerPanels();
}

void DockWorkspace::configureAds()
{
	CDockManager::setConfigFlags(CDockManager::DefaultOpaqueConfig);
	CDockManager::setConfigFlag(CDockManager::FocusHighlighting, true);
	CDockManager::setConfigFlag(CDockManager::XmlCompressionEnabled, false);
	CDockManager::setAutoHideConfigFlags({CDockManager::DefaultAutoHideConfig});
}

void DockWorkspace::registerPanels()
{
	// --- Central documents (tabbed, VS-style) ---
	addCentralDocument(
	    QStringLiteral("main_view"),
	    tr("主画面"),
	    placeholderPage(tr("主画面"),
	                    tr("中央工作区：可在此放置组态画面、流程图或 3D 视图。\n"
	                       "后期在 DockWorkspace::addCentralDocument() 中注册更多文档页。")));

	addCentralDocument(
	    QStringLiteral("program_editor"),
	    tr("程序"),
	    [] {
		    auto* edit = new QPlainTextEdit;
		    edit->setPlaceholderText(tr("ST / 结构化文本编辑区（示例）"));
		    return static_cast<QWidget*>(edit);
	    }());

	addCentralDocument(
	    QStringLiteral("oscilloscope"),
	    tr("示波器"),
	    placeholderPage(tr("示波器"), tr("工具栏「示波器」可切换到此页。")));

	// --- Side / bottom panels ---
	auto* projectTree = new QTreeView;
	auto* fsModel = new QFileSystemModel(projectTree);
	fsModel->setRootPath(QDir::currentPath());
	projectTree->setModel(fsModel);
	projectTree->setRootIndex(fsModel->index(QDir::currentPath()));
	projectTree->header()->hide();
	createPanel(QStringLiteral("project"), tr("工程"), projectTree);

	auto* tags = new QTableWidget(8, 2);
	tags->setHorizontalHeaderLabels({tr("标签"), tr("值")});
	createPanel(QStringLiteral("tags"), tr("标签"), tags);

	createPanel(QStringLiteral("properties"),
	            tr("属性"),
	            placeholderPage(tr("属性"), tr("选中设备或变量后在此显示属性。")));

	auto* commandOutput = new QPlainTextEdit;
	commandOutput->setReadOnly(true);
	commandOutput->setPlaceholderText(tr("命令与输出…"));
	createPanel(QStringLiteral("command_output"), tr("命令与输出"), commandOutput);

	auto* findResults = new QTableWidget(0, 3);
	findResults->setHorizontalHeaderLabels({tr("文件"), tr("行"), tr("内容")});
	createPanel(QStringLiteral("find_results"), tr("查找结果"), findResults);

	auto* watch = new QTableWidget(0, 3);
	watch->setHorizontalHeaderLabels({tr("名称"), tr("值"), tr("类型")});
	createPanel(QStringLiteral("watch"), tr("监视"), watch);

	// Default layout topology
	auto* project = panel(QStringLiteral("project"));
	auto* properties = panel(QStringLiteral("properties"));
	auto* command = panel(QStringLiteral("command_output"));
	auto* find = panel(QStringLiteral("find_results"));

	m_dockManager->addDockWidget(LeftDockWidgetArea, project);
	m_dockManager->addDockWidget(RightDockWidgetArea, properties);

	auto* bottomArea = m_dockManager->addDockWidget(BottomDockWidgetArea, command);
	m_dockManager->addDockWidgetTabToArea(find, bottomArea);

	showCentralDocument(QStringLiteral("main_view"));

	m_dockManager->addPerspective(QStringLiteral("Default"));
}

ads::CDockWidget* DockWorkspace::createPanel(const QString& id, const QString& title, QWidget* content)
{
	auto* dock = m_dockManager->createDockWidget(title);
	dock->setObjectName(id);
	dock->setWidget(content);
	m_panels.insert(id, dock);
	return dock;
}

void DockWorkspace::addCentralDocument(const QString& id, const QString& title, QWidget* content)
{
	auto* dock = m_dockManager->createDockWidget(title);
	dock->setObjectName(id);
	dock->setWidget(content);
	m_centralDocuments.insert(id, dock);

	if (!m_centerArea)
	{
		m_centerArea = m_dockManager->addDockWidget(CenterDockWidgetArea, dock);
	}
	else
	{
		m_dockManager->addDockWidgetTabToArea(dock, m_centerArea);
	}
}

ads::CDockWidget* DockWorkspace::panel(const QString& id) const
{
	return m_panels.value(id, nullptr);
}

QAction* DockWorkspace::panelToggleAction(const QString& id) const
{
	auto* dock = panel(id);
	return dock ? dock->toggleViewAction() : nullptr;
}

void DockWorkspace::showCentralDocument(const QString& id)
{
	auto* dock = m_centralDocuments.value(id, nullptr);
	if (!dock || !m_centerArea)
	{
		return;
	}
	m_centerArea->setCurrentDockWidget(dock);
	dock->toggleView(true);
}

void DockWorkspace::saveLayout(QSettings& settings) const
{
	settings.setValue(QStringLiteral("dock/state"), m_dockManager->saveState());
}

void DockWorkspace::restoreLayout(QSettings& settings)
{
	const QByteArray state = settings.value(QStringLiteral("dock/state")).toByteArray();
	if (!state.isEmpty())
	{
		m_dockManager->restoreState(state);
	}
}

void DockWorkspace::resetToDefaultLayout()
{
	m_dockManager->openPerspective(QStringLiteral("Default"));
}
