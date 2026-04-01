#pragma once

#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QTimer>

#include "service/session_service.h"
#include "service/simulation_data_source.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onConnectClicked();
    void onReadFrameClicked();
    void onTelemetryTick();

private:
    BusSessionConfig buildConfig() const;
    void refreshStatus(const QString &message);

    SessionService session_{};
    SimulationDataSource dataSource_{};

    QLabel *phaseLabel_{nullptr};
    QLabel *statusLabel_{nullptr};
    QLabel *telemetryLabel_{nullptr};
    QLabel *responseLabel_{nullptr};
    QComboBox *busCombo_{nullptr};
    QPushButton *connectButton_{nullptr};
    QPushButton *readButton_{nullptr};
    QTimer telemetryTimer_{};
};

