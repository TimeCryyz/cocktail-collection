#include "cocktailio.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLocale>
#include <QSaveFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStringConverter>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace {
constexpr int kJsonVersion = 1;

QString csvEscape(QString value)
{
    if (value.contains(';') || value.contains('"') || value.contains('\n')
        || value.contains('\r')) {
        value.replace('"', QStringLiteral("\"\""));
        return QStringLiteral("\"") + value + QStringLiteral("\"");
    }
    return value;
}
} // namespace

QString CocktailIO::dataDirectory()
{
    const QString override = qEnvironmentVariable("COCKTAIL_DATA_DIR");
    if (!override.isEmpty()) {
        QDir().mkpath(override);
        return override;
    }

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir;
}

QString CocktailIO::defaultJsonPath()
{
    return QDir(dataDirectory()).filePath(QStringLiteral("cocktails_export.json"));
}

QString CocktailIO::defaultCsvPath()
{
    return QDir(dataDirectory()).filePath(QStringLiteral("cocktails_export.csv"));
}

QString CocktailIO::defaultXmlPath()
{
    return QDir(dataDirectory()).filePath(QStringLiteral("cocktails_export.xml"));
}

QString CocktailIO::backupDirectory()
{
    const QString dir = QDir(dataDirectory()).filePath(QStringLiteral("backups"));
    QDir().mkpath(dir);
    return dir;
}

bool CocktailIO::exportJson(const QString &path, const QList<Cocktail> &cocktails,
                            QString *error)
{
    QJsonArray array;
    for (const Cocktail &cocktail : cocktails) {
        QJsonObject object;
        object["id"] = cocktail.id;
        object["name"] = cocktail.name;
        object["ingredients"] = cocktail.ingredients;
        object["strength"] = cocktail.strength;
        object["volume"] = cocktail.volume;
        object["kind"] = cocktail.kind;
        object["instructions"] = cocktail.instructions;
        object["source"] = cocktail.source;
        object["calories"] = cocktail.calories;
        array.append(object);
    }

    QJsonObject root;
    root["formatVersion"] = kJsonVersion;
    root["application"] = QStringLiteral("CocktailCollection");
    root["exportedAt"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    root["count"] = cocktails.size();
    root["items"] = array;

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть файл для записи: %1")
                         .arg(file.errorString());
        return false;
    }

    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        if (error)
            *error = QStringLiteral("Запись не завершена: %1").arg(file.errorString());
        return false;
    }
    if (!file.commit()) {
        if (error)
            *error = QStringLiteral("Не удалось сохранить файл: %1").arg(file.errorString());
        return false;
    }
    return true;
}

bool CocktailIO::importJson(const QString &path, QList<Cocktail> *cocktails, QString *error)
{
    if (!cocktails) {
        if (error)
            *error = QStringLiteral("Не передан приёмник данных");
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString());
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error)
            *error = QStringLiteral("Ошибка разбора JSON: %1").arg(parseError.errorString());
        return false;
    }
    if (!document.isObject()) {
        if (error)
            *error = QStringLiteral("Ожидался JSON-объект верхнего уровня");
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value("formatVersion").toInt() != kJsonVersion) {
        if (error)
            *error = QStringLiteral("Неподдерживаемая версия формата");
        return false;
    }
    if (!root.value("items").isArray()) {
        if (error)
            *error = QStringLiteral("Поле items отсутствует или не является массивом");
        return false;
    }

    QList<Cocktail> loaded;
    const QJsonArray array = root.value("items").toArray();
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        Cocktail cocktail;
        cocktail.name = object.value("name").toString().trimmed();
        if (cocktail.name.isEmpty())
            continue;
        cocktail.ingredients = object.value("ingredients").toString();
        cocktail.strength = object.value("strength").toInt(0);
        cocktail.volume = object.value("volume").toInt(0);
        cocktail.kind = object.value("kind").toString(QStringLiteral("Коктейль"));
        if (cocktail.kind.isEmpty())
            cocktail.kind = QStringLiteral("Коктейль");
        cocktail.instructions = object.value("instructions").toString();
        cocktail.source = object.value("source").toString(QStringLiteral("Добавлено вручную"));
        if (cocktail.source.isEmpty())
            cocktail.source = QStringLiteral("Добавлено вручную");
        cocktail.calories = object.value("calories").toInt(0);
        loaded.append(cocktail);
    }

    *cocktails = loaded;
    return true;
}

bool CocktailIO::exportCsv(const QString &path, const QList<Cocktail> &cocktails,
                           QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString());
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "name;ingredients;strength;volume;kind;instructions;source;calories\n";
    for (const Cocktail &cocktail : cocktails) {
        out << csvEscape(cocktail.name) << ';'
            << csvEscape(cocktail.ingredients) << ';'
            << cocktail.strength << ';'
            << cocktail.volume << ';'
            << csvEscape(cocktail.kind) << ';'
            << csvEscape(cocktail.instructions) << ';'
            << csvEscape(cocktail.source) << ';'
            << cocktail.calories << '\n';
    }
    out.flush();

    if (file.error() != QFile::NoError) {
        if (error)
            *error = QStringLiteral("Ошибка записи: %1").arg(file.errorString());
        return false;
    }
    return true;
}

