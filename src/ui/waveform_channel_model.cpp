#include "ui/waveform_channel_model.h"

#include <QStringList>

namespace {

QColor fallbackColor(int index)
{
    static const QVector<QColor> palette = {
        QColor("#00A6FB"),
        QColor("#7AE582"),
        QColor("#FFB30F"),
        QColor("#F6511D"),
        QColor("#A23B72"),
        QColor("#3B60E4"),
        QColor("#17C3B2"),
        QColor("#FF7F11"),
    };
    return palette.at(index % palette.size());
}

QString formatNumber(double value)
{
    return QString::number(value, 'g', 12);
}

} // namespace

void WaveformChannelModel::resetToDefaultChannels(int count)
{
    definitions_.clear();
    samples_.clear();
    ensureChannelCount(qMax(1, count));
}

void WaveformChannelModel::configureChannels(const QStringList &names, const QVector<QColor> &colors)
{
    if (names.isEmpty()) {
        resetToDefaultChannels();
        return;
    }

    definitions_.clear();
    samples_.clear();

    const int count = names.size();
    definitions_.reserve(count);
    samples_.resize(count);
    for (int i = 0; i < count; ++i) {
        WaveformChannelDefinition definition;
        definition.name = names.at(i).isEmpty() ? QString("CH%1").arg(i + 1) : names.at(i);
        definition.color = i < colors.size() && colors.at(i).isValid() ? colors.at(i) : fallbackColor(i);
        definitions_.push_back(definition);
    }
}

void WaveformChannelModel::appendFrame(const QVector<double> &values)
{
    ensureChannelCount(values.size());
    for (int i = 0; i < definitions_.size(); ++i) {
        samples_[i].push_back(i < values.size() ? values.at(i) : 0.0);
    }
}

int WaveformChannelModel::channelCount() const
{
    return definitions_.size();
}

QString WaveformChannelModel::channelName(int index) const
{
    if (index < 0 || index >= definitions_.size()) {
        return {};
    }
    return definitions_.at(index).name;
}

QVector<WaveformChannelDefinition> WaveformChannelModel::definitions() const
{
    return definitions_;
}

QVector<double> WaveformChannelModel::latestVisibleFrame() const
{
    QVector<double> values;
    for (int i = 0; i < definitions_.size(); ++i) {
        if (!definitions_.at(i).visible) {
            continue;
        }
        values.push_back(samples_.at(i).isEmpty() ? 0.0 : samples_.at(i).last());
    }
    return values;
}

QByteArray WaveformChannelModel::exportCsv() const
{
    QStringList visibleHeaders{"sample"};
    QVector<int> visibleIndexes;
    for (int i = 0; i < definitions_.size(); ++i) {
        if (definitions_.at(i).visible) {
            visibleHeaders.push_back(definitions_.at(i).name);
            visibleIndexes.push_back(i);
        }
    }

    QString csv = visibleHeaders.join(',') + '\n';
    int rowCount = 0;
    for (const QVector<double> &series : samples_) {
        rowCount = qMax(rowCount, series.size());
    }

    for (int row = 0; row < rowCount; ++row) {
        QStringList cells{QString::number(row)};
        for (const int index : visibleIndexes) {
            const QVector<double> &series = samples_.at(index);
            cells.push_back(row < series.size() ? formatNumber(series.at(row)) : QString());
        }
        csv += cells.join(',') + '\n';
    }
    return csv.toUtf8();
}

void WaveformChannelModel::setChannelVisible(int index, bool visible)
{
    if (index < 0 || index >= definitions_.size()) {
        return;
    }
    definitions_[index].visible = visible;
}

void WaveformChannelModel::ensureChannelCount(int count)
{
    const int target = qMax(1, count);
    while (definitions_.size() < target) {
        const int index = definitions_.size();
        WaveformChannelDefinition definition;
        definition.name = QString("CH%1").arg(index + 1);
        definition.color = fallbackColor(index);
        definitions_.push_back(definition);
        samples_.push_back({});
    }
}
