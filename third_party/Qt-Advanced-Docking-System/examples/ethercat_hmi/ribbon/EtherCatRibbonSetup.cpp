#include "EtherCatRibbonSetup.h"

#include "DockWorkspace.h"
#include "RibbonBar.h"
#include "RibbonGroup.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
QToolButton* ribbonLargeButton(QWidget* parent, const QIcon& icon, const QString& text)
{
	auto* btn = new QToolButton(parent);
	btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	btn->setIcon(icon);
	btn->setText(text);
	btn->setIconSize(QSize(32, 32));
	btn->setAutoRaise(true);
	btn->setMinimumWidth(72);
	return btn;
}

QToolButton* ribbonSmallButton(QWidget* parent, const QIcon& icon, const QString& text)
{
	auto* btn = new QToolButton(parent);
	btn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	btn->setIcon(icon);
	btn->setText(text);
	btn->setIconSize(QSize(16, 16));
	btn->setAutoRaise(true);
	return btn;
}

void addSeparator(QHBoxLayout* layout)
{
	auto* line = new QFrame;
	line->setFrameShape(QFrame::VLine);
	line->setFrameShadow(QFrame::Sunken);
	line->setFixedWidth(1);
	layout->addWidget(line);
}

void wirePanelToggle(DockWorkspace* workspace, const QString& panelId, QCheckBox* box)
{
	if (!box)
	{
		return;
	}
	if (QAction* action = workspace->panelToggleAction(panelId))
	{
		box->setChecked(action->isChecked());
		QObject::connect(box, &QCheckBox::toggled, action, &QAction::setChecked);
		QObject::connect(action, &QAction::toggled, box, &QCheckBox::setChecked);
	}
}

void wirePanelToggle(DockWorkspace* workspace, const QString& panelId, QToolButton* button)
{
	if (!button)
	{
		return;
	}
	if (QAction* action = workspace->panelToggleAction(panelId))
	{
		button->setCheckable(true);
		button->setChecked(action->isChecked());
		QObject::connect(button, &QToolButton::toggled, action, &QAction::setChecked);
		QObject::connect(action, &QAction::toggled, button, &QToolButton::setChecked);
	}
}
} // namespace

