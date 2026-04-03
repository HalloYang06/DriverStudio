#include "ui/waveform_window.h"

#include <QFrame>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QtGlobal>
#include <QVBoxLayout>

#include "ui/widgets/multi_channel_trend_widget.h"
#include "ui/widgets/trend_widget.h"

WaveformWindow::WaveformWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("波形监视");
    resize(1120, 720);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    tabs_ = new QTabWidget(this);
    layout->addWidget(tabs_, 1);

    auto *overviewPage = new QWidget(tabs_);
    auto *overviewLayout = new QVBoxLayout(overviewPage);
    overviewLayout->setContentsMargins(0, 0, 0, 0);
    auto *overviewHint = new QLabel("总览页将全部通道叠加显示，颜色用于区分通道。", overviewPage);
    overviewLayout->addWidget(overviewHint);
    overviewTrend_ = new MultiChannelTrendWidget(overviewPage);
    overviewTrend_->setRangeExpandOnly(true);
    overviewLayout->addWidget(overviewTrend_, 1);
    tabs_->addTab(overviewPage, "全通道叠加");

    channelPage_ = new QWidget(tabs_);
    channelLayout_ = new QVBoxLayout(channelPage_);
    channelLayout_->setContentsMargins(0, 0, 0, 0);
    channelLayout_->setSpacing(8);
    auto *scrollArea = new QScrollArea(tabs_);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(channelPage_);
    tabs_->addTab(scrollArea, "分通道视图");

    clearButton_ = new QPushButton("清空波形", this);
    layout->addWidget(clearButton_);

    connect(clearButton_, &QPushButton::clicked, this, &WaveformWindow::onClearClicked);
    configureChannels({"CH1", "CH2", "CH3"}, {});
}

void WaveformWindow::appendSample(double speedRpm, double positionDeg, double currentA)
{
    appendSamples({speedRpm, positionDeg, currentA});
}

void WaveformWindow::appendSamples(const QVector<double> &values)
{
    if (overviewTrend_ != nullptr) {
        overviewTrend_->appendSample(values);
    }

    const int count = qMin(values.size(), trends_.size());
    for (int i = 0; i < count; ++i) {
        if (trends_[i] != nullptr) {
            trends_[i]->appendValue(values[i]);
        }
    }
}

void WaveformWindow::configureChannels(const QStringList &names, const QVector<QColor> &colors)
{
    const QStringList actualNames = names.isEmpty() ? QStringList({"CH1"}) : names;

    if (overviewTrend_ != nullptr) {
        overviewTrend_->configureChannels(actualNames, colors);
    }

    // 重建分通道控件，确保增减通道后 UI 与数据流保持一致。
    while (channelLayout_ != nullptr && channelLayout_->count() > 0) {
        QLayoutItem *item = channelLayout_->takeAt(0);
        if (item == nullptr) {
            continue;
        }
        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    trends_.clear();
    trends_.reserve(actualNames.size());

    for (int i = 0; i < actualNames.size(); ++i) {
        auto *trend = new TrendWidget(QString("CH%1 - %2").arg(i + 1).arg(actualNames.at(i)), channelPage_);
        trend->setRangeExpandOnly(true);
        trend->setMinimumHeight(140);
        if (i < colors.size()) {
            trend->setLineColor(colors.at(i));
        }
        trends_.push_back(trend);
        if (channelLayout_ != nullptr) {
            channelLayout_->addWidget(trend);
        }
    }
    if (channelLayout_ != nullptr) {
        channelLayout_->addStretch();
    }
}

void WaveformWindow::setChannelRanges(const QVector<QPair<double, double>> &ranges)
{
    double globalMin = 0.0;
    double globalMax = 0.0;
    bool hasGlobal = false;

    for (int i = 0; i < trends_.size(); ++i) {
        if (i >= ranges.size()) {
            continue;
        }
        const auto &range = ranges.at(i);
        if (range.first >= range.second) {
            continue;
        }
        trends_[i]->setDisplayRange(range.first, range.second);
        if (!hasGlobal) {
            globalMin = range.first;
            globalMax = range.second;
            hasGlobal = true;
            continue;
        }
        globalMin = qMin(globalMin, range.first);
        globalMax = qMax(globalMax, range.second);
    }

    if (hasGlobal && overviewTrend_ != nullptr) {
        overviewTrend_->setDisplayRange(globalMin, globalMax);
    }
}

void WaveformWindow::onClearClicked()
{
    if (overviewTrend_ != nullptr) {
        overviewTrend_->clear();
    }
    for (TrendWidget *trend : trends_) {
        if (trend != nullptr) {
            trend->clear();
        }
    }
}
