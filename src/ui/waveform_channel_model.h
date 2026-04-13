#pragma once

#include <QByteArray>
#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>

struct WaveformChannelDefinition {
    QString name;
    QColor color;
    bool visible{true};
};

class WaveformChannelModel {
public:
    void resetToDefaultChannels(int count = 6);
    void configureChannels(const QStringList &names, const QVector<QColor> &colors = {});
    void appendFrame(const QVector<double> &values);
    int channelCount() const;
    QString channelName(int index) const;
    QVector<WaveformChannelDefinition> definitions() const;
    QVector<double> latestVisibleFrame() const;
    QByteArray exportCsv() const;
    void setChannelVisible(int index, bool visible);

private:
    void ensureChannelCount(int count);

    QVector<WaveformChannelDefinition> definitions_{};
    QVector<QVector<double>> samples_{};
};
