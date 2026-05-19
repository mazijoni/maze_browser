#include "updater/UpdaterApp.h"

#include <QCoreApplication>

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Orbit"));
    QCoreApplication::setApplicationName(QStringLiteral("OrbitUpdater"));

    UpdaterApp updater(argc, argv);
    return updater.run();
}
