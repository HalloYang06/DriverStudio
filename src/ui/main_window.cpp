#include "ui/main_window.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QStringList>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Driver Studio v1.1 - Phase B");
    resize(980, 620);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    phaseLabel_ = new QLabel("当前阶段: Phase B RS485 Modbus RTU 闭环", this);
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

    simulationModeCheck_ = new QCheckBox("仿真模式", this);
    simulationModeCheck_->setChecked(true);

    nodeIdSpin_ = new QSpinBox(this);
    nodeIdSpin_->setRange(1, 247);
    nodeIdSpin_->setValue(1);

    connectButton_ = new QPushButton("连接会话", this);

    connectForm->addRow("总线类型", busCombo_);
    connectForm->addRow("节点地址", nodeIdSpin_);
    connectForm->addRow("模式", simulationModeCheck_);
    connectForm->addRow("连接", connectButton_);

    auto *modbusGroup = new QGroupBox("RS485 Modbus 参数调试", this);
    auto *modbusLayout = new QGridLayout(modbusGroup);

    addressSpin_ = new QSpinBox(this);
    addressSpin_->setRange(0, 65535);
    addressSpin_->setDisplayIntegerBase(16);
    addressSpin_->setPrefix("0x");
    addressSpin_->setValue(0x2000);

    quantitySpin_ = new QSpinBox(this);
    quantitySpin_->setRange(1, 16);
    quantitySpin_->setValue(1);

    valueSpin_ = new QSpinBox(this);
    valueSpin_->setRange(0, 65535);
    valueSpin_->setValue(1200);

    readHoldingButton_ = new QPushButton("读保持寄存器(0x03)", this);
    writeSingleButton_ = new QPushButton("写单寄存器(0x06)", this);
    writeMultipleButton_ = new QPushButton("写多寄存器(0x10)", this);
    monitorButton_ = new QPushButton("启动监控", this);

    modbusLayout->addWidget(new QLabel("地址", this), 0, 0);
    modbusLayout->addWidget(addressSpin_, 0, 1);
    modbusLayout->addWidget(new QLabel("数量", this), 0, 2);
    modbusLayout->addWidget(quantitySpin_, 0, 3);
    modbusLayout->addWidget(new QLabel("值", this), 0, 4);
    modbusLayout->addWidget(valueSpin_, 0, 5);
    modbusLayout->addWidget(readHoldingButton_, 1, 0, 1, 2);
    modbusLayout->addWidget(writeSingleButton_, 1, 2, 1, 2);
    modbusLayout->addWidget(writeMultipleButton_, 1, 4, 1, 2);
    modbusLayout->addWidget(monitorButton_, 2, 0, 1, 2);

    layout->addWidget(phaseLabel_);
    layout->addWidget(connectGroup);
    layout->addWidget(modbusGroup);
    layout->addWidget(statusLabel_);
    layout->addWidget(telemetryLabel_);
    layout->addWidget(responseLabel_);
    layout->addStretch();

    setCentralWidget(central);

    setModbusControlsEnabled(false);

    telemetryTimer_.setInterval(50);
    monitorTimer_.setInterval(200);

    connect(&telemetryTimer_, &QTimer::timeout, this, &MainWindow::onTelemetryTick);
    connect(&monitorTimer_, &QTimer::timeout, this, &MainWindow::onMonitorTick);
    connect(connectButton_, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(readHoldingButton_, &QPushButton::clicked, this, &MainWindow::onReadHoldingClicked);
    connect(writeSingleButton_, &QPushButton::clicked, this, &MainWindow::onWriteSingleClicked);
    connect(writeMultipleButton_, &QPushButton::clicked, this, &MainWindow::onWriteMultipleClicked);
    connect(monitorButton_, &QPushButton::clicked, this, &MainWindow::onMonitorClicked);
}

void MainWindow::onConnectClicked()
{
    if (session_.isRunning()) {
        session_.stop();
        telemetryTimer_.stop();
        monitorTimer_.stop();
        monitorRunning_ = false;
        monitorButton_->setText("启动监控");
        connectButton_->setText("连接会话");
        setModbusControlsEnabled(false);
        refreshStatus("状态: 已断开");
        return;
    }

    const BusSessionConfig config = buildConfig();
    QString error;
    if (!session_.start(config, simulationModeCheck_->isChecked(), &error)) {
        refreshStatus(QString("状态: 连接失败 (%1)").arg(error));
        return;
    }

    connectButton_->setText("断开会话");
    telemetryTimer_.start();

    const bool rs485 = (config.busType == BusType::Rs485);
    setModbusControlsEnabled(rs485);
    if (!rs485) {
        responseLabel_->setText("最近响应: 当前阶段仅完成 RS485 Modbus 闭环，CAN 将在下一阶段完善");
    }

    const QString modeText = simulationModeCheck_->isChecked() ? "仿真模式" : "实链路模式";
    refreshStatus(QString("状态: 已连接 (%1, node=%2, %3)")
                      .arg(busTypeToString(config.busType))
                      .arg(config.nodeId)
                      .arg(modeText));
}

