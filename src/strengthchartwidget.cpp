#include "strengthchartwidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QToolTip>

StrengthChartWidget::StrengthChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(200);
    setMouseTracking(true);
}

void StrengthChartWidget::setData(const QList<Cocktail> &cocktails)
{
    m_allCocktails = cocktails;
    rebuild();
}

void StrengthChartWidget::setMode(Mode mode)
{
    if (m_mode == mode)
        return;
    m_mode = mode;
    rebuild();
}

void StrengthChartWidget::rebuild()
{
    m_cocktails.clear();
    const QString wantedKind = (m_mode == Mode::Calories)
                                   ? QStringLiteral("Блюдо")
                                   : QStringLiteral("Коктейль");
    for (const Cocktail &cocktail : m_allCocktails) {
        if (cocktail.kind == wantedKind)
            m_cocktails.append(cocktail);
    }

    if (m_mode == Mode::Calories) {
        int maxCalories = 0;
        for (const Cocktail &cocktail : m_cocktails)
            maxCalories = qMax(maxCalories, cocktail.calories);
        m_maxValue = qMax(1000, ((maxCalories + 99) / 100) * 100);
    } else {
        m_maxValue = 100;
    }

    if (m_selected >= m_cocktails.size())
        m_selected = -1;
    if (m_hover >= m_cocktails.size())
        m_hover = -1;
    update();
}

int StrengthChartWidget::valueAt(int index) const
{
    if (index < 0 || index >= m_cocktails.size())
        return 0;
    const Cocktail &cocktail = m_cocktails.at(index);
    return qBound(0, m_mode == Mode::Calories ? cocktail.calories : cocktail.strength,
                  m_maxValue);
}

void StrengthChartWidget::setSelectedIndex(int index)
{
    if (index < 0 || index >= m_cocktails.size())
        index = -1;
    if (m_selected == index)
        return;
    m_selected = index;
    update();
}

QRect StrengthChartWidget::barRect(int index) const
{
    if (index < 0 || index >= m_cocktails.size() || m_cocktails.isEmpty())
        return {};

    const int padding = 30;
    const int labelHeight = 25;
    const int availableWidth = qMax(1, width() - padding * 2);
    const int barWidth = qMax(1, availableWidth / m_cocktails.size());
    const int maxBarHeight = qMax(1, height() - padding * 2 - labelHeight);

    int value = valueAt(index);
    const int barHeight = (value * maxBarHeight) / qMax(1, m_maxValue);
    const int x = padding + index * barWidth + barWidth / 4;
    const int y = height() - padding - labelHeight - barHeight;
    return QRect(x, y, qMax(1, barWidth / 2), barHeight);
}

int StrengthChartWidget::barIndexAt(const QPoint &pos) const
{
    if (m_cocktails.isEmpty())
        return -1;

    const int padding = 30;
    const int labelHeight = 25;
    const int availableWidth = qMax(1, width() - padding * 2);
    const int barWidth = qMax(1, availableWidth / m_cocktails.size());
    const QRect plot(padding, padding, availableWidth,
                     qMax(1, height() - padding * 2 - labelHeight));

    if (!plot.contains(pos))
        return -1;

    const int index = (pos.x() - padding) / barWidth;
    return (index >= 0 && index < m_cocktails.size()) ? index : -1;
}

void StrengthChartWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(rect(), QColor("#F8FAFC"));

    QPen border(QColor("#D0D7DE"));
    border.setWidth(1);
    painter.setPen(border);
    painter.drawRect(rect().adjusted(0, 0, -1, -1));

    if (m_cocktails.isEmpty()) {
        painter.setPen(QColor("#667085"));
        painter.drawText(rect(), Qt::AlignCenter,
                         m_mode == Mode::Calories ? QStringLiteral("Добавьте блюдо")
                                                  : QStringLiteral("Добавьте коктейль"));
        return;
    }

    const int padding = 30;
    const int labelHeight = 25;
    const int availableWidth = width() - padding * 2;
    const int barWidth = qMax(1, availableWidth / m_cocktails.size());
    const int maxBarHeight = height() - padding * 2 - labelHeight;
    const QString unit = (m_mode == Mode::Calories) ? QStringLiteral(" ккал")
                                                    : QStringLiteral("%");

    painter.setPen(QPen(QColor("#E3E8EF"), 1, Qt::DashLine));
    for (int i = 1; i <= 4; ++i) {
        const int y = height() - padding - labelHeight - (maxBarHeight * i / 4);
        painter.drawLine(padding, y, width() - padding, y);

        painter.setPen(QColor("#667085"));
        painter.drawText(5, y + 5, QString::number(i * m_maxValue / 4) + unit);
        painter.setPen(QPen(QColor("#E3E8EF"), 1, Qt::DashLine));
    }

    for (int i = 0; i < m_cocktails.size(); ++i) {
        const Cocktail &cocktail = m_cocktails.at(i);
        const int value = valueAt(i);
        const int barHeight = (value * maxBarHeight) / qMax(1, m_maxValue);
        const int x = padding + i * barWidth + barWidth / 4;
        const int y = height() - padding - labelHeight - barHeight;
        const int w = barWidth / 2;

        QColor barColor;
        if (m_mode == Mode::Calories) {
            barColor = (value < m_maxValue / 2) ? QColor("#6FCF97") : QColor("#9B51E0");
        } else if (value < 20) {
            barColor = QColor("#56CCF2");
        } else if (value < 40) {
            barColor = QColor("#F2C94C");
        } else {
            barColor = QColor("#EB5757");
        }

        if (m_hover == i)
            barColor = barColor.lighter(112);

        painter.setBrush(barColor);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(QRect(x, y, w, barHeight), 4, 4);

        if (m_selected == i) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor("#1D4ED8"), 2));
            painter.drawRoundedRect(QRect(x - 3, y - 3, w + 6, barHeight + 6), 6, 6);
        }

        painter.setPen(QColor("#344054"));
        painter.drawText(QRect(x - 15, height() - labelHeight + 5, w + 30, labelHeight),
                         Qt::AlignCenter, cocktail.name);
    }
}

void StrengthChartWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    const int index = barIndexAt(event->position().toPoint());
    if (index < 0)
        return;

    m_selected = index;
    update();
    emit barClicked(index);
}

void StrengthChartWidget::mouseMoveEvent(QMouseEvent *event)
{
    const int index = barIndexAt(event->position().toPoint());
    if (index != m_hover) {
        m_hover = index;
        setCursor(index >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        if (index >= 0) {
            const Cocktail &cocktail = m_cocktails.at(index);
            const QString text = (m_mode == Mode::Calories)
                                     ? QStringLiteral("%1\nКалорийность: %2 ккал")
                                           .arg(cocktail.name)
                                           .arg(cocktail.calories)
                                     : QStringLiteral("%1\nКрепость: %2%\nОбъём: %3 мл")
                                           .arg(cocktail.name)
                                           .arg(cocktail.strength)
                                           .arg(cocktail.volume);
            QToolTip::showText(event->globalPosition().toPoint(), text, this);
        } else {
            QToolTip::hideText();
        }
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void StrengthChartWidget::leaveEvent(QEvent *event)
{
    if (m_hover != -1) {
        m_hover = -1;
        setCursor(Qt::ArrowCursor);
        QToolTip::hideText();
        update();
    }
    QWidget::leaveEvent(event);
}
