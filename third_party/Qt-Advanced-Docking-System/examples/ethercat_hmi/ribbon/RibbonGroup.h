#pragma once

#include <QFrame>
#include <QString>

class QBoxLayout;

/** Ribbon 底部带分组标题的一列控件容器。 */
class RibbonGroup : public QFrame
{
	Q_OBJECT

public:
	explicit RibbonGroup(const QString& title, QWidget* parent = nullptr);

	QBoxLayout* contentLayout() const { return m_contentLayout; }

private:
	QBoxLayout* m_contentLayout = nullptr;
};
