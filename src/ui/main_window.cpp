#include "ui/main_window.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Driver Studio v1.1 - Phase A");
    resize(900, 560);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    phaseLabel_ = new QLabel("当前阶段: Phase A 核心骨架 + 仿真数据源", this);
    statusLabel_ = new QLabel("状态: 未连接", this);
    telemetryLabel_ = new QLabel("Telemetry: speed=0 rpm, position=0 deg, current=0 A", this);
    responseLabel_ = new QLabel("最近响应: 无", this);

    auto *connectGroup = new QGroupBox("会话配置", this);
    auto *connectForm = new QFormLayout(connectGroup);

    busCombo_ = new QComboBox(this);
    busCombo_->addItem("RS485", static_cast<int>(BusType::Rs485));
    busCombo_->addItem("CAN", static_cast<int>(BusType::Can));
    busCombo_->addItem("EtherCAT (规划中)", static_cast<int>(BusType::Ethercat));
    busCombo_->setItemData(2, 0, Qt::UserRole - 1);

    connectButton_ = new QPushButton("连接仿真链路", this);
    readButton_ = new QPushButton("发送测试命令", this);

    connectForm->addRow("总线类型", busCombo_);
    connectForm->addRow("连接", connectButton_);
    connectForm->addRow("命令", readButton_);

    layout->addWidget(phaseLabel_);
    layout->addWidget(connectGroup);
    layout->addWidget(statusLabel_);
    layout->addWidget(telemetryLabel_);
    layout->addWidget(responseLabel_);
    layout->addStretch();

    setCentralWidget(central);

    readButton_->setEnabled(false);

    telemetryTimer_.setInterval(50);
    connect(&telemetryTimer_, &QTimer::timeout, this, &MainWindow::onTelemetryTick);
    connect(connectButton_, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(readButton_, &QPushButton::clicked, this, &MainWindow::onReadFrameClicked);
}

void MainWindow::onConnectClicked()
{
    if (session_.isRunning()) {
        session_.stop();
        telemetryTimer_.stop();
        connectButton_->setText("连接仿真链路");
        readButton_->setEnabled(false);
        refreshStatus("状态: 已断开");
        return;
    }

    QString error;
    const BusSessionConfig config = buildConfig();
    if (!session_.start(config, true, &error)) {
        refreshStatus(QString("状态: 连接失败 (%1)").arg(error));
        return;
    }

    connectButton_->setText("断开链路");
    readButton_->setEnabled(true);
    telemetryTimer_.start();
    refreshStatus(QString("状态: 已连接 (%1, 仿真模式)").arg(busTypeToString(config.busType)));
}

void MainWindow::onReadFrameClicked()
{
    Command command;
    command.commandCode = 0x03;
    command.index = 0x2000;
    command.words = {0x0001, 0x0002};

    ProtocolResponse response;
    QString error;
    if (!session_.sendCommand(command, &response, &error)) {
        responseLabel_->setText(QString("最近响应: 命令失败 (%1)").arg(error));
        return;
    }

    responseLabel_->setText(QString("最近响应: success=%1, payload=%2")
                                .arg(response.success ? "true" : "false", QString(response.payload.toHex(' '))));
}

void MainWindow::onTelemetryTick()
{
    const TelemetrySnapshot snapshot = dataSource_.next();
    telemetryLabel_->setText(QString("Telemetry: speed=%1 rpm, position=%2 deg, current=%3 A, fault=%4")
                                 .arg(snapshot.speedRpm, 0, 'f', 1)
                                 .arg(snapshot.positionDeg, 0, 'f', 1)
                                 .arg(snapshot.currentA, 0, 'f', 2)
                                 .arg(snapshot.faultActive ? "ON" : "OFF"));
}

BusSessionConfig MainWindow::buildConfig() const
{
    BusSessionConfig config;
    config.busType = static_cast<BusType>(busCombo_->currentData().toInt());
    config.nodeId = 1;
    config.requestTimeoutMs = 100;
    config.retryCount = 1;
    config.autoReconnect = true;
    return config;
}

void MainWindow::refreshStatus(const QString &message)
{
    statusLabel_->setText(message);
}

