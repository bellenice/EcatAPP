#include "mainwindow.h"

#include <QApplication>
#include <QFile>
#include <QTextStream>

namespace {

void loadApplicationStyle()
{
    QFile file(QStringLiteral(":/styles/app.qss"));
    if (!file.open(QFile::ReadOnly | QFile::Text))
        return;
    QTextStream stream(&file);
    qApp->setStyleSheet(stream.readAll());
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName(QStringLiteral("EtCATapp"));
    a.setOrganizationName(QStringLiteral("EtCapp"));
    loadApplicationStyle();
    MainWindow w;
    w.show();
    return a.exec();
}