bool CocktailIO::exportXml(const QString &path, const QList<Cocktail> &cocktails,
                           QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString());
        return false;
    }

    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(2);
    writer.writeStartDocument();
    writer.writeStartElement(QStringLiteral("cocktails"));
    writer.writeAttribute(QStringLiteral("formatVersion"), QStringLiteral("1"));

    for (const Cocktail &cocktail : cocktails) {
        writer.writeStartElement(QStringLiteral("cocktail"));
        writer.writeTextElement(QStringLiteral("name"), cocktail.name);
        writer.writeTextElement(QStringLiteral("ingredients"), cocktail.ingredients);
        writer.writeTextElement(QStringLiteral("strength"), QString::number(cocktail.strength));
        writer.writeTextElement(QStringLiteral("volume"), QString::number(cocktail.volume));
        writer.writeTextElement(QStringLiteral("kind"), cocktail.kind);
        writer.writeTextElement(QStringLiteral("instructions"), cocktail.instructions);
        writer.writeTextElement(QStringLiteral("source"), cocktail.source);
        writer.writeTextElement(QStringLiteral("calories"), QString::number(cocktail.calories));
        writer.writeEndElement();
    }

    writer.writeEndElement();
    writer.writeEndDocument();

    if (writer.hasError()) {
        if (error)
            *error = QStringLiteral("Запись XML не завершена");
        return false;
    }
    if (file.error() != QFile::NoError) {
        if (error)
            *error = QStringLiteral("Ошибка записи: %1").arg(file.errorString());
        return false;
    }
    return true;
}

bool CocktailIO::importXml(const QString &path, QList<Cocktail> *cocktails, QString *error)
{
    if (!cocktails) {
        if (error)
            *error = QStringLiteral("Не передан приёмник данных");
        return false;
    }

    QFile file(path);
    if (!file.exists()) {
        if (error)
            *error = QStringLiteral("Файл не найден: %1").arg(path);
        return false;
    }
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString());
        return false;
    }

    QXmlStreamReader reader(&file);
    QList<Cocktail> loaded;
    bool rootSeen = false;

    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.tokenType() != QXmlStreamReader::StartElement)
            continue;

        if (!rootSeen) {
            if (reader.name() != QLatin1String("cocktails")) {
                if (error)
                    *error = QStringLiteral("Ожидался документ cocktails");
                return false;
            }
            const QString version = reader.attributes()
                                        .value(QStringLiteral("formatVersion"))
                                        .toString();
            if (version != QLatin1String("1")) {
                if (error)
                    *error = QStringLiteral("Неподдерживаемая версия формата XML");
                return false;
            }
            rootSeen = true;
            continue;
        }

        if (reader.name() != QLatin1String("cocktail"))
            continue;

        Cocktail cocktail;
        while (!(reader.tokenType() == QXmlStreamReader::EndElement
                 && reader.name() == QLatin1String("cocktail"))) {
            reader.readNext();
            if (reader.tokenType() != QXmlStreamReader::StartElement)
                continue;
            const QString name = reader.name().toString();
            const QString text = reader.readElementText().trimmed();
            if (name == QLatin1String("name"))
                cocktail.name = text;
            else if (name == QLatin1String("ingredients"))
                cocktail.ingredients = text;
            else if (name == QLatin1String("strength"))
                cocktail.strength = text.toInt();
            else if (name == QLatin1String("volume"))
                cocktail.volume = text.toInt();
            else if (name == QLatin1String("kind"))
                cocktail.kind = text;
            else if (name == QLatin1String("instructions"))
                cocktail.instructions = text;
            else if (name == QLatin1String("source"))
                cocktail.source = text;
            else if (name == QLatin1String("calories"))
                cocktail.calories = text.toInt();
        }

        if (!cocktail.name.isEmpty())
            loaded.append(cocktail);
    }

    if (reader.hasError()) {
        if (error)
            *error = QStringLiteral("Неверный XML: %1").arg(reader.errorString());
        return false;
    }
    if (!rootSeen) {
        if (error)
            *error = QStringLiteral("Документ пуст");
        return false;
    }

    *cocktails = loaded;
    return true;
}

bool CocktailIO::backupDatabase(const QSqlDatabase &db, QString *backupPath, QString *error)
{
    if (!db.isOpen()) {
        if (error)
            *error = QStringLiteral("База не открыта");
        return false;
    }

    const QString directory = backupDirectory();
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString path = QDir(directory).filePath(QStringLiteral("cocktails_%1.db").arg(stamp));

    QString sqlPath = QDir::fromNativeSeparators(path);
    sqlPath.replace(QLatin1Char('\''), QLatin1String("''"));

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("VACUUM INTO '%1'").arg(sqlPath))) {
        if (error)
            *error = QStringLiteral("Не удалось создать резервную копию: %1")
                         .arg(query.lastError().text());
        return false;
    }

    if (backupPath)
        *backupPath = path;
    return true;
}

QString CocktailIO::formatFileInfo(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists())
        return QStringLiteral("Файл не найден: %1").arg(path);

    QString text;
    text += QStringLiteral("Имя: %1\n").arg(info.fileName());
    text += QStringLiteral("Путь: %1\n").arg(info.absoluteFilePath());
    text += QStringLiteral("Размер: %1\n").arg(QLocale().formattedDataSize(info.size()));
    text += QStringLiteral("Изменён: %1\n").arg(info.lastModified().toString(Qt::ISODate));
    text += QStringLiteral("Тип: %1\n")
                .arg(info.isDir() ? QStringLiteral("каталог") : QStringLiteral("файл"));
    return text;
}
