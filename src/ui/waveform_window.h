#pragma once

#include <QDialog>
#include <QStringList>
#include <QVector>

class QPushButton;
class TrendWidget;

class WaveformWindow : public QDialog {
    Q_OBJECT

public:
    explicit WaveformWindow(QWidget *parent = nullptr);

    void appendSample(double speedRpm, double positionDeg, double currentA);
    void appendSamples(const QVector<double> &values);
    void configureChannels(const QStringList &names);

private slots:
    void onClearClicked();

private:
    QVector<TrendWidget *> trends_{};
    QPushButton *clearButton_{nullptr};
};
