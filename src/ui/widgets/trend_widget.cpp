#include "ui/widgets/trend_widget.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

TrendWidget::TrendWidget(const QString &title, QWidget *parent)
    : QWidget(parent), title_(title)
{
    setMinimumSize(240, 150);
}

void TrendWidget::appendValue(double value)
{
    values_.push_back(value);
    if (values_.size() > maxSamples_) {
        values_.remove(0, values_.size() - maxSamples_);
    }
    update();
}

void TrendWidget::clear()
{
    values_.clear();
    update();
}

void TrendWidget::setTitle(const QString &title)
{
    title_ = title;
    update();
}

void TrendWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRect plot = rect().adjusted(10, 24, -10, -10);
    painter.fillRect(plot, QColor(18, 24, 28, 40));

    painter.setPen(QPen(QColor("#3A506B"), 1));
    for (int i = 0; i < 5; ++i) {
        const int y = plot.top() + i * plot.height() / 4;
        painter.drawLine(plot.left(), y, plot.right(), y);
    }

    if (values_.size() >= 2) {
        auto [minIt, maxIt] = std::minmax_element(values_.begin(), values_.end());
        double minV = *minIt;
        double maxV = *maxIt;
        if (qFuzzyCompare(minV, maxV)) {
            maxV = minV + 1.0;
        }

        QPainterPath path;
        for (int i = 0; i < values_.size(); ++i) {
            const double xRatio = static_cast<double>(i) / (values_.size() - 1);
            const double yRatio = (values_[i] - minV) / (maxV - minV);
            const QPointF p(plot.left() + xRatio * plot.width(), plot.bottom() - yRatio * plot.height());
            if (i == 0) {
                path.moveTo(p);
            } else {
                path.lineTo(p);
            }
        }
        painter.setPen(QPen(QColor("#00A896"), 2));
        painter.drawPath(path);
    }

    painter.setPen(palette().text().color());
    painter.drawText(QRectF(0, 0, width(), 20), Qt::AlignCenter, title_);
}
