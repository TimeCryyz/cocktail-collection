#include "cocktailrepository.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>

CocktailRepository::CocktailRepository(const QString &connectionName)
    : m_name(connectionName)
{
}

CocktailRepository::~CocktailRepository()
{
    {
        QSqlDatabase db = QSqlDatabase::database(m_name, false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_name);
    qDebug() << "[DB] соединение закрыто:" << m_name;
}

void CocktailRepository::setError(QString *error, const QString &text)
{
    if (error)
        *error = text;
}

QString CocktailRepository::dataDirectory()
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

QString CocktailRepository::defaultPath()
{
    return QDir(dataDirectory()).filePath(QStringLiteral("cocktails.db"));
}

QSqlDatabase CocktailRepository::connection() const
{
    return QSqlDatabase::database(m_name);
}

bool CocktailRepository::open(QString *error)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        setError(error, QStringLiteral("Драйвер QSQLITE недоступен. Доступные: %1")
                           .arg(QSqlDatabase::drivers().join(", ")));
        return false;
    }

    m_path = defaultPath();
    const QString dir = QFileInfo(m_path).absolutePath();
    if (!QDir().mkpath(dir)) {
        setError(error, QStringLiteral("Не удалось создать каталог данных: %1").arg(dir));
        return false;
    }

    QSqlDatabase db = QSqlDatabase::contains(m_name)
                          ? QSqlDatabase::database(m_name)
                          : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_name);
    db.setDatabaseName(m_path);
    if (!db.open()) {
        setError(error, QStringLiteral("Не удалось открыть базу: %1")
                           .arg(db.lastError().text()));
        return false;
    }

    qDebug() << "[DB] база открыта:" << m_path;
    return true;
}

bool CocktailRepository::ensureSchema(QString *error)
{
    QSqlQuery query(connection());

    const QString createTable = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS cocktails ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "ingredients TEXT,"
        "strength INTEGER NOT NULL DEFAULT 0,"
        "volume INTEGER NOT NULL DEFAULT 0,"
        "kind TEXT NOT NULL DEFAULT 'Коктейль',"
        "instructions TEXT,"
        "source TEXT NOT NULL DEFAULT 'Добавлено вручную',"
        "calories INTEGER NOT NULL DEFAULT 0,"
        "created_at TEXT NOT NULL)");
    if (!query.exec(createTable)) {
        setError(error, QStringLiteral("Не удалось создать таблицу cocktails: %1")
                           .arg(query.lastError().text()));
        return false;
    }

    // Миграция старой базы: добавляем поля типа и приготовления.
    QSqlQuery info(connection());
    if (!info.exec(QStringLiteral("PRAGMA table_info(cocktails)"))) {
        setError(error, QStringLiteral("Не удалось проверить схему cocktails: %1")
                           .arg(info.lastError().text()));
        return false;
    }
    bool hasKind = false;
    bool hasInstructions = false;
    bool hasSource = false;
    bool hasCalories = false;
    while (info.next()) {
        const QString column = info.value(1).toString();
        if (column == QLatin1String("kind"))
            hasKind = true;
        else if (column == QLatin1String("instructions"))
            hasInstructions = true;
        else if (column == QLatin1String("source"))
            hasSource = true;
        else if (column == QLatin1String("calories"))
            hasCalories = true;
    }
    if (!hasKind) {
        QSqlQuery alter(connection());
        if (!alter.exec(QStringLiteral(
                "ALTER TABLE cocktails ADD COLUMN kind TEXT NOT NULL DEFAULT 'Коктейль'"))) {
            setError(error, QStringLiteral("Не удалось добавить колонку kind: %1")
                               .arg(alter.lastError().text()));
            return false;
        }
    }
    if (!hasInstructions) {
        QSqlQuery alter(connection());
        if (!alter.exec(QStringLiteral("ALTER TABLE cocktails ADD COLUMN instructions TEXT"))) {
            setError(error, QStringLiteral("Не удалось добавить колонку instructions: %1")
                               .arg(alter.lastError().text()));
            return false;
        }
    }
    if (!hasSource) {
        QSqlQuery alter(connection());
        if (!alter.exec(QStringLiteral(
                "ALTER TABLE cocktails ADD COLUMN source TEXT NOT NULL "
                "DEFAULT 'Добавлено вручную'"))) {
            setError(error, QStringLiteral("Не удалось добавить колонку source: %1")
                               .arg(alter.lastError().text()));
            return false;
        }
    }
    if (!hasCalories) {
        QSqlQuery alter(connection());
        if (!alter.exec(QStringLiteral(
                "ALTER TABLE cocktails ADD COLUMN calories INTEGER NOT NULL DEFAULT 0"))) {
            setError(error, QStringLiteral("Не удалось добавить колонку calories: %1")
                               .arg(alter.lastError().text()));
            return false;
        }
    }

    const QString createIndex = QStringLiteral(
        "CREATE INDEX IF NOT EXISTS idx_cocktails_name ON cocktails(name)");
    if (!query.exec(createIndex)) {
        setError(error, QStringLiteral("Не удалось создать индекс: %1")
                           .arg(query.lastError().text()));
        return false;
    }
    return true;
}

