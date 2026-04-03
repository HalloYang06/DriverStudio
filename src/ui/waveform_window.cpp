#include "ui/waveform_window.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/widgets/multi_channel_trend_widget.h"

WaveformWindow::WaveformWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("波形监视");
    resize(1180, 760);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto *hint = new QLabel("同一坐标轴叠加显示全部通道。滚轮缩放X轴，Ctrl+滚轮缩放Y轴，鼠标悬停可查看样本值。", this);
    hint->setWordWrap(true);
    layout->addWidget(hint);

    trend_ = new MultiChannelTrendWidget(this);
    layout->addWidget(trend_, 1);

    auto *buttons = new QHBoxLayout();
    clearButton_ = new QPushButton("清空波形", this);
    resetViewButton_ = new QPushButton("重置缩放", this);
    buttons->addWidget(clearButton_);
    buttons->addWidget(resetViewButton_);
    buttons->addStretch();
    layout->addLayout(buttons);

    connect(clearButton_, &QPushButton::clicked, this, &WaveformWindow::onClearClicked);
    connect(resetViewButton_, &QPushButton::clicked, this, &WaveformWindow::onResetViewClicked);

    configureChannels({"CH1", "CH2", "CH3"}, {});
}

void WaveformWindow::appendSample(double speedRpm, double positionDeg, double currentA)
{
    appendSamples({speedRpm, positionDeg, currentA});
}

void WaveformWindow::appendSamples(const QVector<double> &values)
{
    if (trend_ != nullptr) {
        trend_->appendSample(values);
    }
}

void WaveformWindow::configureChannels(const QStringList &names, const QVector<QColor> &colors)
{
    if (trend_ != nullptr) {
        trend_->configureChannels(names, colors);
    }
}

void WaveformWindow::onClearClicked()
{
    if (trend_ != nullptr) {
        trend_->clear();
    }
}

void WaveformWindow::onResetViewClicked()
{
    if (trend_ != nullptr) {
        trend_->resetView();
    }
}
