#pragma once

#include <QColor>
#include <QDialog>
#include <QPair>
#include <QStringList>
#include <QVector>

class MultiChannelTrendWidget;
class QPushButton;
class TrendWidget;
class QVBoxLayout;
class QTabWidget;

class WaveformWindow : public QDialog {
    Q_OBJECT

public:
    explicit WaveformWindow(QWidget *parent = nullptr);

    void appendSample(double speedRpm, double positionDeg, double currentA);
    void appendSamples(const QVector<double> &values);
    void configureChannels(const QStringList &names, const QVector<QColor> &colors = {});
    void setChannelRanges(const QVector<QPair<double, double>> &ranges);

private slots:
    void onClearClicked();

private:
    QTabWidget *tabs_{nullptr};
    MultiChannelTrendWidget *overviewTrend_{nullptr};
    QWidget *channelPage_{nullptr};
    QVBoxLayout *channelLayout_{nullptr};
    QVector<TrendWidget *> trends_{};
    QPushButton *clearButton_{nullptr};
};
