#ifndef COCKTAILMODEL_H
#define COCKTAILMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QMetaType>
#include <QString>

struct Cocktail
{
    int id = -1;
    QString name;
    QString ingredients;
    int strength = 0;
    int volume = 0;
    QString kind = QStringLiteral("Коктейль");
    QString instructions;
    QString source = QStringLiteral("Добавлено вручную");
    int calories = 0;
};

Q_DECLARE_METATYPE(Cocktail)
Q_DECLARE_METATYPE(QList<Cocktail>)

class CocktailModel : public QAbstractListModel
{
    Q_OBJECT
public:
    explicit CocktailModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void addCocktail(const Cocktail &cocktail);
    void removeCocktail(int row);
    void setCocktails(const QList<Cocktail> &cocktails);

    QList<Cocktail> getCocktails() const { return m_cocktails; }
    Cocktail cocktailAt(int row) const;

private:
    QList<Cocktail> m_cocktails;
};

#endif // COCKTAILMODEL_H
