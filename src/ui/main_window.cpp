#include "ui/main_window.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QSplitter>
#include <QStyle>
#include <QStringList>
#include <QToolBox>
#include <QVBoxLayout>

#include "ui/dashboard_canvas.h"
#include "ui/theme_manager.h"
#include "ui/waveform_window.h"
#include "ui/widgets/gauge_widget.h"
#include "ui/widgets/state_lamp_widget.h"
#include "ui/workspace_state.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Driver Studio v1.1 - Phase D");
    resize(1320, 860);

    const QDir cwd(QDir::currentPath());
    cwd.mkpath("workspace");
    workspacePath_ = cwd.filePath("workspace/default_workspace.json");

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);

    phaseLabel_ = new QLabel("当前阶段: Phase D 仪表盘组件化 + Workspace + 主题", this);
    statusLabel_ = new QLabel("状态: 未连接", this);
    telemetryLabel_ = new QLabel("Telemetry: speed=0 rpm, position=0 deg, current=0 A", this);
    responseLabel_ = new QLabel("最近响应: 无", this);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    auto *leftPane = new QWidget(splitter);
    auto *leftLayout = new QVBoxLayout(leftPane);
    leftLayout->setContentsMargins(4, 4, 4, 4);
    leftLayout->setSpacing(8);

    auto *connectGroup = new QGroupBox("会话配置", leftPane);
    auto *connectForm = new QFormLayout(connectGroup);

    busCombo_ = new QComboBox(connectGroup);
    busCombo_->addItem("RS485", static_cast<int>(BusType::Rs485));
    busCombo_->addItem("CAN", static_cast<int>(BusType::Can));
    busCombo_->addItem("EtherCAT (规划中)", static_cast<int>(BusType::Ethercat));
    busCombo_->setItemData(2, 0, Qt::UserRole - 1);

    simulationModeCheck_ = new QCheckBox("仿真模式", connectGroup);
    simulationModeCheck_->setChecked(true);

    nodeIdSpin_ = new QSpinBox(connectGroup);
    nodeIdSpin_->setRange(1, 247);
    nodeIdSpin_->setValue(1);

    connectButton_ = new QPushButton("连接会话", connectGroup);

    connectForm->addRow("总线类型", busCombo_);
    connectForm->addRow("节点地址", nodeIdSpin_);
    connectForm->addRow("模式", simulationModeCheck_);
    connectForm->addRow("连接", connectButton_);

    controlToolBox_ = new QToolBox(leftPane);

    auto *modbusPage = new QWidget(controlToolBox_);
    auto *modbusLayout = new QGridLayout(modbusPage);

    addressSpin_ = new QSpinBox(modbusPage);
    addressSpin_->setRange(0, 65535);
    addressSpin_->setDisplayIntegerBase(16);
    addressSpin_->setPrefix("0x");
    addressSpin_->setValue(0x2000);

    quantitySpin_ = new QSpinBox(modbusPage);
    quantitySpin_->setRange(1, 16);
    quantitySpin_->setValue(1);

    valueSpin_ = new QSpinBox(modbusPage);
    valueSpin_->setRange(0, 65535);
    valueSpin_->setValue(1200);

    readHoldingButton_ = new QPushButton("读保持寄存器(0x03)", modbusPage);
    writeSingleButton_ = new QPushButton("写单寄存器(0x06)", modbusPage);
    writeMultipleButton_ = new QPushButton("写多寄存器(0x10)", modbusPage);
    rs485MonitorButton_ = new QPushButton("启动RS485监控", modbusPage);

    modbusLayout->addWidget(new QLabel("地址", modbusPage), 0, 0);
    modbusLayout->addWidget(addressSpin_, 0, 1);
    modbusLayout->addWidget(new QLabel("数量", modbusPage), 1, 0);
    modbusLayout->addWidget(quantitySpin_, 1, 1);
    modbusLayout->addWidget(new QLabel("值", modbusPage), 2, 0);
    modbusLayout->addWidget(valueSpin_, 2, 1);
    modbusLayout->addWidget(readHoldingButton_, 3, 0, 1, 2);
    modbusLayout->addWidget(writeSingleButton_, 4, 0, 1, 2);
    modbusLayout->addWidget(writeMultipleButton_, 5, 0, 1, 2);
    modbusLayout->addWidget(rs485MonitorButton_, 6, 0, 1, 2);
    modbusLayout->setRowStretch(7, 1);

    auto *canPage = new QWidget(controlToolBox_);
    auto *canLayout = new QGridLayout(canPage);

    canIndexSpin_ = new QSpinBox(canPage);
    canIndexSpin_->setRange(0, 65535);
    canIndexSpin_->setDisplayIntegerBase(16);
    canIndexSpin_->setPrefix("0x");
    canIndexSpin_->setValue(0x2000);

    canSubIndexSpin_ = new QSpinBox(canPage);
    canSubIndexSpin_->setRange(0, 255);
    canSubIndexSpin_->setDisplayIntegerBase(16);
    canSubIndexSpin_->setPrefix("0x");
    canSubIndexSpin_->setValue(0x00);

    canValueSpin_ = new QSpinBox(canPage);
    canValueSpin_->setRange(0, 65535);
    canValueSpin_->setValue(1200);

    canEmcySpin_ = new QSpinBox(canPage);
    canEmcySpin_->setRange(0, 65535);
    canEmcySpin_->setDisplayIntegerBase(16);
    canEmcySpin_->setPrefix("0x");
    canEmcySpin_->setValue(0x2310);

    canNmtButton_ = new QPushButton("NMT启动", canPage);
    canReadSdoButton_ = new QPushButton("SDO读", canPage);
    canWriteSdoButton_ = new QPushButton("SDO写", canPage);
    canRpdoButton_ = new QPushButton("RPDO写", canPage);
    canTpdoButton_ = new QPushButton("TPDO读", canPage);
    canHeartbeatButton_ = new QPushButton("Heartbeat", canPage);
    canInjectEmcyButton_ = new QPushButton("注入EMCY", canPage);
    canReadEmcyButton_ = new QPushButton("读取EMCY", canPage);
    canMonitorButton_ = new QPushButton("启动CAN监控", canPage);

    canLayout->addWidget(new QLabel("对象索引", canPage), 0, 0);
    canLayout->addWidget(canIndexSpin_, 0, 1);
    canLayout->addWidget(new QLabel("子索引", canPage), 1, 0);
    canLayout->addWidget(canSubIndexSpin_, 1, 1);
    canLayout->addWidget(new QLabel("数值", canPage), 2, 0);
    canLayout->addWidget(canValueSpin_, 2, 1);
    canLayout->addWidget(new QLabel("EMCY", canPage), 3, 0);
    canLayout->addWidget(canEmcySpin_, 3, 1);
    canLayout->addWidget(canNmtButton_, 4, 0, 1, 2);
    canLayout->addWidget(canReadSdoButton_, 5, 0, 1, 2);
    canLayout->addWidget(canWriteSdoButton_, 6, 0, 1, 2);
    canLayout->addWidget(canRpdoButton_, 7, 0, 1, 2);
    canLayout->addWidget(canTpdoButton_, 8, 0, 1, 2);
    canLayout->addWidget(canHeartbeatButton_, 9, 0, 1, 2);
    canLayout->addWidget(canInjectEmcyButton_, 10, 0, 1, 2);
    canLayout->addWidget(canReadEmcyButton_, 11, 0, 1, 2);
    canLayout->addWidget(canMonitorButton_, 12, 0, 1, 2);
    canLayout->setRowStretch(13, 1);

    auto *viewPage = new QWidget(controlToolBox_);
    auto *viewLayout = new QVBoxLayout(viewPage);

    themeCombo_ = new QComboBox(viewPage);
    for (const QString &id : availableThemeIds()) {
        const ThemeTokens token = themeTokens(id);
        themeCombo_->addItem(token.displayName, id);
    }

    saveWorkspaceButton_ = new QPushButton("保存工作区", viewPage);
    loadWorkspaceButton_ = new QPushButton("加载工作区", viewPage);
    resetWorkspaceButton_ = new QPushButton("重置布局", viewPage);
    openWaveformButton_ = new QPushButton("打开波形窗口", viewPage);
    workspacePathLabel_ = new QLabel(QString("文件: %1").arg(QFileInfo(workspacePath_).fileName()), viewPage);

    viewLayout->addWidget(new QLabel("主题", viewPage));
    viewLayout->addWidget(themeCombo_);
    viewLayout->addWidget(saveWorkspaceButton_);
    viewLayout->addWidget(loadWorkspaceButton_);
    viewLayout->addWidget(resetWorkspaceButton_);
    viewLayout->addWidget(openWaveformButton_);
    viewLayout->addStretch();
    viewLayout->addWidget(workspacePathLabel_);

    controlToolBox_->addItem(modbusPage, style()->standardIcon(QStyle::SP_DriveHDIcon), "RS485参数");
    controlToolBox_->addItem(canPage, style()->standardIcon(QStyle::SP_BrowserReload), "CANopen调试");
    controlToolBox_->addItem(viewPage, style()->standardIcon(QStyle::SP_FileDialogDetailedView), "界面与波形");

    leftLayout->addWidget(connectGroup);
    leftLayout->addWidget(controlToolBox_, 1);

    auto *rightPane = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(4, 4, 4, 4);
    rightLayout->setSpacing(8);

    dashboardCanvas_ = new DashboardCanvas(rightPane);

    speedGauge_ = new GaugeWidget("Speed RPM", 0, 4000, dashboardCanvas_);
    positionGauge_ = new GaugeWidget("Position Deg", 0, 360, dashboardCanvas_);

    auto *statusPane = new QWidget(dashboardCanvas_);
    auto *statusPaneLayout = new QVBoxLayout(statusPane);
    statusPaneLayout->setContentsMargins(4, 4, 4, 4);
    statusPaneLayout->setSpacing(6);
    statusPaneLayout->addWidget(new QLabel("State Lamp", statusPane));

    stateLamp_ = new StateLampWidget(statusPane);
    statusPaneLayout->addWidget(stateLamp_, 0, Qt::AlignCenter);

    statusPaneLayout->addWidget(new QLabel("Fault Bar", statusPane));
    faultBar_ = new QProgressBar(statusPane);
    faultBar_->setRange(0, 100);
    faultBar_->setValue(0);
    faultBar_->setFormat("Normal");
    statusPaneLayout->addWidget(faultBar_);
    statusPaneLayout->addStretch();

    dashboardCanvas_->addPanel("speed_gauge", "速度仪表", speedGauge_, QRect(24, 24, 380, 300));
    dashboardCanvas_->addPanel("position_gauge", "位置仪表", positionGauge_, QRect(420, 24, 380, 300));
    dashboardCanvas_->addPanel("status_panel", "状态组件", statusPane, QRect(816, 24, 280, 300));

    rightLayout->addWidget(dashboardCanvas_, 1);

    splitter->addWidget(leftPane);
    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({380, 900});

    rootLayout->addWidget(phaseLabel_);
    rootLayout->addWidget(splitter, 1);
    rootLayout->addWidget(statusLabel_);
    rootLayout->addWidget(telemetryLabel_);
    rootLayout->addWidget(responseLabel_);

    setCentralWidget(central);

    setModbusControlsEnabled(false);
    setCanControlsEnabled(false);

    telemetryTimer_.setInterval(50);
    rs485MonitorTimer_.setInterval(200);
    canMonitorTimer_.setInterval(200);

    connect(&telemetryTimer_, &QTimer::timeout, this, &MainWindow::onTelemetryTick);
    connect(&rs485MonitorTimer_, &QTimer::timeout, this, &MainWindow::onRs485MonitorTick);
    connect(&canMonitorTimer_, &QTimer::timeout, this, &MainWindow::onCanMonitorTick);

    connect(connectButton_, &QPushButton::clicked, this, &MainWindow::onConnectClicked);

    connect(readHoldingButton_, &QPushButton::clicked, this, &MainWindow::onReadHoldingClicked);
    connect(writeSingleButton_, &QPushButton::clicked, this, &MainWindow::onWriteSingleClicked);
    connect(writeMultipleButton_, &QPushButton::clicked, this, &MainWindow::onWriteMultipleClicked);
    connect(rs485MonitorButton_, &QPushButton::clicked, this, &MainWindow::onRs485MonitorClicked);

    connect(canNmtButton_, &QPushButton::clicked, this, &MainWindow::onCanNmtClicked);
    connect(canReadSdoButton_, &QPushButton::clicked, this, &MainWindow::onCanReadSdoClicked);
    connect(canWriteSdoButton_, &QPushButton::clicked, this, &MainWindow::onCanWriteSdoClicked);
    connect(canRpdoButton_, &QPushButton::clicked, this, &MainWindow::onCanRpdoWriteClicked);
    connect(canTpdoButton_, &QPushButton::clicked, this, &MainWindow::onCanTpdoReadClicked);
    connect(canHeartbeatButton_, &QPushButton::clicked, this, &MainWindow::onCanHeartbeatClicked);
    connect(canInjectEmcyButton_, &QPushButton::clicked, this, &MainWindow::onCanInjectEmcyClicked);
    connect(canReadEmcyButton_, &QPushButton::clicked, this, &MainWindow::onCanReadEmcyClicked);
    connect(canMonitorButton_, &QPushButton::clicked, this, &MainWindow::onCanMonitorClicked);

    connect(themeCombo_, &QComboBox::currentIndexChanged, this, &MainWindow::onThemeChanged);
    connect(saveWorkspaceButton_, &QPushButton::clicked, this, &MainWindow::onSaveWorkspaceClicked);
    connect(loadWorkspaceButton_, &QPushButton::clicked, this, &MainWindow::onLoadWorkspaceClicked);
    connect(resetWorkspaceButton_, &QPushButton::clicked, this, &MainWindow::onResetWorkspaceClicked);
    connect(openWaveformButton_, &QPushButton::clicked, this, &MainWindow::onOpenWaveformClicked);

    const int themeIndex = themeCombo_->findData(currentThemeId_);
    if (themeIndex >= 0) {
        themeCombo_->setCurrentIndex(themeIndex);
    }
    applyTheme(currentThemeId_);

    if (QFileInfo::exists(workspacePath_)) {
        onLoadWorkspaceClicked();
    }
}

