#pragma once

#include <QColor>
#include <QVector>
#include <QWidget>

class MultiChannelTrendWidget : public QWidget {
    Q_OBJECT

public:
    explicit MultiChannelTrendWidget(QWidget *parent = nullptr);

    void configureChannels(const QStringList &names, const QVector<QColor> &colors);
    void appendSample(const QVector<double> &values);
    void clear();
    void setRangeExpandOnly(bool enabled);
    void setDisplayRange(double minValue, double maxValue);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QStringList names_{};
    QVector<QColor> colors_{};
    QVector<QVector<double>> samples_{};
    int maxSamples_{600};
    bool hasDisplayRange_{false};
    double displayMin_{0.0};
    double displayMax_{1.0};
    bool rangeExpandOnly_{true};
};
