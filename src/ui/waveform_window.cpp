#include "ui/waveform_window.h"

#include <QVBoxLayout>

#include "ui/waveform_workspace.h"

WaveformWindow::WaveformWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Waveform");
    resize(1180, 760);

    auto *layout = new QVBoxLayout(this);
    workspace_ = new WaveformWorkspace(this);
    layout->addWidget(workspace_);
}

void WaveformWindow::appendSample(double speedRpm, double positionDeg, double currentA)
{
    appendSamples({speedRpm, positionDeg, currentA});
}

void WaveformWindow::appendSamples(const QVector<double> &values)
{
    if (workspace_ != nullptr) {
        workspace_->appendDeviceSamples(values);
    }
}

void WaveformWindow::configureChannels(const QStringList &names, const QVector<QColor> &colors)
{
    if (workspace_ != nullptr) {
        workspace_->configureDefaultChannels(names, colors);
    }
}
