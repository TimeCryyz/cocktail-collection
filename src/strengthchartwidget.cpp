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
    m_cocktails = cocktails;
    if (m_selected >= m_cocktails.size())
        m_selected = -1;
    update();
}

void StrengthChartWidget::toggleColorMode()
{
    m_useGradient = !m_useGradient;
    update();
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

    int strength = qBound(0, m_cocktails.at(index).strength, 100);
    const int barHeight = (strength * maxBarHeight) / 100;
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

    painter.fillRect(rect(), QColor("#f4f4f4"));

    QPen border(Qt::black);
    border.setWidth(2);
    painter.setPen(border);
    painter.drawRect(rect().adjusted(0, 0, -1, -1));

    if (m_cocktails.isEmpty()) {
        painter.setPen(QColor("#7f8c8d"));
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Добавьте коктейль"));
        return;
    }

    const int padding = 30;
    const int labelHeight = 25;
    const int availableWidth = width() - padding * 2;
    const int barWidth = qMax(1, availableWidth / m_cocktails.size());
    const int maxBarHeight = height() - padding * 2 - labelHeight;

    painter.setPen(QPen(QColor("#e0e0e0"), 1, Qt::DashLine));
    for (int i = 1; i <= 4; ++i) {
        const int y = height() - padding - labelHeight - (maxBarHeight * i / 4);
        painter.drawLine(padding, y, width() - padding, y);

        painter.setPen(Qt::darkGray);
        painter.drawText(5, y + 5, QString::number(i * 25) + QStringLiteral("%"));
        painter.setPen(QPen(QColor("#e0e0e0"), 1, Qt::DashLine));
    }

    for (int i = 0; i < m_cocktails.size(); ++i) {
        const Cocktail &cocktail = m_cocktails.at(i);
        const int strength = qBound(0, cocktail.strength, 100);
        const int barHeight = (strength * maxBarHeight) / 100;
        const int x = padding + i * barWidth + barWidth / 4;
        const int y = height() - padding - labelHeight - barHeight;
        const int w = barWidth / 2;

        QColor barColor;
        if (m_useGradient) {
            barColor = QColor("#3498db");
        } else if (strength < 20) {
            barColor = QColor("#2ecc71");
        } else if (strength < 40) {
            barColor = QColor("#f1c40f");
        } else {
            barColor = QColor("#e74c3c");
        }

        if (m_hover == i)
            barColor = barColor.lighter(115);

        painter.setBrush(barColor);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(QRect(x, y, w, barHeight), 3, 3);

        if (m_selected == i) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor("#2c3e50"), 2));
            painter.drawRoundedRect(QRect(x - 3, y - 3, w + 6, barHeight + 6), 5, 5);
        }

        painter.setPen(Qt::black);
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
            QToolTip::showText(event->globalPosition().toPoint(),
                               QStringLiteral("%1\nКрепость: %2%\nОбъём: %3 мл")
                                   .arg(cocktail.name)
                                   .arg(cocktail.strength)
                                   .arg(cocktail.volume),
                               this);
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