void MainWindow::onConnectClicked()
{
    if (session_.isRunning()) {
        session_.stop();
        telemetryTimer_.stop();
        rs485MonitorTimer_.stop();
        canMonitorTimer_.stop();
        rs485MonitorRunning_ = false;
        canMonitorRunning_ = false;
        rs485MonitorButton_->setText("启动RS485监控");
        canMonitorButton_->setText("启动CAN监控");
        connectButton_->setText("连接会话");
        setModbusControlsEnabled(false);
        setCanControlsEnabled(false);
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

    setModbusControlsEnabled(config.busType == BusType::Rs485);
    setCanControlsEnabled(config.busType == BusType::Can);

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

void MainWindow::onRs485MonitorClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    rs485MonitorRunning_ = !rs485MonitorRunning_;
    if (rs485MonitorRunning_) {
        rs485MonitorTimer_.start();
        rs485MonitorButton_->setText("停止RS485监控");
        refreshStatus("状态: RS485 监控中 (200ms 周期)");
    } else {
        rs485MonitorTimer_.stop();
        rs485MonitorButton_->setText("启动RS485监控");
        refreshStatus("状态: 已停止RS485监控");
    }
}

void MainWindow::onRs485MonitorTick()
{
    Command command;
    command.commandCode = 0x03;
    command.index = static_cast<quint16>(addressSpin_->value());
    command.words = {static_cast<quint16>(quantitySpin_->value())};
    executeCommand(command, "RS485监控读取");
}

void MainWindow::onCanNmtClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x01;
    command.index = 0x0000;
    command.words = {static_cast<quint16>(1)};
    executeCommand(command, "NMT启动");
}

