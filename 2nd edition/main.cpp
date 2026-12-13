#include "widget.h"

#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName(QStringLiteral("BabaDemo"));
    a.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    Widget w;
    w.show();
    return QApplication::exec();
}
