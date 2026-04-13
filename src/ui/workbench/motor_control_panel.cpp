#include "ui/workbench/motor_control_panel.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

QDoubleSpinBox *makeSpin(QWidget *parent, double minValue = -100000.0, double maxValue = 100000.0)
{
    auto *spin = new QDoubleSpinBox(parent);
    spin->setRange(minValue, maxValue);
    spin->setDecimals(3);
    spin->setSingleStep(0.1);
    return spin;
}

void addTuningRow(QFormLayout *layout, const QString &label, QDoubleSpinBox **spin, QWidget *parent)
{
    *spin = makeSpin(parent, 0.0, 100000.0);
    layout->addRow(label, *spin);
}

} // namespace

MotorControlPanel::MotorControlPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("motorControlPanel");
    auto *layout = new QVBoxLayout(this);

    auto *quickActions = new QHBoxLayout();
    auto *enableButton = new QPushButton("Enable", this);
    auto *disableButton = new QPushButton("Disable", this);
    auto *stopButton = new QPushButton("Stop", this);
    setZeroButton_ = new QPushButton("Set Zero", this);
    clearFaultButton_ = new QPushButton("Clear Fault", this);
    setZeroButton_->setObjectName("setZeroButton");
    clearFaultButton_->setObjectName("clearFaultButton");
    quickActions->addWidget(enableButton);
    quickActions->addWidget(disableButton);
    quickActions->addWidget(stopButton);
    quickActions->addWidget(setZeroButton_);
    quickActions->addWidget(clearFaultButton_);
    layout->addLayout(quickActions);

    connect(enableButton, &QPushButton::clicked, this, [this]() { emit quickActionRequested(MotorQuickAction::Enable); });
    connect(disableButton, &QPushButton::clicked, this, [this]() { emit quickActionRequested(MotorQuickAction::Disable); });
    connect(stopButton, &QPushButton::clicked, this, &MotorControlPanel::stopMotionRequested);
    connect(setZeroButton_, &QPushButton::clicked, this, [this]() { emit quickActionRequested(MotorQuickAction::SetZero); });
    connect(clearFaultButton_, &QPushButton::clicked, this, [this]() { emit quickActionRequested(MotorQuickAction::ClearFault); });

    tabs_ = new QTabWidget(this);
    tabs_->setObjectName("motorControlTabs");

    auto *motionPage = new QWidget(tabs_);
    auto *motionLayout = new QFormLayout(motionPage);
    targetPositionSpin_ = makeSpin(motionPage);
    targetSpeedSpin_ = makeSpin(motionPage);
    targetCurrentSpin_ = makeSpin(motionPage);
    motionLayout->addRow("Target Position", targetPositionSpin_);
    motionLayout->addRow("Target Speed", targetSpeedSpin_);
    motionLayout->addRow("Target Current", targetCurrentSpin_);
    auto *startButton = new QPushButton("Start Motion", motionPage);
    motionLayout->addRow(startButton);
    connect(startButton, &QPushButton::clicked, this, [this]() { emit startMotionRequested(motionFromInputs()); });

    auto *speedPage = new QWidget(tabs_);
    auto *speedLayout = new QFormLayout(speedPage);
    addTuningRow(speedLayout, "Kp", &speedKpSpin_, speedPage);
    addTuningRow(speedLayout, "Ki", &speedKiSpin_, speedPage);
    addTuningRow(speedLayout, "Kf", &speedKfSpin_, speedPage);

    auto *positionPage = new QWidget(tabs_);
    auto *positionLayout = new QFormLayout(positionPage);
    addTuningRow(positionLayout, "Kp", &positionKpSpin_, positionPage);
    addTuningRow(positionLayout, "Velocity FF", &positionVelocityFfSpin_, positionPage);
    addTuningRow(positionLayout, "Acceleration FF", &positionAccelerationFfSpin_, positionPage);

    auto *currentBox = new QWidget(motionPage);
    auto *currentLayout = new QFormLayout(currentBox);
    addTuningRow(currentLayout, "Current Kp", &currentKpSpin_, currentBox);
    addTuningRow(currentLayout, "Current Ki", &currentKiSpin_, currentBox);
    addTuningRow(currentLayout, "Current Kf", &currentKfSpin_, currentBox);
    motionLayout->addRow(currentBox);

    tabs_->addTab(motionPage, "鏉╂劕濮╅崨鎴掓姢");
    tabs_->addTab(speedPage, "娑撳骞嗛崣鍌涙殶");
    tabs_->addTab(positionPage, "閸欏倹鏆熸０鍕啎");
    layout->addWidget(tabs_, 1);

    auto *tuningActions = new QHBoxLayout();
    auto *readTuningButton = new QPushButton("Read Tuning", this);
    auto *applyTuningButton = new QPushButton("Apply Tuning", this);
    tuningActions->addWidget(readTuningButton);
    tuningActions->addWidget(applyTuningButton);
    tuningActions->addStretch();
    layout->addLayout(tuningActions);
    connect(readTuningButton, &QPushButton::clicked, this, &MotorControlPanel::tuningReadRequested);
    connect(applyTuningButton, &QPushButton::clicked, this, [this]() { emit tuningApplyRequested(tuningFromInputs()); });

    telemetryLabel_ = new QLabel("Telemetry: --", this);
    layout->addWidget(telemetryLabel_);
}

