#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "service/session_service.h"
#include "service/simulation_data_source.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onConnectClicked();
    void onReadHoldingClicked();
    void onWriteSingleClicked();
    void onWriteMultipleClicked();
    void onMonitorClicked();
    void onMonitorTick();
    void onTelemetryTick();

private:
    BusSessionConfig buildConfig() const;
    bool ensureRs485Connected() const;
    bool executeCommand(const Command &command, const QString &operationName);
    void setModbusControlsEnabled(bool enabled);
    void refreshStatus(const QString &message);

    SessionService session_{};
    SimulationDataSource dataSource_{};

    QLabel *phaseLabel_{nullptr};
    QLabel *statusLabel_{nullptr};
    QLabel *telemetryLabel_{nullptr};
    QLabel *responseLabel_{nullptr};

    QComboBox *busCombo_{nullptr};
    QCheckBox *simulationModeCheck_{nullptr};
    QSpinBox *nodeIdSpin_{nullptr};
    QPushButton *connectButton_{nullptr};

    QSpinBox *addressSpin_{nullptr};
    QSpinBox *quantitySpin_{nullptr};
    QSpinBox *valueSpin_{nullptr};
    QPushButton *readHoldingButton_{nullptr};
    QPushButton *writeSingleButton_{nullptr};
    QPushButton *writeMultipleButton_{nullptr};
    QPushButton *monitorButton_{nullptr};

    QTimer telemetryTimer_{};
    QTimer monitorTimer_{};
    bool monitorRunning_{false};
};
