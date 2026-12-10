#pragma once

#include <QMainWindow>

class DockWorkspace;
class RibbonBar;

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	explicit MainWindow(QWidget* parent = nullptr);
	~MainWindow() override;

protected:
	void closeEvent(QCloseEvent* event) override;

private:
	void applyStyleSheet();
	void persistLayout();

	RibbonBar* m_ribbon = nullptr;
	DockWorkspace* m_workspace = nullptr;
	QWidget* m_shell = nullptr;
};