void MainWindow::onReadHoldingClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    Command command;
    command.commandCode = 0x03;
    command.index = static_cast<quint16>(addressSpin_->value());
    command.words = {static_cast<quint16>(quantitySpin_->value())};

    executeCommand(command, "读保持寄存器");
}

void MainWindow::onWriteSingleClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    Command command;
    command.commandCode = 0x06;
    command.index = static_cast<quint16>(addressSpin_->value());
    command.words = {static_cast<quint16>(valueSpin_->value())};

    executeCommand(command, "写单寄存器");
}

void MainWindow::onWriteMultipleClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    QVector<quint16> values;
    const int quantity = quantitySpin_->value();
    const int base = valueSpin_->value();
    values.reserve(quantity);
    for (int i = 0; i < quantity; ++i) {
        values.push_back(static_cast<quint16>((base + i) & 0xFFFF));
    }

    Command command;
    command.commandCode = 0x10;
    command.index = static_cast<quint16>(addressSpin_->value());
    command.words = values;

    executeCommand(command, "写多寄存器");
}

void MainWindow::onMonitorClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    monitorRunning_ = !monitorRunning_;
    if (monitorRunning_) {
        monitorTimer_.start();
        monitorButton_->setText("停止监控");
        refreshStatus("状态: RS485 监控中 (200ms 周期)");
    } else {
        monitorTimer_.stop();
        monitorButton_->setText("启动监控");
        refreshStatus("状态: 已停止监控");
    }
}

void MainWindow::onMonitorTick()
{
    Command command;
    command.commandCode = 0x03;
    command.index = static_cast<quint16>(addressSpin_->value());
    command.words = {static_cast<quint16>(quantitySpin_->value())};

    executeCommand(command, "监控读取");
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
    config.nodeId = nodeIdSpin_->value();
    config.requestTimeoutMs = 100;
    config.retryCount = 1;
    config.autoReconnect = true;
    config.rs485.portName = "SIM";
    config.rs485.baudRate = 115200;
    return config;
}

bool MainWindow::ensureRs485Connected() const
{
    if (!session_.isRunning()) {
        statusLabel_->setText("状态: 会话未连接");
        return false;
    }

    if (static_cast<BusType>(busCombo_->currentData().toInt()) != BusType::Rs485) {
        statusLabel_->setText("状态: 当前操作仅支持 RS485");
        return false;
    }

    return true;
}

bool MainWindow::executeCommand(const Command &command, const QString &operationName)
{
    ProtocolResponse response;
    QString error;
    if (!session_.sendCommand(command, &response, &error)) {
        responseLabel_->setText(QString("最近响应: %1失败 (%2)").arg(operationName, error));
        return false;
    }

    QString wordsText;
    if (!response.words.isEmpty()) {
        QStringList items;
        for (const quint16 value : response.words) {
            items.push_back(QString::number(value));
        }
        wordsText = items.join(", ");
    } else {
        wordsText = "无数据";
    }

    responseLabel_->setText(QString("最近响应: %1成功, FC=0x%2, words=[%3], raw=%4")
                                .arg(operationName)
                                .arg(response.functionCode, 2, 16, QLatin1Char('0'))
                                .arg(wordsText)
                                .arg(QString(response.payload.toHex(' '))));
    return true;
}

void MainWindow::setModbusControlsEnabled(bool enabled)
{
    readHoldingButton_->setEnabled(enabled);
    writeSingleButton_->setEnabled(enabled);
    writeMultipleButton_->setEnabled(enabled);
    monitorButton_->setEnabled(enabled);
    addressSpin_->setEnabled(enabled);
    quantitySpin_->setEnabled(enabled);
    valueSpin_->setEnabled(enabled);
}

void MainWindow::refreshStatus(const QString &message)
{
    statusLabel_->setText(message);
}
