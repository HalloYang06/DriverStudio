#pragma once

#include <QDialog>

class QPushButton;
class TrendWidget;

class WaveformWindow : public QDialog {
    Q_OBJECT

public:
    explicit WaveformWindow(QWidget *parent = nullptr);

    void appendSample(double speedRpm, double positionDeg, double currentA);

private slots:
    void onClearClicked();

private:
    TrendWidget *speedTrend_{nullptr};
    TrendWidget *positionTrend_{nullptr};
    TrendWidget *currentTrend_{nullptr};
    QPushButton *clearButton_{nullptr};
};
