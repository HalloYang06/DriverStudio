#include "ui/waveform_window.h"

#include <QPushButton>
#include <QVBoxLayout>

#include "ui/widgets/trend_widget.h"

WaveformWindow::WaveformWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("波形查看");
    resize(980, 620);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    speedTrend_ = new TrendWidget("Speed RPM", this);
    positionTrend_ = new TrendWidget("Position Deg", this);
    currentTrend_ = new TrendWidget("Current A", this);
    clearButton_ = new QPushButton("清空波形", this);

    layout->addWidget(speedTrend_, 1);
    layout->addWidget(positionTrend_, 1);
    layout->addWidget(currentTrend_, 1);
    layout->addWidget(clearButton_);

    connect(clearButton_, &QPushButton::clicked, this, &WaveformWindow::onClearClicked);
}

void WaveformWindow::appendSample(double speedRpm, double positionDeg, double currentA)
{
    speedTrend_->appendValue(speedRpm);
    positionTrend_->appendValue(positionDeg);
    currentTrend_->appendValue(currentA);
}

void WaveformWindow::onClearClicked()
{
    speedTrend_->clear();
    positionTrend_->clear();
    currentTrend_->clear();
}
