#include "mainwindow.h"
#include "macui.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setStyle("Fusion");

    QFont f;
    f.setFamilies({QStringLiteral("Segoe UI Variable Text"), QStringLiteral("Segoe UI"),
                   QStringLiteral("Helvetica Neue")});
    f.setPointSize(10);
    a.setFont(f);

    Mac::applyPalette(a);
    a.setStyleSheet(Mac::styleSheet());
    a.setWindowIcon(Mac::appIcon());

    MainWindow w;
    w.show();
    return QApplication::exec();
}