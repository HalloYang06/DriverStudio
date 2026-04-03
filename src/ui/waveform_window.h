#pragma once

#include <QColor>
#include <QDialog>
#include <QStringList>
#include <QVector>

class MultiChannelTrendWidget;
class QPushButton;

class WaveformWindow : public QDialog {
    Q_OBJECT

public:
    explicit WaveformWindow(QWidget *parent = nullptr);

    void appendSample(double speedRpm, double positionDeg, double currentA);
    void appendSamples(const QVector<double> &values);
    void configureChannels(const QStringList &names, const QVector<QColor> &colors = {});

private slots:
    void onClearClicked();
    void onResetViewClicked();

private:
    MultiChannelTrendWidget *trend_{nullptr};
    QPushButton *clearButton_{nullptr};
    QPushButton *resetViewButton_{nullptr};
};
