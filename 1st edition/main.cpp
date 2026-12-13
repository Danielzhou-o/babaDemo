#include "game.h"

#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    Level level = Level::demoPushBox();
    Game game;
    game.loadLevel(level);

    out << "BabaDemo v1.0 core rules demo\n";
    out << "level: " << level.name << " (" << level.width << "x" << level.height << ")\n";
    out << "entities: " << game.entities().size() << "\n";
    out << "rules: " << game.activeRules().join(QStringLiteral(" | ")) << "\n";

    const bool moved = game.move(0, -1);
    out << "move(0,-1): changed=" << (moved ? "true" : "false")
        << ", moves=" << game.moveCount() << "\n";

    const bool undone = game.undo();
    out << "undo: " << (undone ? "true" : "false")
        << ", moves=" << game.moveCount() << "\n";
    out << "v1.0 core demo finished.\n";
    return 0;
}
