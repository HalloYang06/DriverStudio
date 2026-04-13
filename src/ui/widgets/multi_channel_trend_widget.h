#pragma once

#include <QColor>
#include <QPoint>
#include <QRectF>
#include <QStringList>
#include <QVector>
#include <QWidget>

class MultiChannelTrendWidget : public QWidget {
    Q_OBJECT

public:
    explicit MultiChannelTrendWidget(QWidget *parent = nullptr);

    void configureChannels(const QStringList &names, const QVector<QColor> &colors);
    void appendSample(const QVector<double> &values);
    void clear();

    void setChannelColor(int channel, const QColor &color);
    QVector<QColor> channelColors() const;
    void setChannelVisibility(const QVector<bool> &visibleStates);
    QVector<QVector<double>> samples() const;

    void setDisplayRange(double minValue, double maxValue);
    void clearDisplayRange();
    void resetView();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QRectF plotRect() const;
    int latestSampleCount() const;
    int visibleSampleCount() const;
    void resolveVisibleRange(int *startIndex, int *endIndex) const;
    void resolveValueRange(int startIndex, int endIndex, double *minValue, double *maxValue) const;
    bool mapPositionToSampleIndex(const QPoint &pos, int *sampleIndex) const;
    QString buildHoverText(int sampleIndex) const;

    QStringList names_{};
    QVector<QColor> colors_{};
    QVector<bool> visibleStates_{};
    QVector<QVector<double>> samples_{};

    int maxSamples_{8000};
    int baseVisibleSamples_{600};
    double xZoom_{1.0};
    double yZoom_{1.0};

    bool hasFixedRange_{false};
    double fixedMin_{0.0};
    double fixedMax_{1.0};

    bool hoverActive_{false};
    int hoverSampleIndex_{-1};
};
