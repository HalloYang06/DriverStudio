#pragma once

#include <QWidget>

#include "service/justfloat_stream_parser.h"
#include "ui/waveform_channel_model.h"

class MultiChannelTrendWidget;
class QCheckBox;
class QComboBox;
class QHBoxLayout;
class QPushButton;

enum class WaveformSourceMode {
    DeviceFeedback,
    JustFloatSerial,
};

class WaveformWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit WaveformWorkspace(QWidget *parent = nullptr);

    void appendDeviceSamples(const QVector<double> &values);
    void appendJustFloatBytes(const QByteArray &bytes);
    void configureDefaultChannels(const QStringList &names, const QVector<QColor> &colors = {});
    WaveformSourceMode sourceMode() const;

signals:
    void exportRequested(const QByteArray &csvData);

private:
    void rebuildChannelToggles();
    void syncTrendFromModel();

    WaveformChannelModel model_{};
    JustFloatStreamParser parser_{};
    MultiChannelTrendWidget *trend_{nullptr};
    QComboBox *sourceModeCombo_{nullptr};
    QPushButton *exportButton_{nullptr};
    QHBoxLayout *toggleLayout_{nullptr};
    QVector<QCheckBox *> channelToggles_{};
};
