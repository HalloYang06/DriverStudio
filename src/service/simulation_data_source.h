#pragma once

#include <QtGlobal>

struct TelemetrySnapshot {
    double speedRpm{0.0};
    double positionDeg{0.0};
    double currentA{0.0};
    bool faultActive{false};
    qint64 tickMs{0};
};

class SimulationDataSource {
public:
    TelemetrySnapshot next();

private:
    int tick_{0};
};

