#include "service/simulation_data_source.h"

#include <QDateTime>

#include <cmath>

TelemetrySnapshot SimulationDataSource::next()
{
    TelemetrySnapshot snapshot;

    const double t = static_cast<double>(tick_) * 0.05;
    snapshot.speedRpm = 1200.0 + 350.0 * std::sin(t * 1.2);
    snapshot.positionDeg = std::fmod(t * 90.0, 360.0);
    snapshot.currentA = 5.0 + 1.5 * std::cos(t * 0.9);
    snapshot.faultActive = (tick_ % 200) > 190;
    snapshot.tickMs = QDateTime::currentMSecsSinceEpoch();

    ++tick_;
    return snapshot;
}

