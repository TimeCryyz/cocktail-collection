#include "cocktailmodel.h"

CocktailModel::CocktailModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_cocktails.append({-1, QStringLiteral("Мохито"),
                        QStringLiteral("Ром, мята, лайм, содовая"), 15, 250,
                        QStringLiteral("Коктейль"),
                        QStringLiteral("Растереть мяту с лаймом, добавить ром, лёд и содовую.")});
    m_cocktails.append({-1, QStringLiteral("Маргарита"),
                        QStringLiteral("Текила, ликер, сок лайма"), 25, 150,
                        QStringLiteral("Коктейль"),
                        QStringLiteral("Встряхнуть ингредиенты со льдом и перелить в бокал.")});
}

int CocktailModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_cocktails.size();
}

QVariant CocktailModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_cocktails.size())
        return QVariant();

    const Cocktail &cocktail = m_cocktails.at(index.row());

    if (role == Qt::DisplayRole) {
        const QString instructions = cocktail.instructions.isEmpty()
                                         ? QStringLiteral("не указано")
                                         : cocktail.instructions;
        const QString strengthText =
            (cocktail.kind == QStringLiteral("Блюдо"))
                ? QStringLiteral("Калорийность: %1 ккал").arg(cocktail.calories)
                : QStringLiteral("Крепость: %1%, объём: %2 мл")
                      .arg(cocktail.strength)
                      .arg(cocktail.volume);
        return QStringLiteral("%1 [%2] (%3)\n"
                              "Ингредиенты: %4\nПриготовление: %5\nИсточник: %6")
            .arg(cocktail.name)
            .arg(cocktail.kind)
            .arg(strengthText)
            .arg(cocktail.ingredients)
            .arg(instructions)
            .arg(cocktail.source);
    }
    if (role == Qt::EditRole) {
        return cocktail.name;
    }
    return QVariant();
}

bool CocktailModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (index.isValid() && role == Qt::EditRole) {
        m_cocktails[index.row()].name = value.toString();
        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
        return true;
    }
    return false;
}

Qt::ItemFlags CocktailModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    return QAbstractListModel::flags(index) | Qt::ItemIsEditable;
}

void CocktailModel::addCocktail(const Cocktail &cocktail)
{
    beginInsertRows(QModelIndex(), m_cocktails.size(), m_cocktails.size());
    m_cocktails.append(cocktail);
    endInsertRows();
}

void CocktailModel::removeCocktail(int row)
{
    if (row < 0 || row >= m_cocktails.size())
        return;

    beginRemoveRows(QModelIndex(), row, row);
    m_cocktails.removeAt(row);
    endRemoveRows();
}

void CocktailModel::setCocktails(const QList<Cocktail> &cocktails)
{
    beginResetModel();
    m_cocktails = cocktails;
    endResetModel();
}

Cocktail CocktailModel::cocktailAt(int row) const
{
    if (row < 0 || row >= m_cocktails.size())
        return {};
    return m_cocktails.at(row);
}
