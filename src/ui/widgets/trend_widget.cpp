#include "ui/widgets/trend_widget.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

TrendWidget::TrendWidget(const QString &title, QWidget *parent)
    : QWidget(parent), title_(title)
{
    setMinimumSize(240, 150);
    maxSamples_ = 600;
}

void TrendWidget::appendValue(double value)
{
    values_.push_back(value);
    if (values_.size() > maxSamples_) {
        values_.remove(0, values_.size() - maxSamples_);
    }

    if (!hasDisplayRange_) {
        displayMin_ = value;
        displayMax_ = value + 1.0;
        hasDisplayRange_ = true;
    } else if (rangeExpandOnly_) {
        if (value < displayMin_) {
            displayMin_ = value;
        }
        if (value > displayMax_) {
            displayMax_ = value;
        }
        if (qFuzzyCompare(displayMin_, displayMax_)) {
            displayMax_ = displayMin_ + 1.0;
        }
    } else if (!values_.isEmpty()) {
        const auto [minIt, maxIt] = std::minmax_element(values_.begin(), values_.end());
        displayMin_ = *minIt;
        displayMax_ = *maxIt;
        hasDisplayRange_ = true;
        if (qFuzzyCompare(displayMin_, displayMax_)) {
            displayMax_ = displayMin_ + 1.0;
        }
    }
    update();
}

void TrendWidget::clear()
{
    values_.clear();
    hasDisplayRange_ = false;
    displayMin_ = 0.0;
    displayMax_ = 1.0;
    update();
}

void TrendWidget::setTitle(const QString &title)
{
    title_ = title;
    update();
}

void TrendWidget::setLineColor(const QColor &color)
{
    if (!color.isValid()) {
        return;
    }
    lineColor_ = color;
    update();
}

void TrendWidget::setDisplayRange(double minValue, double maxValue)
{
    if (minValue >= maxValue) {
        return;
    }
    displayMin_ = minValue;
    displayMax_ = maxValue;
    hasDisplayRange_ = true;
    update();
}

void TrendWidget::setRangeExpandOnly(bool enabled)
{
    rangeExpandOnly_ = enabled;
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

    if (!values_.isEmpty()) {
        double minV = displayMin_;
        double maxV = displayMax_;
        if (!hasDisplayRange_) {
            auto [minIt, maxIt] = std::minmax_element(values_.begin(), values_.end());
            minV = *minIt;
            maxV = *maxIt;
            if (qFuzzyCompare(minV, maxV)) {
                maxV = minV + 1.0;
            }
        }

        if (values_.size() == 1) {
            const double yRatio = (values_.first() - minV) / (maxV - minV);
            const QPointF p(plot.left(), plot.bottom() - yRatio * plot.height());
            painter.setPen(Qt::NoPen);
            painter.setBrush(lineColor_);
            painter.drawEllipse(p, 3.0, 3.0);
        } else {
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
            painter.setPen(QPen(lineColor_, 2));
            painter.drawPath(path);
        }
    }

    painter.setPen(palette().text().color());
    painter.drawText(QRectF(0, 0, width(), 20), Qt::AlignCenter, title_);
}
