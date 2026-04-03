#include "ui/widgets/multi_channel_trend_widget.h"

#include <QPainter>
#include <QPainterPath>

namespace {

QColor fallbackColor(int index)
{
    static const QVector<QColor> palette = {
        QColor("#00A6FB"),
        QColor("#7AE582"),
        QColor("#FFB30F"),
        QColor("#F6511D"),
        QColor("#A23B72"),
        QColor("#3B60E4"),
        QColor("#17C3B2"),
        QColor("#FF7F11"),
        QColor("#A1C181"),
        QColor("#845EC2"),
        QColor("#2EC4B6"),
        QColor("#E71D36"),
    };
    return palette.at(index % palette.size());
}

} // namespace

MultiChannelTrendWidget::MultiChannelTrendWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(320, 220);
}

void MultiChannelTrendWidget::configureChannels(const QStringList &names, const QVector<QColor> &colors)
{
    names_ = names;
    colors_.clear();
    samples_.clear();
    samples_.resize(names_.size());

    for (int i = 0; i < names_.size(); ++i) {
        colors_.push_back(i < colors.size() ? colors.at(i) : fallbackColor(i));
    }

    hasDisplayRange_ = false;
    displayMin_ = 0.0;
    displayMax_ = 1.0;
    update();
}

void MultiChannelTrendWidget::appendSample(const QVector<double> &values)
{
    if (samples_.isEmpty()) {
        return;
    }

    for (int i = 0; i < samples_.size(); ++i) {
        const double value = i < values.size() ? values.at(i) : 0.0;
        samples_[i].push_back(value);
        if (samples_[i].size() > maxSamples_) {
            samples_[i].remove(0, samples_[i].size() - maxSamples_);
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
        }
    }
    update();
}

void MultiChannelTrendWidget::clear()
{
    for (QVector<double> &series : samples_) {
        series.clear();
    }
    hasDisplayRange_ = false;
    displayMin_ = 0.0;
    displayMax_ = 1.0;
    update();
}

void MultiChannelTrendWidget::setRangeExpandOnly(bool enabled)
{
    rangeExpandOnly_ = enabled;
}

void MultiChannelTrendWidget::setDisplayRange(double minValue, double maxValue)
{
    if (minValue >= maxValue) {
        return;
    }
    displayMin_ = minValue;
    displayMax_ = maxValue;
    hasDisplayRange_ = true;
    update();
}

void MultiChannelTrendWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRect plot = rect().adjusted(12, 12, -12, -12);
    painter.fillRect(plot, QColor(18, 24, 28, 40));

    painter.setPen(QPen(QColor("#3A506B"), 1));
    for (int i = 0; i < 5; ++i) {
        const int y = plot.top() + i * plot.height() / 4;
        painter.drawLine(plot.left(), y, plot.right(), y);
    }

    double minV = displayMin_;
    double maxV = displayMax_;
    if (!hasDisplayRange_) {
        minV = -1.0;
        maxV = 1.0;
    }

    if (qFuzzyCompare(minV, maxV)) {
        maxV = minV + 1.0;
    }

    for (int ch = 0; ch < samples_.size(); ++ch) {
        const QVector<double> &series = samples_.at(ch);
        if (series.isEmpty()) {
            continue;
        }

        if (series.size() == 1) {
            const double yRatio = (series.first() - minV) / (maxV - minV);
            const QPointF p(plot.left(), plot.bottom() - yRatio * plot.height());
            painter.setPen(Qt::NoPen);
            painter.setBrush(colors_.at(ch));
            painter.drawEllipse(p, 3.0, 3.0);
            continue;
        }

        QPainterPath path;
        for (int i = 0; i < series.size(); ++i) {
            const double xRatio = static_cast<double>(i) / (series.size() - 1);
            const double yRatio = (series.at(i) - minV) / (maxV - minV);
            const QPointF p(plot.left() + xRatio * plot.width(), plot.bottom() - yRatio * plot.height());
            if (i == 0) {
                path.moveTo(p);
            } else {
                path.lineTo(p);
            }
        }
        painter.setPen(QPen(colors_.at(ch), 2));
        painter.drawPath(path);
    }
}