QList<Cocktail> CocktailRepository::allCocktails(QString *error) const
{
    QList<Cocktail> result;
    QSqlQuery query(connection());
    if (!query.exec(QStringLiteral(
            "SELECT id, name, ingredients, strength, volume, kind, instructions, source, calories "
            "FROM cocktails ORDER BY name COLLATE NOCASE"))) {
        setError(error, QStringLiteral("Не удалось прочитать коктейли: %1")
                           .arg(query.lastError().text()));
        return result;
    }

    while (query.next()) {
        Cocktail cocktail;
        cocktail.id = query.value(0).toInt();
        cocktail.name = query.value(1).toString();
        cocktail.ingredients = query.value(2).toString();
        cocktail.strength = query.value(3).toInt();
        cocktail.volume = query.value(4).toInt();
        cocktail.kind = query.value(5).toString();
        if (cocktail.kind.isEmpty())
            cocktail.kind = QStringLiteral("Коктейль");
        cocktail.instructions = query.value(6).toString();
        cocktail.source = query.value(7).toString();
        if (cocktail.source.isEmpty())
            cocktail.source = QStringLiteral("Добавлено вручную");
        cocktail.calories = query.value(8).toInt();
        result.append(cocktail);
    }
    return result;
}

bool CocktailRepository::addCocktail(const Cocktail &cocktail, int *newId, QString *error)
{
    QSqlQuery query(connection());
    query.prepare(QStringLiteral(
        "INSERT INTO cocktails (name, ingredients, strength, volume, kind, instructions, source, calories, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.bindValue(0, cocktail.name);
    query.bindValue(1, cocktail.ingredients);
    query.bindValue(2, cocktail.strength);
    query.bindValue(3, cocktail.volume);
    query.bindValue(4, cocktail.kind);
    query.bindValue(5, cocktail.instructions);
    query.bindValue(6, cocktail.source);
    query.bindValue(7, cocktail.calories);
    query.bindValue(8, QDateTime::currentDateTime().toString(Qt::ISODate));

    if (!query.exec()) {
        setError(error, QStringLiteral("Не удалось добавить коктейль: %1")
                           .arg(query.lastError().text()));
        return false;
    }
    if (newId)
        *newId = query.lastInsertId().toInt();
    return true;
}

bool CocktailRepository::updateCocktail(const Cocktail &cocktail, QString *error)
{
    if (cocktail.id < 0) {
        setError(error, QStringLiteral("Не указан идентификатор коктейля"));
        return false;
    }

    QSqlQuery query(connection());
    query.prepare(QStringLiteral(
        "UPDATE cocktails SET name = ?, ingredients = ?, strength = ?, volume = ?, "
        "kind = ?, instructions = ?, source = ?, calories = ? WHERE id = ?"));
    query.bindValue(0, cocktail.name);
    query.bindValue(1, cocktail.ingredients);
    query.bindValue(2, cocktail.strength);
    query.bindValue(3, cocktail.volume);
    query.bindValue(4, cocktail.kind);
    query.bindValue(5, cocktail.instructions);
    query.bindValue(6, cocktail.source);
    query.bindValue(7, cocktail.calories);
    query.bindValue(8, cocktail.id);

    if (!query.exec()) {
        setError(error, QStringLiteral("Не удалось обновить коктейль: %1")
                           .arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool CocktailRepository::removeCocktail(int id, QString *error)
{
    QSqlQuery query(connection());
    query.prepare(QStringLiteral("DELETE FROM cocktails WHERE id = ?"));
    query.bindValue(0, id);
    if (!query.exec()) {
        setError(error, QStringLiteral("Не удалось удалить коктейль: %1")
                           .arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool CocktailRepository::clearAll(QString *error)
{
    QSqlQuery query(connection());
    if (!query.exec(QStringLiteral("DELETE FROM cocktails"))) {
        setError(error, QStringLiteral("Не удалось очистить коллекцию: %1")
                           .arg(query.lastError().text()));
        return false;
    }
    query.exec(QStringLiteral("DELETE FROM sqlite_sequence WHERE name = 'cocktails'"));
    return true;
}

bool CocktailRepository::bulkInsert(const QList<Cocktail> &cocktails, int *inserted,
                                    QString *error)
{
    if (cocktails.isEmpty()) {
        if (inserted)
            *inserted = 0;
        return true;
    }

    QSqlDatabase db = connection();
    if (!db.isOpen()) {
        setError(error, QStringLiteral("База не открыта"));
        return false;
    }
    if (!db.transaction()) {
        setError(error, QStringLiteral("Не удалось начать транзакцию: %1")
                           .arg(db.lastError().text()));
        return false;
    }

    QSqlQuery query(db);
    if (!query.prepare(QStringLiteral(
            "INSERT INTO cocktails (name, ingredients, strength, volume, kind, instructions, source, calories, created_at) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"))) {
        const QString message = query.lastError().text();
        db.rollback();
        setError(error, message);
        return false;
    }

    const QString createdAt = QDateTime::currentDateTime().toString(Qt::ISODate);
    int count = 0;
    for (const Cocktail &cocktail : cocktails) {
        query.bindValue(0, cocktail.name);
        query.bindValue(1, cocktail.ingredients);
        query.bindValue(2, cocktail.strength);
        query.bindValue(3, cocktail.volume);
        query.bindValue(4, cocktail.kind);
        query.bindValue(5, cocktail.instructions);
        query.bindValue(6, cocktail.source);
        query.bindValue(7, cocktail.calories);
        query.bindValue(8, createdAt);

        if (!query.exec()) {
            const QString message = query.lastError().text();
            db.rollback();
            setError(error, QStringLiteral("Откат импорта: %1").arg(message));
            return false;
        }
        ++count;
    }

    if (!db.commit()) {
        const QString message = db.lastError().text();
        db.rollback();
        setError(error, QStringLiteral("Не удалось зафиксировать импорт: %1").arg(message));
        return false;
    }

    if (inserted)
        *inserted = count;
    return true;
}

bool CocktailRepository::seedIfEmpty(QString *error)
{
    const int current = count();
    if (current < 0) {
        setError(error, QStringLiteral("Не удалось прочитать количество коктейлей"));
        return false;
    }
    if (current > 0)
        return true;

    const QList<Cocktail> demo = {
        {-1, QStringLiteral("Мохито"), QStringLiteral("Ром, мята, лайм, содовая"), 15, 250,
         QStringLiteral("Коктейль"),
         QStringLiteral("Растереть мяту с лаймом, добавить ром и лёд, долить содовой и перемешать.")},
        {-1, QStringLiteral("Маргарита"), QStringLiteral("Текила, ликер, сок лайма"), 25, 150,
         QStringLiteral("Коктейль"),
         QStringLiteral("Встряхнуть текилу, ликёр и сок лайма со льдом, перелить в бокал.")},
        {-1, QStringLiteral("Омлет"), QStringLiteral("Яйца, молоко, соль, масло"), 0, 0,
         QStringLiteral("Блюдо"),
         QStringLiteral("Взбить яйца с молоком и солью, вылить на разогретую сковороду и "
                        "готовить 3–5 минут."),
         QStringLiteral("Добавлено вручную"), 300}};
    return bulkInsert(demo, nullptr, error);
}

int CocktailRepository::count() const
{
    QSqlQuery query(connection());
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM cocktails")) && query.next())
        return query.value(0).toInt();
    return -1;
}

