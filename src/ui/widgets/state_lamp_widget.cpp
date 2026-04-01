#include "ui/widgets/state_lamp_widget.h"

#include <QPainter>

StateLampWidget::StateLampWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(44, 44);
}

void StateLampWidget::setActive(bool active)
{
    if (active_ == active) {
        return;
    }
    active_ = active;
    update();
}

bool StateLampWidget::isActive() const
{
    return active_;
}

void StateLampWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QColor color = active_ ? QColor("#00A896") : QColor("#D00000");
    painter.setPen(QPen(color.darker(130), 2));
    painter.setBrush(color);
    painter.drawEllipse(rect().adjusted(6, 6, -6, -6));
}