void MotorControlPanel::setCapabilities(const MotorCapabilities &capabilities)
{
    if (setZeroButton_ != nullptr) {
        setZeroButton_->setEnabled(capabilities.supportsSetZero);
    }
    if (clearFaultButton_ != nullptr) {
        clearFaultButton_->setEnabled(capabilities.supportsClearFault);
    }
}

void MotorControlPanel::setTelemetry(const MotorTelemetry &telemetry)
{
    if (telemetryLabel_ != nullptr) {
        telemetryLabel_->setText(QString("Telemetry: pos=%1 speed=%2 current=%3 moving=%4")
                                     .arg(telemetry.positionDeg, 0, 'f', 2)
                                     .arg(telemetry.speedRpm, 0, 'f', 2)
                                     .arg(telemetry.currentA, 0, 'f', 2)
                                     .arg(telemetry.moving ? "yes" : "no"));
    }
}

void MotorControlPanel::setTuning(const ThreeLoopTuning &tuning)
{
    currentKpSpin_->setValue(tuning.currentKp);
    currentKiSpin_->setValue(tuning.currentKi);
    currentKfSpin_->setValue(tuning.currentKf);
    speedKpSpin_->setValue(tuning.speedKp);
    speedKiSpin_->setValue(tuning.speedKi);
    speedKfSpin_->setValue(tuning.speedKf);
    positionKpSpin_->setValue(tuning.positionKp);
    positionVelocityFfSpin_->setValue(tuning.positionVelocityFeedforward);
    positionAccelerationFfSpin_->setValue(tuning.positionAccelerationFeedforward);
}

MotorMotionCommand MotorControlPanel::motionFromInputs() const
{
    MotorMotionCommand motion;
    motion.targetPositionDeg = targetPositionSpin_->value();
    motion.targetSpeedRpm = targetSpeedSpin_->value();
    motion.targetCurrentA = targetCurrentSpin_->value();
    return motion;
}

ThreeLoopTuning MotorControlPanel::tuningFromInputs() const
{
    ThreeLoopTuning tuning;
    tuning.currentKp = currentKpSpin_->value();
    tuning.currentKi = currentKiSpin_->value();
    tuning.currentKf = currentKfSpin_->value();
    tuning.speedKp = speedKpSpin_->value();
    tuning.speedKi = speedKiSpin_->value();
    tuning.speedKf = speedKfSpin_->value();
    tuning.positionKp = positionKpSpin_->value();
    tuning.positionVelocityFeedforward = positionVelocityFfSpin_->value();
    tuning.positionAccelerationFeedforward = positionAccelerationFfSpin_->value();
    return tuning;
}
