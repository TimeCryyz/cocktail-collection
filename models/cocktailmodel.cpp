#include "cocktailmodel.h"

CocktailModel::CocktailModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_cocktails.append({-1, QStringLiteral("Мохито"),
                        QStringLiteral("Ром, мята, лайм, содовая"), 15, 250});
    m_cocktails.append({-1, QStringLiteral("Маргарита"),
                        QStringLiteral("Текила, ликер, сок лайма"), 25, 150});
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
        return QStringLiteral("%1 (Крепость: %2%, объём: %3 мл)\nИнгредиенты: %4")
            .arg(cocktail.name)
            .arg(cocktail.strength)
            .arg(cocktail.volume)
            .arg(cocktail.ingredients);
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
