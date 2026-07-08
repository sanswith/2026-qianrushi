#include "MobileSessionFacade.h"
#include "TransportSessionService.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("drawLine"));
    app.setOrganizationDomain(QStringLiteral("local.drawline"));
    app.setApplicationName(QStringLiteral("drawLineMobileShell"));
    app.setApplicationDisplayName(QStringLiteral("drawLine Mobile"));

    QQuickStyle::setStyle(QStringLiteral("Material"));

    TransportSessionService transportSessionService;
    MobileSessionFacade facade;
    facade.setTransportSessionService(&transportSessionService);
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &facade);
    engine.load(QUrl(QStringLiteral("qrc:/mobile/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    return app.exec();
}
