#pragma once

#include <QWidget>

#include "motor/motor_types.h"

class QLabel;
class QPushButton;
class QDoubleSpinBox;
class QTabWidget;

class MotorControlPanel : public QWidget {
    Q_OBJECT

public:
    explicit MotorControlPanel(QWidget *parent = nullptr);

    void setCapabilities(const MotorCapabilities &capabilities);
    void setTelemetry(const MotorTelemetry &telemetry);
    void setTuning(const ThreeLoopTuning &tuning);

signals:
    void quickActionRequested(MotorQuickAction action);
    void startMotionRequested(const MotorMotionCommand &motion);
    void stopMotionRequested();
    void tuningReadRequested();
    void tuningApplyRequested(const ThreeLoopTuning &tuning);

private:
    MotorMotionCommand motionFromInputs() const;
    ThreeLoopTuning tuningFromInputs() const;

    QTabWidget *tabs_{nullptr};
    QPushButton *setZeroButton_{nullptr};
    QPushButton *clearFaultButton_{nullptr};
    QDoubleSpinBox *targetPositionSpin_{nullptr};
    QDoubleSpinBox *targetSpeedSpin_{nullptr};
    QDoubleSpinBox *targetCurrentSpin_{nullptr};
    QDoubleSpinBox *currentKpSpin_{nullptr};
    QDoubleSpinBox *currentKiSpin_{nullptr};
    QDoubleSpinBox *currentKfSpin_{nullptr};
    QDoubleSpinBox *speedKpSpin_{nullptr};
    QDoubleSpinBox *speedKiSpin_{nullptr};
    QDoubleSpinBox *speedKfSpin_{nullptr};
    QDoubleSpinBox *positionKpSpin_{nullptr};
    QDoubleSpinBox *positionVelocityFfSpin_{nullptr};
    QDoubleSpinBox *positionAccelerationFfSpin_{nullptr};
    QLabel *telemetryLabel_{nullptr};
};
