#include "ui/waveform_window.h"

#include <QPushButton>
#include <QVBoxLayout>

#include "ui/widgets/trend_widget.h"

WaveformWindow::WaveformWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QString::fromUtf16(u"\u6CE2\u5F62\u67E5\u770B"));
    resize(980, 620);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    for (int i = 0; i < 6; ++i) {
        auto *trend = new TrendWidget(QString("CH%1").arg(i + 1), this);
        trend->setVisible(i < 3);
        trends_.push_back(trend);
        layout->addWidget(trend, 1);
    }
    clearButton_ = new QPushButton(QString::fromUtf16(u"\u6E05\u7A7A\u6CE2\u5F62"), this);
    layout->addWidget(clearButton_);

    connect(clearButton_, &QPushButton::clicked, this, &WaveformWindow::onClearClicked);
}

void WaveformWindow::appendSample(double speedRpm, double positionDeg, double currentA)
{
    appendSamples({speedRpm, positionDeg, currentA});
}

void WaveformWindow::appendSamples(const QVector<double> &values)
{
    const int count = qMin(values.size(), trends_.size());
    for (int i = 0; i < count; ++i) {
        if (trends_[i]->isVisible()) {
            trends_[i]->appendValue(values[i]);
        }
    }
}

void WaveformWindow::configureChannels(const QStringList &names)
{
    for (int i = 0; i < trends_.size(); ++i) {
        const bool visible = i < names.size();
        trends_[i]->setVisible(visible);
        if (visible) {
            trends_[i]->setTitle(names.at(i));
        }
        trends_[i]->clear();
    }
}

void WaveformWindow::onClearClicked()
{
    for (TrendWidget *trend : trends_) {
        trend->clear();
    }
}