void EtherCatRibbonSetup::build(RibbonBar* ribbon, DockWorkspace* workspace)
{
	const QStyle* style = ribbon->style();

	ribbon->addPage(QObject::tr("文件(F)"), [](QWidget* page) {
		auto* layout = new QHBoxLayout(page);
		auto* group = new RibbonGroup(QObject::tr("文件"), page);
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_DialogOpenButton),
		                      QObject::tr("打开工程")));
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_DialogSaveButton),
		                      QObject::tr("保存")));
		layout->addWidget(group);
		layout->addStretch();
	});

	ribbon->addPage(QObject::tr("常用(O)"), [](QWidget* page) {
		auto* layout = new QHBoxLayout(page);
		auto* group = new RibbonGroup(QObject::tr("常用"), page);
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_FileDialogContentsView),
		                      QObject::tr("连接")));
		layout->addWidget(group);
		layout->addStretch();
	});

	ribbon->addPage(QObject::tr("控制器(C)"), [](QWidget* page) {
		auto* layout = new QHBoxLayout(page);
		auto* group = new RibbonGroup(QObject::tr("控制器"), page);
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_DriveNetIcon),
		                      QObject::tr("连接")));
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_BrowserStop),
		                      QObject::tr("断开连接")));
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_ArrowDown),
		                      QObject::tr("下载到RAM")));
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_ArrowDown),
		                      QObject::tr("下载到ROM")));
		layout->addWidget(group);

		addSeparator(layout);
		auto* alarmGroup = new RibbonGroup(QObject::tr("指示灯"), page);
		auto* alm = new QLabel(alarmGroup);
		alm->setFixedSize(48, 48);
		alm->setStyleSheet(QStringLiteral(
		    "background: #e53935; border-radius: 24px; border: 2px solid #b71c1c;"));
		alm->setToolTip(QObject::tr("ALM 报警指示（示例）"));
		auto* almText = new QLabel(QStringLiteral("ALM"), alarmGroup);
		almText->setAlignment(Qt::AlignHCenter);
		auto* almLayout = new QVBoxLayout;
		almLayout->addWidget(alm, 0, Qt::AlignHCenter);
		almLayout->addWidget(almText);
		alarmGroup->contentLayout()->addLayout(almLayout);
		layout->addWidget(alarmGroup);
		layout->addStretch();
	});

	ribbon->addPage(QObject::tr("编辑(E)"), [](QWidget* page) {
		auto* layout = new QHBoxLayout(page);
		auto* group = new RibbonGroup(QObject::tr("编辑"), page);
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_DialogResetButton),
		                      QObject::tr("粘贴")));
		auto* stack = new QVBoxLayout;
		stack->addWidget(ribbonSmallButton(group, QApplication::style()->standardIcon(QStyle::SP_TrashIcon),
		                                   QObject::tr("删除")));
		stack->addWidget(ribbonSmallButton(group, QApplication::style()->standardIcon(QStyle::SP_FileLinkIcon),
		                                   QObject::tr("复制")));
		group->contentLayout()->addLayout(stack);
		layout->addWidget(group);
		layout->addStretch();
	});

	ribbon->addPage(QObject::tr("视图(V)"), [workspace](QWidget* page) {
		auto* layout = new QHBoxLayout(page);
		auto* windowGroup = new RibbonGroup(QObject::tr("窗口"), page);
		auto* gridHost = new QWidget(windowGroup);
		auto* grid = new QGridLayout(gridHost);
		grid->setSpacing(4);

		struct PanelDef
		{
			const char* id;
			const char* label;
			QStyle::StandardPixmap icon;
		};
		const PanelDef panels[] = {
		    {"project", QT_TRANSLATE_NOOP("EtherCatRibbon", "工程"), QStyle::SP_DirIcon},
		    {"tags", QT_TRANSLATE_NOOP("EtherCatRibbon", "标签"), QStyle::SP_FileDialogDetailedView},
		    {"command_output", QT_TRANSLATE_NOOP("EtherCatRibbon", "命令与输出"), QStyle::SP_ComputerIcon},
		    {"find_results", QT_TRANSLATE_NOOP("EtherCatRibbon", "查找结果"), QStyle::SP_FileDialogContentsView},
		    {"watch", QT_TRANSLATE_NOOP("EtherCatRibbon", "监视"), QStyle::SP_FileDialogInfoView},
		    {"properties", QT_TRANSLATE_NOOP("EtherCatRibbon", "属性"), QStyle::SP_FileDialogInfoView},
		};

		int row = 0;
		int col = 0;
		for (const PanelDef& def : panels)
		{
			auto* btn = ribbonSmallButton(
			    gridHost, QApplication::style()->standardIcon(def.icon), QObject::tr(def.label));
			wirePanelToggle(workspace, QString::fromLatin1(def.id), btn);
			grid->addWidget(btn, row, col);
			++col;
			if (col >= 3)
			{
				col = 0;
				++row;
			}
		}
		windowGroup->contentLayout()->addWidget(gridHost);
		layout->addWidget(windowGroup);

		addSeparator(layout);
		auto* layoutGroup = new RibbonGroup(QObject::tr("布局"), page);
		auto* resetBtn = ribbonLargeButton(
		    layoutGroup, QApplication::style()->standardIcon(QStyle::SP_BrowserReload),
		    QObject::tr("重置窗口布局"));
		QObject::connect(resetBtn, &QToolButton::clicked, workspace, &DockWorkspace::resetToDefaultLayout);
		layoutGroup->contentLayout()->addWidget(resetBtn);
		layout->addWidget(layoutGroup);
		layout->addStretch();
	});

	ribbon->addPage(QObject::tr("工具(T)"), [workspace](QWidget* page) {
		auto* layout = new QHBoxLayout(page);
		auto* group = new RibbonGroup(QObject::tr("工具"), page);
		const struct
		{
			const char* docId;
			const char* label;
		} tools[] = {
		    {"oscilloscope", QT_TRANSLATE_NOOP("EtherCatRibbon", "示波器")},
		    {"main_view", QT_TRANSLATE_NOOP("EtherCatRibbon", "主画面")},
		    {"program_editor", QT_TRANSLATE_NOOP("EtherCatRibbon", "程序")},
		};
		for (const auto& tool : tools)
		{
			auto* btn = ribbonLargeButton(
			    group, style->standardIcon(QStyle::SP_DesktopIcon), QObject::tr(tool.label));
			QObject::connect(btn, &QToolButton::clicked, workspace, [workspace, id = QString::fromLatin1(tool.docId)]() {
				workspace->showCentralDocument(id);
			});
			group->contentLayout()->addWidget(btn);
		}
		layout->addWidget(group);
		layout->addStretch();
	});

	ribbon->addPage(QObject::tr("调试(D)"), [](QWidget* page) {
		auto* layout = new QHBoxLayout(page);
		auto* group = new RibbonGroup(QObject::tr("调试"), page);
		group->contentLayout()->addWidget(
		    ribbonLargeButton(group, QApplication::style()->standardIcon(QStyle::SP_MediaPlay),
		                      QObject::tr("启动/停止调试")));
		auto* col = new QVBoxLayout;
		col->addWidget(ribbonSmallButton(group, QApplication::style()->standardIcon(QStyle::SP_MediaPlay),
		                                 QObject::tr("运行")));
		col->addWidget(ribbonSmallButton(group, QApplication::style()->standardIcon(QStyle::SP_MediaPause),
		                                 QObject::tr("暂停")));
		group->contentLayout()->addLayout(col);
		layout->addWidget(group);
		layout->addStretch();
	});
}
