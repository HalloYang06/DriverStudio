#include "ui/waveform_workspace.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/widgets/multi_channel_trend_widget.h"

WaveformWorkspace::WaveformWorkspace(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(new QLabel("Source", this));

    sourceModeCombo_ = new QComboBox(this);
    sourceModeCombo_->setObjectName("waveformSourceCombo");
    sourceModeCombo_->addItem("Device feedback", "device_feedback");
    sourceModeCombo_->addItem("JustFloat", "justfloat");
    toolbar->addWidget(sourceModeCombo_);

    exportButton_ = new QPushButton("Export CSV", this);
    toolbar->addWidget(exportButton_);
    toolbar->addStretch();
    layout->addLayout(toolbar);

    auto *toggleRow = new QHBoxLayout();
    toggleLayout_ = toggleRow;
    layout->addLayout(toggleRow);

    trend_ = new MultiChannelTrendWidget(this);
    layout->addWidget(trend_, 1);

    connect(exportButton_, &QPushButton::clicked, this, [this]() {
        emit exportRequested(model_.exportCsv());
    });

    model_.resetToDefaultChannels();
    rebuildChannelToggles();
    syncTrendFromModel();
}

void WaveformWorkspace::appendDeviceSamples(const QVector<double> &values)
{
    const int previousCount = model_.channelCount();
    model_.appendFrame(values);
    if (model_.channelCount() != previousCount) {
        rebuildChannelToggles();
    }
    syncTrendFromModel();
    if (trend_ != nullptr) {
        trend_->appendSample(values);
    }
}

void WaveformWorkspace::appendJustFloatBytes(const QByteArray &bytes)
{
    const auto parsed = parser_.pushBytes(bytes);
    if (!parsed.has_value()) {
        return;
    }

    QVector<double> values;
    values.reserve(parsed->size());
    for (const float value : *parsed) {
        values.push_back(value);
    }
    appendDeviceSamples(values);
}

void WaveformWorkspace::configureDefaultChannels(const QStringList &names, const QVector<QColor> &colors)
{
    if (names.isEmpty()) {
        model_.resetToDefaultChannels();
    } else {
        model_.configureChannels(names, colors);
    }
    rebuildChannelToggles();
    syncTrendFromModel();
}

WaveformSourceMode WaveformWorkspace::sourceMode() const
{
    if (sourceModeCombo_ != nullptr && sourceModeCombo_->currentData().toString() == "justfloat") {
        return WaveformSourceMode::JustFloatSerial;
    }
    return WaveformSourceMode::DeviceFeedback;
}

void WaveformWorkspace::rebuildChannelToggles()
{
    if (toggleLayout_ == nullptr) {
        return;
    }

    while (QLayoutItem *item = toggleLayout_->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
    channelToggles_.clear();

    const QVector<WaveformChannelDefinition> definitions = model_.definitions();
    for (int i = 0; i < definitions.size(); ++i) {
        auto *toggle = new QCheckBox(definitions.at(i).name, this);
        toggle->setChecked(definitions.at(i).visible);
        channelToggles_.push_back(toggle);
        toggleLayout_->addWidget(toggle);
        connect(toggle, &QCheckBox::toggled, this, [this, i](bool checked) {
            model_.setChannelVisible(i, checked);
            syncTrendFromModel();
        });
    }
    toggleLayout_->addStretch();
}

void WaveformWorkspace::syncTrendFromModel()
{
    if (trend_ == nullptr) {
        return;
    }

    const QVector<WaveformChannelDefinition> definitions = model_.definitions();
    QStringList names;
    QVector<QColor> colors;
    QVector<bool> visibleStates;
    names.reserve(definitions.size());
    colors.reserve(definitions.size());
    visibleStates.reserve(definitions.size());
    for (const WaveformChannelDefinition &definition : definitions) {
        names.push_back(definition.name);
        colors.push_back(definition.color);
        visibleStates.push_back(definition.visible);
    }
    trend_->configureChannels(names, colors);
    trend_->setChannelVisibility(visibleStates);
}
