#include "mainwindow.h"
#include "logger.h"
#include "models/cocktailio.h"
#include "models/cocktailmodel.h"

#include <QApplication>
#include <QDir>
#include <QStandardPaths>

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
    qRegisterMetaType<WeatherData>("WeatherData");

    const QString logDirectory =
        QDir(CocktailIO::dataDirectory()).filePath(QStringLiteral("logs"));
    QString logError;
    if (!Logger::install(logDirectory, &logError))
        qWarning().noquote() << logError;
    else
        qInfo().noquote() << "[LOG] журнал:" << Logger::filePath();

    MainWindow window;
    window.show();

    const int code = a.exec();
    Logger::shutdown();
    return code;
}
