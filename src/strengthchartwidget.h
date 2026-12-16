#ifndef STRENGTHCHARTWIDGET_H
#define STRENGTHCHARTWIDGET_H

#include <QColor>
#include <QList>
#include <QWidget>

#include "models/cocktailmodel.h"

class QMouseEvent;
class QPaintEvent;

class StrengthChartWidget : public QWidget
{
    Q_OBJECT
public:
    enum Mode { Strength, Calories };

    explicit StrengthChartWidget(QWidget *parent = nullptr);

    void setData(const QList<Cocktail> &cocktails);
    void setMode(Mode mode);
    Mode mode() const { return m_mode; }
    QList<Cocktail> displayedCocktails() const { return m_cocktails; }

    int selectedIndex() const { return m_selected; }
    void setSelectedIndex(int index);

signals:
    void barClicked(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    int barIndexAt(const QPoint &pos) const;
    QRect barRect(int index) const;
    int valueAt(int index) const;
    void rebuild();

    QList<Cocktail> m_allCocktails;
    QList<Cocktail> m_cocktails;
    Mode m_mode = Strength;
    int m_maxValue = 100;
    int m_selected = -1;
    int m_hover = -1;
};

#endif // STRENGTHCHARTWIDGET_H
