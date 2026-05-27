#include "app/GameController.h"
#include "app/LevelManager.h"
#include "app/Persistence.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Park Out"));
    QGuiApplication::setOrganizationName(QStringLiteral("ppLab"));
    QGuiApplication::setOrganizationDomain(QStringLiteral("pplab.example"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/appicon.svg")));

    // Persistence and level catalogue are plain C++/Qt services injected into
    // QML as context properties. The controller orchestrates the game core.
    Persistence persistence;
    persistence.load();

    LevelManager levelManager(&persistence);
    GameController controller(&levelManager, &persistence);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("game"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("levelManager"), &levelManager);
    engine.rootContext()->setContextProperty(QStringLiteral("progress"), &persistence);

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.loadFromModule("ParkOut", "Main");
    if (engine.rootObjects().isEmpty())
        return -1;

    // Kick off the asynchronous load of the bundled levels.
    levelManager.loadAsync();

    return app.exec();
}
