#include "RibbonBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

RibbonBar::RibbonBar(QWidget* parent)
	: QWidget(parent)
{
	setObjectName(QStringLiteral("RibbonBar"));
	auto* root = new QVBoxLayout(this);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(0);

	m_tabRow = new QWidget(this);
	m_tabRow->setObjectName(QStringLiteral("RibbonTabRow"));
	m_tabLayout = new QHBoxLayout(m_tabRow);
	m_tabLayout->setContentsMargins(8, 4, 8, 0);
	m_tabLayout->setSpacing(16);
	root->addWidget(m_tabRow);

	m_pages = new QStackedWidget(this);
	m_pages->setObjectName(QStringLiteral("RibbonPages"));
	root->addWidget(m_pages, 1);
}

int RibbonBar::addPage(const QString& tabTitle, RibbonPageBuilder builder)
{
	auto* tab = new QToolButton(m_tabRow);
	tab->setText(tabTitle);
	tab->setAutoRaise(true);
	tab->setToolButtonStyle(Qt::ToolButtonTextOnly);
	tab->setProperty("ribbonTab", true);
	const int index = m_pages->count();
	m_tabLayout->addWidget(tab);
	m_tabButtons.append(tab);

	auto* page = new QWidget;
	page->setObjectName(QStringLiteral("RibbonPage"));
	auto* pageLayout = new QHBoxLayout(page);
	pageLayout->setContentsMargins(8, 8, 8, 8);
	pageLayout->setSpacing(0);
	if (builder)
	{
		builder(page);
	}
	m_pages->addWidget(page);

	connect(tab, &QToolButton::clicked, this, [this, index]() { selectPage(index); });

	if (index == 0)
	{
		selectPage(0);
	}
	return index;
}

void RibbonBar::selectPage(int index)
{
	if (index < 0 || index >= m_pages->count())
	{
		return;
	}
	m_pages->setCurrentIndex(index);
	for (int i = 0; i < m_tabButtons.size(); ++i)
	{
		m_tabButtons[i]->setProperty("active", i == index);
		m_tabButtons[i]->style()->unpolish(m_tabButtons[i]);
		m_tabButtons[i]->style()->polish(m_tabButtons[i]);
	}
}