void MainWindow::onCanReadSdoClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x40;
    command.index = static_cast<quint16>(canIndexSpin_->value());
    command.words = {static_cast<quint16>(canSubIndexSpin_->value())};
    executeCommand(command, "CAN SDO读取");
}

void MainWindow::onCanWriteSdoClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x23;
    command.index = static_cast<quint16>(canIndexSpin_->value());
    command.words = {static_cast<quint16>(canSubIndexSpin_->value()), static_cast<quint16>(canValueSpin_->value())};
    executeCommand(command, "CAN SDO写入");
}

void MainWindow::onCanRpdoWriteClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x20;
    command.index = 0x1600;
    command.words = {static_cast<quint16>(canValueSpin_->value())};
    executeCommand(command, "CAN RPDO写入");
}

void MainWindow::onCanTpdoReadClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x1A;
    command.index = 0x1A00;
    executeCommand(command, "CAN TPDO读取");
}

void MainWindow::onCanHeartbeatClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x70;
    command.index = 0x1017;
    executeCommand(command, "CAN Heartbeat");
}

void MainWindow::onCanInjectEmcyClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x81;
    command.index = 0x1001;
    command.words = {static_cast<quint16>(canEmcySpin_->value())};
    executeCommand(command, "CAN 注入EMCY");
}

