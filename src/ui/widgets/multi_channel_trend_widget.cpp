#include "ui/widgets/multi_channel_trend_widget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

#include <algorithm>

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
    setMinimumSize(640, 360);
    setMouseTracking(true);
}

void MultiChannelTrendWidget::configureChannels(const QStringList &names, const QVector<QColor> &colors)
{
    const QVector<QVector<double>> oldSamples = samples_;

    names_ = names.isEmpty() ? QStringList({"CH1"}) : names;
    colors_.clear();
    const QVector<bool> oldVisibleStates = visibleStates_;
    visibleStates_.clear();
    samples_.resize(names_.size());

    for (int i = 0; i < names_.size(); ++i) {
        colors_.push_back(i < colors.size() ? colors.at(i) : fallbackColor(i));
        visibleStates_.push_back(i < oldVisibleStates.size() ? oldVisibleStates.at(i) : true);
        if (i < oldSamples.size()) {
            samples_[i] = oldSamples.at(i);
        }
    }

    hoverActive_ = false;
    hoverSampleIndex_ = -1;
    update();
}

void MultiChannelTrendWidget::appendSample(const QVector<double> &values)
{
    if (samples_.isEmpty()) {
        return;
    }

    // 采用固定长度滚动窗口缓存，始终展示“原始时间序列”而不是二次压缩结果。
    for (int i = 0; i < samples_.size(); ++i) {
        const double value = i < values.size() ? values.at(i) : 0.0;
        samples_[i].push_back(value);
        if (samples_[i].size() > maxSamples_) {
            samples_[i].remove(0, samples_[i].size() - maxSamples_);
        }
    }

    update();
}

void MultiChannelTrendWidget::clear()
{
    for (QVector<double> &series : samples_) {
        series.clear();
    }
    hoverActive_ = false;
    hoverSampleIndex_ = -1;
    update();
}

void MultiChannelTrendWidget::setChannelColor(int channel, const QColor &color)
{
    if (channel < 0 || channel >= colors_.size() || !color.isValid()) {
        return;
    }
    colors_[channel] = color;
    update();
}

QVector<QColor> MultiChannelTrendWidget::channelColors() const
{
    return colors_;
}

void MultiChannelTrendWidget::setChannelVisibility(const QVector<bool> &visibleStates)
{
    visibleStates_.clear();
    visibleStates_.reserve(samples_.size());
    for (int i = 0; i < samples_.size(); ++i) {
        visibleStates_.push_back(i < visibleStates.size() ? visibleStates.at(i) : true);
    }
    update();
}

QVector<QVector<double>> MultiChannelTrendWidget::samples() const
{
    return samples_;
}

void MultiChannelTrendWidget::setDisplayRange(double minValue, double maxValue)
{
    if (minValue >= maxValue) {
        return;
    }
    hasFixedRange_ = true;
    fixedMin_ = minValue;
    fixedMax_ = maxValue;
    update();
}

void MultiChannelTrendWidget::clearDisplayRange()
{
    hasFixedRange_ = false;
    update();
}

void MultiChannelTrendWidget::resetView()
{
    xZoom_ = 1.0;
    yZoom_ = 1.0;
    update();
}

QRectF MultiChannelTrendWidget::plotRect() const
{
    return rect().adjusted(58, 34, -18, -28);
}

int MultiChannelTrendWidget::latestSampleCount() const
{
    int count = 0;
    for (const QVector<double> &series : samples_) {
        count = qMax(count, series.size());
    }
    return count;
}

int MultiChannelTrendWidget::visibleSampleCount() const
{
    if (latestSampleCount() <= 0) {
        return 0;
    }

    // X 轴窗口大小只由缩放参数控制，不随样本总数自动压缩。
    return qBound(32, static_cast<int>(baseVisibleSamples_ / xZoom_), maxSamples_);
}

void MultiChannelTrendWidget::resolveVisibleRange(int *startIndex, int *endIndex) const
{
    const int count = latestSampleCount();
    if (count <= 0) {
        if (startIndex != nullptr) {
            *startIndex = 0;
        }
        if (endIndex != nullptr) {
            *endIndex = -1;
        }
        return;
    }

    const int visible = visibleSampleCount();
    const int end = count - 1;
    // 当样本不足一个窗口时，start 允许为负值，左侧留白，避免横轴被动压缩。
    const int start = end - visible + 1;

    if (startIndex != nullptr) {
        *startIndex = start;
    }
    if (endIndex != nullptr) {
        *endIndex = end;
    }
}

