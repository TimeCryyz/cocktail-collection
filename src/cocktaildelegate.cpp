#include "cocktaildelegate.h"
#include <QPainter>
#include <QLineEdit>

CocktailDelegate::CocktailDelegate(QObject *parent) : QStyledItemDelegate(parent) {}

void CocktailDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    painter->save();

    QRect markerRect = opt.rect;
    markerRect.setWidth(6);
    markerRect.setHeight(opt.rect.height() - 10);
    markerRect.moveTop(opt.rect.top() + 5);
    markerRect.moveLeft(opt.rect.left() + 5);

    painter->fillRect(markerRect, QColor("#3498db"));

    painter->restore();

    opt.rect.adjust(20, 0, 0, 0);

    QStyledItemDelegate::paint(painter, opt, index);
}

QWidget *CocktailDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const
{
    return new QLineEdit(parent);
}

void CocktailDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    if (auto *le = qobject_cast<QLineEdit*>(editor)) {
        le->setText(index.data(Qt::EditRole).toString());
    }
}

void CocktailDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    if (auto *le = qobject_cast<QLineEdit*>(editor)) {
        model->setData(index, le->text(), Qt::EditRole);
    }
}

void CocktailDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &) const
{
    QRect rect = option.rect;
    rect.adjust(20, 0, 0, 0);
    editor->setGeometry(rect);
}