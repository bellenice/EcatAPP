#pragma once

#include <QHBoxLayout>
#include <QVector>
#include <QWidget>
#include <QString>
#include <functional>

class QStackedWidget;
class QToolButton;

using RibbonPageBuilder = std::function<void(class QWidget* page)>;

/**
 * 简易 Ribbon：顶部分页 + 下方内容区。
 * 在 EtherCatRibbonSetup.cpp 里注册各页，后期只改该文件即可扩展。
 */
class RibbonBar : public QWidget
{
	Q_OBJECT

public:
	explicit RibbonBar(QWidget* parent = nullptr);

	int addPage(const QString& tabTitle, RibbonPageBuilder builder);

private:
	void selectPage(int index);

	QWidget* m_tabRow = nullptr;
	QHBoxLayout* m_tabLayout = nullptr;
	QStackedWidget* m_pages = nullptr;
	QVector<QToolButton*> m_tabButtons;
};