void MultiChannelTrendWidget::resolveValueRange(int startIndex, int endIndex, double *minValue, double *maxValue) const
{
    if (minValue == nullptr || maxValue == nullptr) {
        return;
    }

    if (hasFixedRange_) {
        *minValue = fixedMin_;
        *maxValue = fixedMax_;
    } else {
        bool hasValue = false;
        double localMin = 0.0;
        double localMax = 0.0;

        for (int ch = 0; ch < samples_.size(); ++ch) {
            if (ch < visibleStates_.size() && !visibleStates_.at(ch)) {
                continue;
            }
            const QVector<double> &series = samples_.at(ch);
            if (series.isEmpty()) {
                continue;
            }
            const int left = qBound(0, startIndex, series.size() - 1);
            const int right = qBound(0, endIndex, series.size() - 1);
            for (int i = left; i <= right; ++i) {
                const double v = series.at(i);
                if (!hasValue) {
                    localMin = v;
                    localMax = v;
                    hasValue = true;
                } else {
                    localMin = qMin(localMin, v);
                    localMax = qMax(localMax, v);
                }
            }
        }

        if (!hasValue) {
            localMin = -1.0;
            localMax = 1.0;
        }
        if (qFuzzyCompare(localMin, localMax)) {
            localMax = localMin + 1.0;
        }

        *minValue = localMin;
        *maxValue = localMax;
    }

    // yZoom_ > 1 时放大，<1 时缩小。
    const double center = (*minValue + *maxValue) * 0.5;
    const double halfRange = qMax(0.001, (*maxValue - *minValue) * 0.5 / yZoom_);
    *minValue = center - halfRange;
    *maxValue = center + halfRange;
}

bool MultiChannelTrendWidget::mapPositionToSampleIndex(const QPoint &pos, int *sampleIndex) const
{
    const QRectF plot = plotRect();
    if (!plot.contains(pos)) {
        return false;
    }

    int startIndex = 0;
    int endIndex = -1;
    resolveVisibleRange(&startIndex, &endIndex);
    if (endIndex < startIndex) {
        return false;
    }

    const int count = latestSampleCount();
    const int visible = endIndex - startIndex + 1;
    if (visible <= 1) {
        if (startIndex < 0 || startIndex >= count) {
            return false;
        }
        if (sampleIndex != nullptr) {
            *sampleIndex = startIndex;
        }
        return true;
    }

    const double ratio = qBound(0.0, (pos.x() - plot.left()) / qMax(1.0, plot.width()), 1.0);
    const int offset = qBound(0, static_cast<int>(qRound(ratio * (visible - 1))), visible - 1);
    const int resolved = startIndex + offset;
    if (resolved < 0 || resolved >= count) {
        return false;
    }
    if (sampleIndex != nullptr) {
        *sampleIndex = resolved;
    }
    return true;
}

QString MultiChannelTrendWidget::buildHoverText(int sampleIndex) const
{
    QStringList parts;
    parts.push_back(QString("样本=%1").arg(sampleIndex));

    for (int ch = 0; ch < samples_.size(); ++ch) {
        if (ch < visibleStates_.size() && !visibleStates_.at(ch)) {
            continue;
        }
        if (sampleIndex < 0 || sampleIndex >= samples_.at(ch).size()) {
            continue;
        }
        const QString name = ch < names_.size() ? names_.at(ch) : QString("CH%1").arg(ch + 1);
        parts.push_back(QString("%1=%2").arg(name).arg(samples_.at(ch).at(sampleIndex), 0, 'f', 3));
    }
    return parts.join("\n");
}

void MultiChannelTrendWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    const QRectF plot = plotRect();
    painter.fillRect(plot, QColor(18, 24, 28, 46));

    painter.setPen(QPen(QColor("#3A506B"), 1));
    for (int i = 0; i <= 5; ++i) {
        const qreal y = plot.top() + i * plot.height() / 5.0;
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
    }
    for (int i = 0; i <= 8; ++i) {
        const qreal x = plot.left() + i * plot.width() / 8.0;
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
    }

    int startIndex = 0;
    int endIndex = -1;
    resolveVisibleRange(&startIndex, &endIndex);
    if (endIndex < startIndex) {
        painter.setPen(palette().text().color());
        painter.drawText(plot, Qt::AlignCenter, "等待波形数据...");
        return;
    }

    double minV = -1.0;
    double maxV = 1.0;
    resolveValueRange(startIndex, endIndex, &minV, &maxV);

    const int visible = endIndex - startIndex + 1;
    for (int ch = 0; ch < samples_.size(); ++ch) {
        if (ch < visibleStates_.size() && !visibleStates_.at(ch)) {
            continue;
        }
        const QVector<double> &series = samples_.at(ch);
        if (series.isEmpty()) {
            continue;
        }

        QPainterPath path;
        bool hasPoint = false;
        for (int i = 0; i < visible; ++i) {
            const int sampleIndex = startIndex + i;
            if (sampleIndex < 0 || sampleIndex >= series.size()) {
                continue;
            }

            const double xRatio = visible == 1 ? 0.0 : static_cast<double>(i) / (visible - 1);
            const double yRatio = (series.at(sampleIndex) - minV) / (maxV - minV);
            const QPointF p(plot.left() + xRatio * plot.width(), plot.bottom() - yRatio * plot.height());
            if (!hasPoint) {
                path.moveTo(p);
                hasPoint = true;
            } else {
                path.lineTo(p);
            }
        }

        if (!hasPoint) {
            continue;
        }

        painter.setPen(QPen(ch < colors_.size() ? colors_.at(ch) : fallbackColor(ch), 1.8));
        painter.drawPath(path);
    }

    // 图例区域：显示通道颜色与名称。
    qreal legendX = plot.left();
    qreal legendY = 10.0;
    for (int ch = 0; ch < names_.size(); ++ch) {
        if (ch < visibleStates_.size() && !visibleStates_.at(ch)) {
            continue;
        }
        const QColor color = ch < colors_.size() ? colors_.at(ch) : fallbackColor(ch);
        const QRectF colorRect(legendX, legendY, 12, 12);
        painter.fillRect(colorRect, color);
        painter.setPen(palette().text().color());
        const QString label = QString(" %1").arg(names_.at(ch));
        painter.drawText(QRectF(legendX + 14, legendY - 2, 130, 16), Qt::AlignLeft | Qt::AlignVCenter, label);
        legendX += 120;
        if (legendX > plot.right() - 120) {
            legendX = plot.left();
            legendY += 16;
        }
    }

    painter.setPen(palette().text().color());
    painter.drawText(QRectF(4, plot.top() - 16, 80, 14), Qt::AlignLeft | Qt::AlignVCenter, QString::number(maxV, 'f', 3));
    painter.drawText(QRectF(4, plot.bottom() + 2, 80, 14), Qt::AlignLeft | Qt::AlignVCenter, QString::number(minV, 'f', 3));
    painter.drawText(QRectF(plot.right() - 230, plot.bottom() + 2, 230, 14), Qt::AlignRight | Qt::AlignVCenter,
                     QString("X缩放=%1x  Y缩放=%2x").arg(xZoom_, 0, 'f', 2).arg(yZoom_, 0, 'f', 2));

    if (hoverActive_ && hoverSampleIndex_ >= startIndex && hoverSampleIndex_ <= endIndex) {
        const int offset = hoverSampleIndex_ - startIndex;
        const qreal x = visible == 1 ? plot.left() : plot.left() + static_cast<double>(offset) / (visible - 1) * plot.width();

        painter.setPen(QPen(QColor("#FFD166"), 1, Qt::DashLine));
        painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));

        for (int ch = 0; ch < samples_.size(); ++ch) {
            if (ch < visibleStates_.size() && !visibleStates_.at(ch)) {
                continue;
            }
            if (hoverSampleIndex_ < 0 || hoverSampleIndex_ >= samples_.at(ch).size()) {
                continue;
            }
            const double yRatio = (samples_.at(ch).at(hoverSampleIndex_) - minV) / (maxV - minV);
            const QPointF p(x, plot.bottom() - yRatio * plot.height());
            const QColor c = ch < colors_.size() ? colors_.at(ch) : fallbackColor(ch);
            painter.setPen(QPen(c, 1));
            painter.setBrush(c);
            painter.drawEllipse(p, 3.2, 3.2);
        }

        const QString hoverText = buildHoverText(hoverSampleIndex_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(12, 16, 20, 220));
        const QRectF infoRect(plot.right() - 260, plot.top() + 8, 250, 92);
        painter.drawRoundedRect(infoRect, 6, 6);
        painter.setPen(QColor("#E0FBFC"));
        painter.drawText(infoRect.adjusted(8, 6, -8, -6), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, hoverText);
    }
}

void MultiChannelTrendWidget::mouseMoveEvent(QMouseEvent *event)
{
    int sampleIndex = -1;
    if (mapPositionToSampleIndex(event->pos(), &sampleIndex)) {
        if (hoverActive_ && hoverSampleIndex_ == sampleIndex) {
            return;
        }
        hoverActive_ = true;
        hoverSampleIndex_ = sampleIndex;
    } else {
        if (!hoverActive_ && hoverSampleIndex_ < 0) {
            return;
        }
        hoverActive_ = false;
        hoverSampleIndex_ = -1;
    }
    update();
}

void MultiChannelTrendWidget::leaveEvent(QEvent *event)
{
    Q_UNUSED(event)
    if (!hoverActive_ && hoverSampleIndex_ < 0) {
        return;
    }
    hoverActive_ = false;
    hoverSampleIndex_ = -1;
    update();
}

void MultiChannelTrendWidget::wheelEvent(QWheelEvent *event)
{
    const QRectF plot = plotRect();
    if (!plot.contains(event->position())) {
        QWidget::wheelEvent(event);
        return;
    }

    const double factor = event->angleDelta().y() > 0 ? 1.15 : (1.0 / 1.15);
    if (event->modifiers().testFlag(Qt::ControlModifier)) {
        yZoom_ = qBound(0.25, yZoom_ * factor, 12.0);
    } else {
        xZoom_ = qBound(0.25, xZoom_ * factor, 12.0);
    }

    // 交互约定：滚轮缩放 X 轴，Ctrl+滚轮缩放 Y 轴。
    update();
    event->accept();
}