void MainWindow::onCanReadEmcyClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    Command command;
    command.commandCode = 0x80;
    command.index = 0x1003;
    executeCommand(command, "CAN 读取EMCY");
}

void MainWindow::onCanMonitorClicked()
{
    if (!ensureCanConnected()) {
        return;
    }

    canMonitorRunning_ = !canMonitorRunning_;
    if (canMonitorRunning_) {
        canMonitorTimer_.start();
        canMonitorButton_->setText("停止CAN监控");
        refreshStatus("状态: CAN TPDO 监控中 (200ms 周期)");
    } else {
        canMonitorTimer_.stop();
        canMonitorButton_->setText("启动CAN监控");
        refreshStatus("状态: 已停止CAN监控");
    }
}

void MainWindow::onCanMonitorTick()
{
    Command command;
    command.commandCode = 0x1A;
    command.index = 0x1A00;
    executeCommand(command, "CAN监控TPDO");
}

void MainWindow::onThemeChanged(int index)
{
    const QString themeId = themeCombo_->itemData(index).toString();
    if (!themeId.isEmpty()) {
        applyTheme(themeId);
    }
}

void MainWindow::onSaveWorkspaceClicked()
{
    WorkspaceSnapshot snapshot;
    snapshot.themeId = currentThemeId_;
    snapshot.panels = dashboardCanvas_->panelStates();

    QString error;
    if (!saveWorkspaceToFile(workspacePath_, snapshot, &error)) {
        responseLabel_->setText(QString("最近响应: 保存工作区失败 (%1)").arg(error));
        return;
    }

    responseLabel_->setText(QString("最近响应: 工作区已保存到 %1").arg(workspacePath_));
}

