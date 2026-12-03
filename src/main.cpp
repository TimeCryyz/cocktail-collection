#include "mainwindow.h"
#include "models/cocktailmodel.h"

#include <QApplication>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    QApplication a(argc, argv);

    QCoreApplication::setOrganizationName(QStringLiteral("TimeCryyz"));
    QCoreApplication::setApplicationName(QStringLiteral("CocktailCollection"));

    qRegisterMetaType<Cocktail>("Cocktail");
    qRegisterMetaType<QList<Cocktail>>("QList<Cocktail>");

    MainWindow w;
    w.show();
    return a.exec();
}
