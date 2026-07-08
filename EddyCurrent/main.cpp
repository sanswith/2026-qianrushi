#include "mainwindow.h"
#include "ElaApplication.h"
#include <QApplication>
#include <QIcon>
#pragma comment(lib, "user32.lib")

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setOrganizationName(QStringLiteral("drawLine"));
    a.setOrganizationDomain(QStringLiteral("local.drawline"));
    a.setApplicationName(QStringLiteral("涡流检测平台"));
    a.setApplicationDisplayName(QStringLiteral("涡流检测平台"));
    a.setWindowIcon(QIcon(QStringLiteral(":/icons/applog.jpg")));
    ElaApplication::getInstance()->init();
    MainWindow w;
    w.setWindowTitle(QStringLiteral("涡流检测平台 v%1").arg(APP_VERSION_STRING));
    w.setWindowIcon(QIcon(QStringLiteral(":/icons/applog.jpg")));
    w.show();
    return a.exec();
}
