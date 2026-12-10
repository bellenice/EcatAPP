#include "MainWindow.h"

#include "DockWorkspace.h"
#include "EtherCatRibbonSetup.h"
#include "RibbonBar.h"

#include <QCloseEvent>
#include <QFile>
#include <QSettings>
#include <QStatusBar>
#include <QTextStream>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
	: QMainWindow(parent)
{
	setWindowTitle(tr("EtherCAT 控制系统"));
	resize(1280, 800);

	m_shell = new QWidget(this);
	auto* shellLayout = new QVBoxLayout(m_shell);
	shellLayout->setContentsMargins(0, 0, 0, 0);
	shellLayout->setSpacing(0);

	m_ribbon = new RibbonBar(m_shell);
	shellLayout->addWidget(m_ribbon);

	m_workspace = new DockWorkspace(m_shell, this);
	shellLayout->addWidget(m_workspace->dockManager(), 1);

	setCentralWidget(m_shell);

	EtherCatRibbonSetup::build(m_ribbon, m_workspace);
	applyStyleSheet();

	QSettings settings(QStringLiteral("QtADS"), QStringLiteral("EtherCatHmiExample"));
	m_workspace->restoreLayout(settings);

	statusBar()->showMessage(tr("就绪 — 可在 ribbon/EtherCatRibbonSetup.cpp 与 docking/DockWorkspace.cpp 中扩展"));
}

MainWindow::~MainWindow() = default;

void MainWindow::closeEvent(QCloseEvent* event)
{
	persistLayout();
	m_workspace->dockManager()->deleteLater();
	QMainWindow::closeEvent(event);
}

void MainWindow::persistLayout()
{
	QSettings settings(QStringLiteral("QtADS"), QStringLiteral("EtherCatHmiExample"));
	settings.setValue(QStringLiteral("mainwindow/geometry"), saveGeometry());
	m_workspace->saveLayout(settings);
}

void MainWindow::applyStyleSheet()
{
	// ADS 内置 VS 浅色样式（与 demo 相同，便于后期替换为自有 QSS）
	const QStringList candidates = {
	    QStringLiteral(":/ethercat/res/visual_studio_light.css"),
	    QStringLiteral(":/adsdemo/res/visual_studio_light.css"),
	};
	for (const QString& path : candidates)
	{
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			continue;
		}
		QTextStream in(&file);
		m_workspace->dockManager()->setStyleSheet(in.readAll());
		break;
	}

	setStyleSheet(QStringLiteral(
	    "#RibbonBar { background: #f3f3f3; border-bottom: 1px solid #d0d0d0; }"
	    "#RibbonTabRow { background: #fafafa; }"
	    "QToolButton[ribbonTab=\"true\"] { border: none; padding: 6px 8px; color: #333; }"
	    "QToolButton[ribbonTab=\"true\"][active=\"true\"] { font-weight: bold; border-bottom: 2px solid #0078d4; }"
	    "#RibbonPages { background: #ececec; min-height: 110px; }"
	    "#RibbonGroup { background: transparent; }"
	    "#RibbonGroupTitle { color: #666; font-size: 11px; }"));
}
