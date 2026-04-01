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
    void onRs485MonitorClicked();
    void onRs485MonitorTick();

    void onCanNmtClicked();
    void onCanReadSdoClicked();
    void onCanWriteSdoClicked();
    void onCanRpdoWriteClicked();
    void onCanTpdoReadClicked();
    void onCanHeartbeatClicked();
    void onCanInjectEmcyClicked();
    void onCanReadEmcyClicked();
    void onCanMonitorClicked();
    void onCanMonitorTick();

    void onTelemetryTick();

private:
    BusSessionConfig buildConfig() const;
    bool ensureRs485Connected() const;
    bool ensureCanConnected() const;
    bool executeCommand(const Command &command, const QString &operationName);
    void setModbusControlsEnabled(bool enabled);
    void setCanControlsEnabled(bool enabled);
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
    QPushButton *rs485MonitorButton_{nullptr};

    QSpinBox *canIndexSpin_{nullptr};
    QSpinBox *canSubIndexSpin_{nullptr};
    QSpinBox *canValueSpin_{nullptr};
    QSpinBox *canEmcySpin_{nullptr};
    QPushButton *canNmtButton_{nullptr};
    QPushButton *canReadSdoButton_{nullptr};
    QPushButton *canWriteSdoButton_{nullptr};
    QPushButton *canRpdoButton_{nullptr};
    QPushButton *canTpdoButton_{nullptr};
    QPushButton *canHeartbeatButton_{nullptr};
    QPushButton *canInjectEmcyButton_{nullptr};
    QPushButton *canReadEmcyButton_{nullptr};
    QPushButton *canMonitorButton_{nullptr};

    QTimer telemetryTimer_{};
    QTimer rs485MonitorTimer_{};
    QTimer canMonitorTimer_{};
    bool rs485MonitorRunning_{false};
    bool canMonitorRunning_{false};
};
