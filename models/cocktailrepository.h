#ifndef COCKTAILREPOSITORY_H
#define COCKTAILREPOSITORY_H

#include <QList>
#include <QSqlDatabase>
#include <QString>

#include "models/cocktailmodel.h"

// Слой доступа к SQLite: схема, CRUD и пакетная вставка в транзакции.
class CocktailRepository
{
public:
    explicit CocktailRepository(const QString &connectionName = QStringLiteral("cocktails"));
    ~CocktailRepository();

    bool open(QString *error = nullptr);
    bool ensureSchema(QString *error = nullptr);
    bool seedIfEmpty(QString *error = nullptr);

    QList<Cocktail> allCocktails(QString *error = nullptr) const;
    bool addCocktail(const Cocktail &cocktail, int *newId = nullptr, QString *error = nullptr);
    bool updateCocktail(const Cocktail &cocktail, QString *error = nullptr);
    bool removeCocktail(int id, QString *error = nullptr);
    bool clearAll(QString *error = nullptr);
    bool bulkInsert(const QList<Cocktail> &cocktails, int *inserted = nullptr,
                    QString *error = nullptr);

    int count() const;
    QSqlDatabase connection() const;
    QString path() const { return m_path; }

    static QString dataDirectory();
    static QString defaultPath();

private:
    Q_DISABLE_COPY(CocktailRepository)

    static void setError(QString *error, const QString &text);

    QString m_name;
    QString m_path;
};

#endif // COCKTAILREPOSITORY_H
