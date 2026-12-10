#pragma once

#include "DockManager.h"

#include <QHash>
#include <QObject>
#include <QString>

class QPlainTextEdit;
class QTreeView;
class QTableWidget;

/**
 * Registers dock panels and central documents for the EtherCAT HMI shell.
 * Add new panels in registerPanels() / addCentralDocument().
 */
class DockWorkspace : public QObject
{
	Q_OBJECT

public:
	explicit DockWorkspace(QWidget* dockManagerParent, QObject* parent = nullptr);

	ads::CDockManager* dockManager() const { return m_dockManager; }

	ads::CDockWidget* panel(const QString& id) const;
	QAction* panelToggleAction(const QString& id) const;

	/** Opens or focuses a central document tab (VS-style editor area). */
	void showCentralDocument(const QString& id);

	void saveLayout(class QSettings& settings) const;
	void restoreLayout(class QSettings& settings);

public slots:
	void resetToDefaultLayout();

private:
	void configureAds();
	void registerPanels();
	ads::CDockWidget* createPanel(const QString& id, const QString& title, QWidget* content);
	void addCentralDocument(const QString& id, const QString& title, QWidget* content);

	ads::CDockManager* m_dockManager = nullptr;
	ads::CDockAreaWidget* m_centerArea = nullptr;

	QHash<QString, ads::CDockWidget*> m_panels;
	QHash<QString, ads::CDockWidget*> m_centralDocuments;
};
