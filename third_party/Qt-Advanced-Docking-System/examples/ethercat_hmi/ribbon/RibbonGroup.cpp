#include "RibbonGroup.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

RibbonGroup::RibbonGroup(const QString& title, QWidget* parent)
	: QFrame(parent)
{
	setObjectName(QStringLiteral("RibbonGroup"));
	auto* outer = new QVBoxLayout(this);
	outer->setContentsMargins(8, 6, 8, 2);
	outer->setSpacing(4);

	auto* contentHost = new QWidget(this);
	m_contentLayout = new QHBoxLayout(contentHost);
	m_contentLayout->setContentsMargins(0, 0, 0, 0);
	m_contentLayout->setSpacing(6);
	outer->addWidget(contentHost, 1);

	auto* caption = new QLabel(title, this);
	caption->setObjectName(QStringLiteral("RibbonGroupTitle"));
	caption->setAlignment(Qt::AlignHCenter);
	outer->addWidget(caption);
}
