#include <QApplication>
#include "game.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("HUST-SE"));
    app.setApplicationName(QStringLiteral("FlyBird"));
    app.setApplicationVersion(QStringLiteral("2.0.0"));

    Game game;
    if (!game.isInitialized()) {
        return 0;
    }

    game.show();
    return app.exec();
}