void MainWindow::onLoadWorkspaceClicked()
{
    QString error;
    auto snapshot = loadWorkspaceFromFile(workspacePath_, &error);
    if (!snapshot.has_value()) {
        responseLabel_->setText(QString("最近响应: 加载工作区失败 (%1)").arg(error));
        return;
    }

    if (isThemeSupported(snapshot->themeId)) {
        const int idx = themeCombo_->findData(snapshot->themeId);
        if (idx >= 0) {
            themeCombo_->setCurrentIndex(idx);
        }
        applyTheme(snapshot->themeId);
    }

    dashboardCanvas_->applyPanelStates(snapshot->panels);
    responseLabel_->setText(QString("最近响应: 工作区已加载 (%1)").arg(workspacePath_));
}

void MainWindow::onResetWorkspaceClicked()
{
    dashboardCanvas_->resetToDefaultLayout();
    const int idx = themeCombo_->findData("engineering");
    if (idx >= 0) {
        themeCombo_->setCurrentIndex(idx);
    }
    applyTheme("engineering");
    responseLabel_->setText("最近响应: 工作区布局已重置");
}

void MainWindow::onOpenWaveformClicked()
{
    if (waveformWindow_ == nullptr) {
        waveformWindow_ = new WaveformWindow(this);
    }
    waveformWindow_->show();
    waveformWindow_->raise();
    waveformWindow_->activateWindow();
}

