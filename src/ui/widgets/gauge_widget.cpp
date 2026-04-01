#include "ui/widgets/gauge_widget.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

GaugeWidget::GaugeWidget(const QString &title, double minValue, double maxValue, QWidget *parent)
    : QWidget(parent), title_(title), minValue_(minValue), maxValue_(maxValue), value_(minValue)
{
    setMinimumSize(180, 140);
}

void GaugeWidget::setValue(double value)
{
    value_ = std::clamp(value, minValue_, maxValue_);
    update();
}

double GaugeWidget::value() const
{
    return value_;
}

void GaugeWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect().adjusted(12, 18, -12, -12);
    const QPointF c = r.center();
    const double radius = std::min(r.width(), r.height()) * 0.42;

    painter.setPen(QPen(QColor("#3A506B"), 10));
    painter.drawArc(QRectF(c.x() - radius, c.y() - radius, radius * 2, radius * 2), 225 * 16, -270 * 16);

    const double ratio = (value_ - minValue_) / (maxValue_ - minValue_);
    const double angleDeg = 225.0 - 270.0 * ratio;
    const double rad = angleDeg * M_PI / 180.0;

    painter.setPen(QPen(QColor("#00A896"), 10));
    painter.drawArc(QRectF(c.x() - radius, c.y() - radius, radius * 2, radius * 2), 225 * 16, static_cast<int>(-270 * ratio * 16));

    const QPointF needleEnd(c.x() + std::cos(rad) * radius * 0.8, c.y() - std::sin(rad) * radius * 0.8);
    painter.setPen(QPen(QColor("#D00000"), 3));
    painter.drawLine(c, needleEnd);

    painter.setBrush(QColor("#D00000"));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(c, 4, 4);

    painter.setPen(palette().text().color());
    painter.drawText(QRectF(0, 0, width(), 20), Qt::AlignCenter, title_);
    painter.drawText(QRectF(0, height() - 36, width(), 28), Qt::AlignCenter,
                     QString("%1").arg(value_, 0, 'f', 1));
}
