#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
	QApplication app(argc, argv);
	QApplication::setApplicationName(QStringLiteral("EtherCAT 控制系统"));
	QApplication::setOrganizationName(QStringLiteral("QtADS"));

	MainWindow window;
	window.show();

	return app.exec();
}
