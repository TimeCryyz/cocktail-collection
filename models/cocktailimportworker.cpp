#include "cocktailimportworker.h"

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QThread>

CocktailImportWorker::CocktailImportWorker(QObject *parent)
    : QObject(parent)
{
    qDebug() << "[IMPORT] worker создан в потоке" << QThread::currentThread();
}

void CocktailImportWorker::cancel()
{
    QMutexLocker locker(&m_mutex);
    m_cancelRequested = true;
}

QStringList CocktailImportWorker::splitCsvLine(const QString &line)
{
    QStringList fields;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (c == QLatin1Char('"')) {
            if (inQuotes && i + 1 < line.size() && line.at(i + 1) == QLatin1Char('"')) {
                current += QLatin1Char('"');
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == QLatin1Char(';') && !inQuotes) {
            fields.append(current);
            current.clear();
        } else {
            current += c;
        }
    }
    fields.append(current);

    for (QString &field : fields)
        field = field.trimmed();
    return fields;
}

void CocktailImportWorker::parseCsv(const QString &path)
{
    qDebug() << "[IMPORT] parseCsv() в потоке" << QThread::currentThread() << path;

    {
        QMutexLocker locker(&m_mutex);
        m_cancelRequested = false;
    }

    const QFileInfo info(path);
    if (!info.exists()) {
        emit errorOccurred(QStringLiteral("Файл не найден: %1").arg(path));
        return;
    }
    if (!info.isFile()) {
        emit errorOccurred(QStringLiteral("Указанный путь не является файлом: %1").arg(path));
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        emit errorOccurred(QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString()));
        return;
    }

    const qint64 total = file.size();
    if (total == 0) {
        emit errorOccurred(QStringLiteral("Файл пуст: %1").arg(path));
        return;
    }

    QList<Cocktail> cocktails;
    int skipped = 0;
    int lastPercent = -1;
    qint64 readBytes = 0;
    int lineNumber = 0;
    bool firstLine = true;

    emit progressChanged(0);

    while (!file.atEnd()) {
        const QByteArray raw = file.readLine();
        if (raw.isEmpty())
            break;
        readBytes += raw.size();
        ++lineNumber;

        const int percent = int(readBytes * 100 / total);
        if (percent != lastPercent) {
            lastPercent = percent;
            emit progressChanged(percent);
        }

        if (lineNumber % 200 == 0) {
            bool stop = false;
            {
                QMutexLocker locker(&m_mutex);
                stop = m_cancelRequested;
            }
            if (stop) {
                qDebug() << "[IMPORT] отмена на" << lastPercent << "%";
                emit cancelled();
                return;
            }
        }

        const QString line = QString::fromUtf8(raw).trimmed();
        if (line.isEmpty())
            continue;

        if (firstLine) {
            firstLine = false;
            if (line.startsWith(QStringLiteral("name"), Qt::CaseInsensitive)
                || line.startsWith(QStringLiteral("название"), Qt::CaseInsensitive)) {
                continue;
            }
        }

        const QStringList fields = splitCsvLine(line);
        if (fields.size() < 4) {
            ++skipped;
            continue;
        }

        Cocktail cocktail;
        cocktail.name = fields.at(0).trimmed();
        cocktail.ingredients = fields.at(1).trimmed();
        bool okStrength = false;
        bool okVolume = false;
        cocktail.strength = fields.at(2).toInt(&okStrength);
        cocktail.volume = fields.at(3).toInt(&okVolume);
        cocktail.kind = fields.size() > 4 ? fields.at(4).trimmed()
                                          : QStringLiteral("Коктейль");
        cocktail.instructions = fields.size() > 5 ? fields.at(5).trimmed() : QString();
        cocktail.source = fields.size() > 6 ? fields.at(6).trimmed()
                                            : QStringLiteral("Добавлено вручную");
        if (cocktail.source.isEmpty())
            cocktail.source = QStringLiteral("Добавлено вручную");
        cocktail.calories = fields.size() > 7 ? fields.at(7).toInt() : 0;
        if (cocktail.calories < 0)
            cocktail.calories = 0;
        if (cocktail.kind != QStringLiteral("Коктейль")
            && cocktail.kind != QStringLiteral("Блюдо")) {
            cocktail.kind = QStringLiteral("Коктейль");
        }

        if (cocktail.name.isEmpty() || !okStrength || !okVolume
            || cocktail.strength < 0 || cocktail.strength > 100
            || cocktail.volume < 0 || cocktail.volume > 5000) {
            ++skipped;
            continue;
        }

        cocktail.id = -1;
        cocktails.append(cocktail);
    }

    emit progressChanged(100);
    qDebug() << "[IMPORT] готово: коктейлей" << cocktails.size() << ", пропущено" << skipped;
    emit finished(cocktails, skipped);
}