void MainWindow::onTelemetryTick()
{
    const TelemetrySnapshot snapshot = dataSource_.next();
    telemetryLabel_->setText(QString("Telemetry: speed=%1 rpm, position=%2 deg, current=%3 A, fault=%4")
                                 .arg(snapshot.speedRpm, 0, 'f', 1)
                                 .arg(snapshot.positionDeg, 0, 'f', 1)
                                 .arg(snapshot.currentA, 0, 'f', 2)
                                 .arg(snapshot.faultActive ? "ON" : "OFF"));

    speedGauge_->setValue(snapshot.speedRpm);
    positionGauge_->setValue(snapshot.positionDeg);

    if (waveformWindow_ != nullptr) {
        waveformWindow_->appendSample(snapshot.speedRpm, snapshot.positionDeg, snapshot.currentA);
    }

    const bool connected = session_.isRunning() && session_.health() != LinkHealth::Offline;
    stateLamp_->setActive(connected);

    if (snapshot.faultActive) {
        faultBar_->setValue(100);
        faultBar_->setFormat("FAULT");
    } else {
        faultBar_->setValue(15);
        faultBar_->setFormat("Normal");
    }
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
    config.can.channel = "can-sim";
    config.can.bitrate = 500000;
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

bool MainWindow::ensureCanConnected() const
{
    if (!session_.isRunning()) {
        statusLabel_->setText("状态: 会话未连接");
        return false;
    }

    if (static_cast<BusType>(busCombo_->currentData().toInt()) != BusType::Can) {
        statusLabel_->setText("状态: 当前操作仅支持 CAN");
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

    responseLabel_->setText(QString("最近响应: %1成功, code=0x%2, words=[%3], raw=%4")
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
    rs485MonitorButton_->setEnabled(enabled);
    addressSpin_->setEnabled(enabled);
    quantitySpin_->setEnabled(enabled);
    valueSpin_->setEnabled(enabled);
}

void MainWindow::setCanControlsEnabled(bool enabled)
{
    canNmtButton_->setEnabled(enabled);
    canReadSdoButton_->setEnabled(enabled);
    canWriteSdoButton_->setEnabled(enabled);
    canRpdoButton_->setEnabled(enabled);
    canTpdoButton_->setEnabled(enabled);
    canHeartbeatButton_->setEnabled(enabled);
    canInjectEmcyButton_->setEnabled(enabled);
    canReadEmcyButton_->setEnabled(enabled);
    canMonitorButton_->setEnabled(enabled);
    canIndexSpin_->setEnabled(enabled);
    canSubIndexSpin_->setEnabled(enabled);
    canValueSpin_->setEnabled(enabled);
    canEmcySpin_->setEnabled(enabled);
}

void MainWindow::applyTheme(const QString &themeId)
{
    currentThemeId_ = themeId;
    const ThemeTokens tokens = themeTokens(themeId);
    qApp->setStyleSheet(buildAppStyleSheet(tokens));
}

void MainWindow::refreshStatus(const QString &message)
{
    statusLabel_->setText(message);
}
