#ifndef COCKTAILIMPORTWORKER_H
#define COCKTAILIMPORTWORKER_H

#include <QMutex>
#include <QObject>
#include <QStringList>

#include "models/cocktailmodel.h"

// Фоновый импорт CSV (ЛР9): живёт в отдельном потоке, GUI не трогает.
class CocktailImportWorker : public QObject
{
    Q_OBJECT

public:
    explicit CocktailImportWorker(QObject *parent = nullptr);

    // Потокобезопасная отмена: вызывается из GUI-потока.
    void cancel();

public slots:
    void parseCsv(const QString &path);

signals:
    void progressChanged(int percent);
    void finished(const QList<Cocktail> &cocktails, int skipped);
    void errorOccurred(const QString &message);
    void cancelled();

private:
    static QStringList splitCsvLine(const QString &line);

    mutable QMutex m_mutex;
    bool m_cancelRequested = false;
};

#endif // COCKTAILIMPORTWORKER_H
