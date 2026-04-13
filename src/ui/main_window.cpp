#include "ui/main_window.h"

#include <QApplication>
#include <QColor>
#include <QColorDialog>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QEasingCurve>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyle>
#include <QStringList>
#include <QToolBox>
#include <QVBoxLayout>

#include <cstring>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "ui/dashboard_canvas.h"
#include "ui/theme_manager.h"
#include "ui/waveform_window.h"
#include "ui/widgets/gauge_widget.h"
#include "ui/widgets/state_lamp_widget.h"
#include "ui/workspace_state.h"

namespace {

QToolButton *createIconButton(const QString &iconPath, const QString &text, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setIcon(QIcon(iconPath));
    button->setIconSize(QSize(28, 28));
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setText(text);
    button->setMinimumSize(74, 64);
    button->setAutoRaise(true);
    return button;
}

#ifdef _WIN32
QStringList enumerateComPorts()
{
    QStringList ports;
    wchar_t target[512] = {};
    for (int index = 1; index <= 256; ++index) {
        const QString name = QString("COM%1").arg(index);
        const DWORD copied = QueryDosDeviceW(reinterpret_cast<LPCWSTR>(name.utf16()), target, sizeof(target) / sizeof(wchar_t));
        if (copied > 0) {
            ports.push_back(name);
        }
    }
    return ports;
}
#else
QStringList enumerateComPorts()
{
    return {"COM1", "COM2", "COM3"};
}
#endif

QVector<QColor> channelPalette(int count)
{
    static const QVector<QColor> palette = {
        QColor("#00A6FB"),
        QColor("#7AE582"),
        QColor("#FFB30F"),
        QColor("#F6511D"),
        QColor("#A23B72"),
        QColor("#3B60E4"),
        QColor("#17C3B2"),
        QColor("#FF7F11"),
        QColor("#A1C181"),
        QColor("#845EC2"),
        QColor("#2EC4B6"),
        QColor("#E71D36"),
    };

    QVector<QColor> colors;
    colors.reserve(count);
    for (int i = 0; i < count; ++i) {
        colors.push_back(palette.at(i % palette.size()));
    }
    return colors;
}

QString channelColorButtonStyle(const QColor &color)
{
    const QColor validColor = color.isValid() ? color : QColor("#00A6FB");
    return QString("QPushButton {"
                   "background-color:%1;"
                   "border:1px solid #3A506B;"
                   "border-radius:4px;"
                   "padding:2px 6px;"
                   "min-width:70px;"
                   "}")
        .arg(validColor.name(QColor::HexRgb));
}

float decodeModbusFloatFromWords(quint16 highWord, quint16 lowWord)
{
    const quint32 packed = (static_cast<quint32>(highWord) << 16) | static_cast<quint32>(lowWord);
    float value = 0.0f;
    std::memcpy(&value, &packed, sizeof(value));
    return value;
}

bool tryDecodeFloatFromCache(const QMap<quint16, quint16> &cache, quint16 startAddr, double *value)
{
    if (!cache.contains(startAddr) || !cache.contains(static_cast<quint16>(startAddr + 1))) {
        return false;
    }
    const float decoded = decodeModbusFloatFromWords(cache.value(startAddr), cache.value(static_cast<quint16>(startAddr + 1)));
    if (value != nullptr) {
        *value = static_cast<double>(decoded);
    }
    return true;
}

QVector<quint16> encodeModbusFloatToWords(float value)
{
    quint32 packed = 0;
    std::memcpy(&packed, &value, sizeof(value));
    return {static_cast<quint16>((packed >> 16) & 0xFFFFU), static_cast<quint16>(packed & 0xFFFFU)};
}

} // namespace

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
    leftLayout->setContentsMargins(2, 2, 2, 2);
    leftLayout->setSpacing(6);

    portButton_ = createIconButton(":/icons/com.png", "端口", leftPane);
    configButton_ = createIconButton(":/icons/config.png", "配置", leftPane);
    monitorButton_ = createIconButton(":/icons/monitor.png", "监视", leftPane);
    logsButton_ = createIconButton(":/icons/logs.png", "日志", leftPane);
    runButton_ = createIconButton(":/icons/run.png", "运行", leftPane);
    statusButton_ = createIconButton(":/icons/status.png", "状态", leftPane);
    stopButton_ = createIconButton(":/icons/stop.png", "停止", leftPane);
    helpButton_ = createIconButton(":/icons/help.png", "帮助", leftPane);

    leftLayout->addWidget(portButton_);
    leftLayout->addWidget(configButton_);
    leftLayout->addWidget(monitorButton_);
    leftLayout->addWidget(logsButton_);
    leftLayout->addWidget(runButton_);
    leftLayout->addWidget(statusButton_);
    leftLayout->addWidget(stopButton_);
    leftLayout->addWidget(helpButton_);
    leftLayout->addStretch();

    controlCard_ = new QWidget(splitter);
    controlCard_->setObjectName("controlCard");
    controlCard_->setMinimumWidth(0);
    controlCard_->setMaximumWidth(0);
    controlCard_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    auto *controlCardLayout = new QVBoxLayout(controlCard_);
    controlCardLayout->setContentsMargins(6, 6, 6, 6);
    controlCardLayout->setSpacing(6);

    auto *controlHeaderLayout = new QHBoxLayout();
    controlCardTitle_ = new QLabel("调试控制台", controlCard_);
    controlCardCloseButton_ = new QPushButton("收起", controlCard_);
    controlHeaderLayout->addWidget(controlCardTitle_, 1);
    controlHeaderLayout->addWidget(controlCardCloseButton_);
    controlCardLayout->addLayout(controlHeaderLayout);

    controlCardAnim_ = new QPropertyAnimation(controlCard_, "maximumWidth", this);
    controlCardAnim_->setDuration(200);
    controlCardAnim_->setEasingCurve(QEasingCurve::OutCubic);
    connect(controlCardAnim_, &QPropertyAnimation::finished, this, &MainWindow::onControlCardAnimationFinished);

    auto *connectGroup = new QGroupBox("会话配置", controlCard_);
    auto *connectForm = new QFormLayout(connectGroup);

    busCombo_ = new QComboBox(connectGroup);
    busCombo_->addItem("RS485", static_cast<int>(BusType::Rs485));
    busCombo_->addItem("CAN", static_cast<int>(BusType::Can));
    busCombo_->addItem("EtherCAT (规划中)", static_cast<int>(BusType::Ethercat));
    busCombo_->setItemData(2, 0, Qt::UserRole - 1);

    portCombo_ = new QComboBox(connectGroup);
    portCombo_->setEditable(true);
    portCombo_->setCurrentText("COM3");
    refreshPortsButton_ = new QPushButton("刷新端口", connectGroup);

    simulationModeCheck_ = new QCheckBox("仿真模式", connectGroup);
    simulationModeCheck_->setChecked(true);

    nodeIdSpin_ = new QSpinBox(connectGroup);
    nodeIdSpin_->setRange(1, 247);
    nodeIdSpin_->setValue(1);

    baudRateCombo_ = new QComboBox(connectGroup);
    const QList<int> baudRates = {115200, 230400, 460800, 921600, 1000000};
    for (const int rate : baudRates) {
        baudRateCombo_->addItem(QString::number(rate), rate);
    }
    baudRateCombo_->setCurrentText("921600");

    connectButton_ = new QPushButton("连接会话", connectGroup);

    connectForm->addRow("总线类型", busCombo_);
    auto *portRow = new QWidget(connectGroup);
    auto *portRowLayout = new QHBoxLayout(portRow);
    portRowLayout->setContentsMargins(0, 0, 0, 0);
    portRowLayout->setSpacing(6);
    portRowLayout->addWidget(portCombo_, 1);
    portRowLayout->addWidget(refreshPortsButton_);
    connectForm->addRow("串口", portRow);
    connectForm->addRow("节点地址", nodeIdSpin_);
    connectForm->addRow("波特率", baudRateCombo_);
    connectForm->addRow("模式", simulationModeCheck_);
    connectForm->addRow("连接", connectButton_);

    controlToolBox_ = new QToolBox(controlCard_);

    auto *modbusPage = new QWidget(controlToolBox_);
    auto *modbusLayout = new QGridLayout(modbusPage);

    addressSpin_ = new QSpinBox(modbusPage);
    addressSpin_->setRange(0, 65535);
    addressSpin_->setDisplayIntegerBase(16);
    addressSpin_->setPrefix("0x");
    // TEST1 的输入寄存器从 0x0101 开始，默认地址对齐下位机。
    addressSpin_->setValue(0x0101);

    quantitySpin_ = new QSpinBox(modbusPage);
    quantitySpin_->setRange(1, 16);
    quantitySpin_->setValue(2);

    valueSpin_ = new QSpinBox(modbusPage);
    valueSpin_->setRange(0, 65535);
    valueSpin_->setValue(1200);

    readHoldingButton_ = new QPushButton("读保持寄存器(0x03)", modbusPage);
    readInputButton_ = new QPushButton("读输入寄存器(0x04)", modbusPage);
    writeSingleButton_ = new QPushButton("写单寄存器(0x06)", modbusPage);
    writeMultipleButton_ = new QPushButton("写多寄存器(0x10)", modbusPage);
    rs485QuickStartButton_ = new QPushButton("一键联调序列", modbusPage);
    rs485MonitorButton_ = new QPushButton("启动RS485监控", modbusPage);

    modbusLayout->addWidget(new QLabel("地址", modbusPage), 0, 0);
    modbusLayout->addWidget(addressSpin_, 0, 1);
    modbusLayout->addWidget(new QLabel("数量", modbusPage), 1, 0);
    modbusLayout->addWidget(quantitySpin_, 1, 1);
    modbusLayout->addWidget(new QLabel("值", modbusPage), 2, 0);
    modbusLayout->addWidget(valueSpin_, 2, 1);
    modbusLayout->addWidget(readHoldingButton_, 3, 0, 1, 2);
    modbusLayout->addWidget(readInputButton_, 4, 0, 1, 2);
    modbusLayout->addWidget(writeSingleButton_, 5, 0, 1, 2);
    modbusLayout->addWidget(writeMultipleButton_, 6, 0, 1, 2);
    modbusLayout->addWidget(rs485QuickStartButton_, 7, 0, 1, 2);
    modbusLayout->addWidget(rs485MonitorButton_, 8, 0, 1, 2);
    modbusLayout->setRowStretch(9, 1);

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

    auto *monitorPage = new QWidget(controlToolBox_);
    auto *monitorLayout = new QVBoxLayout(monitorPage);
    auto *monitorHint = new QLabel("通道源支持: speed / position / current / fault / 0x2000(寄存器地址)\n颜色可单独配置；波形窗口支持悬停读数与滚轮缩放。", monitorPage);
    monitorHint->setWordWrap(true);
    monitorLayout->addWidget(monitorHint);

    channelGridLayout_ = new QGridLayout();
    channelGridLayout_->addWidget(new QLabel("通道", monitorPage), 0, 0);
    channelGridLayout_->addWidget(new QLabel("名称", monitorPage), 0, 1);
    channelGridLayout_->addWidget(new QLabel("数据源", monitorPage), 0, 2);
    channelGridLayout_->addWidget(new QLabel("缩放", monitorPage), 0, 3);
    channelGridLayout_->addWidget(new QLabel("颜色", monitorPage), 0, 4);

    const QStringList defaultNames = {"Speed", "Position", "Current", "Fault", "Reg2000", "Reg2001"};
    const QStringList defaultSources = {"speed", "position", "current", "fault", "0x2000", "0x2001"};
    const QVector<QColor> defaultColors = channelPalette(maxChannelCount_);
    for (int i = 0; i < maxChannelCount_; ++i) {
        auto *rowLabel = new QLabel(QString("CH%1").arg(i + 1), monitorPage);
        auto *nameEdit = new QLineEdit(i < defaultNames.size() ? defaultNames.at(i) : QString("CH%1").arg(i + 1), monitorPage);
        auto *sourceEdit = new QLineEdit(i < defaultSources.size() ? defaultSources.at(i) : QString(), monitorPage);
        auto *scaleSpin = new QDoubleSpinBox(monitorPage);
        auto *colorButton = new QPushButton(monitorPage);
        scaleSpin->setRange(-1000.0, 1000.0);
        scaleSpin->setSingleStep(0.1);
        scaleSpin->setValue(1.0);
        scaleSpin->setDecimals(3);

        colorButton->setProperty("channelIndex", i);
        colorButton->setVisible(i < activeChannelCount_);
        connect(colorButton, &QPushButton::clicked, this, &MainWindow::onChannelColorClicked);
        channelColorButtons_.push_back(colorButton);
        setChannelColorButton(i, defaultColors.at(i));

        rowLabel->setVisible(i < activeChannelCount_);
        nameEdit->setVisible(i < activeChannelCount_);
        sourceEdit->setVisible(i < activeChannelCount_);
        scaleSpin->setVisible(i < activeChannelCount_);
        channelRowLabels_.push_back(rowLabel);
        channelNameEdits_.push_back(nameEdit);
        channelSourceEdits_.push_back(sourceEdit);
        channelScaleSpins_.push_back(scaleSpin);
        channelGridLayout_->addWidget(rowLabel, i + 1, 0);
        channelGridLayout_->addWidget(nameEdit, i + 1, 1);
        channelGridLayout_->addWidget(sourceEdit, i + 1, 2);
        channelGridLayout_->addWidget(scaleSpin, i + 1, 3);
        channelGridLayout_->addWidget(colorButton, i + 1, 4);
    }

    auto *monitorButtonsLayout = new QHBoxLayout();
    applyChannelConfigButton_ = new QPushButton("应用通道配置", monitorPage);
    addChannelButton_ = new QPushButton("新增通道", monitorPage);
    removeChannelButton_ = new QPushButton("删除通道", monitorPage);
    openWaveformButton_ = new QPushButton("打开波形窗口", monitorPage);
    monitorButtonsLayout->addWidget(applyChannelConfigButton_);
    monitorButtonsLayout->addWidget(addChannelButton_);
    monitorButtonsLayout->addWidget(removeChannelButton_);
    monitorButtonsLayout->addWidget(openWaveformButton_);
    monitorButtonsLayout->addStretch();
    monitorLayout->addLayout(channelGridLayout_);
    monitorLayout->addLayout(monitorButtonsLayout);
    monitorLayout->addStretch();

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
    workspacePathLabel_ = new QLabel(QString("文件: %1").arg(QFileInfo(workspacePath_).fileName()), viewPage);

    viewLayout->addWidget(new QLabel("主题", viewPage));
    viewLayout->addWidget(themeCombo_);
    viewLayout->addWidget(saveWorkspaceButton_);
    viewLayout->addWidget(loadWorkspaceButton_);
    viewLayout->addWidget(resetWorkspaceButton_);
    viewLayout->addStretch();
    viewLayout->addWidget(workspacePathLabel_);

    auto *statusPage = new QWidget(controlToolBox_);
    auto *statusForm = new QFormLayout(statusPage);
    statusConnectedValue_ = new QLabel("false", statusPage);
    statusBusValue_ = new QLabel("RS485", statusPage);
    statusHealthValue_ = new QLabel("Offline", statusPage);
    statusThemeValue_ = new QLabel("engineering", statusPage);
    statusForm->addRow("连接状态", statusConnectedValue_);
    statusForm->addRow("总线", statusBusValue_);
    statusForm->addRow("链路健康", statusHealthValue_);
    statusForm->addRow("主题", statusThemeValue_);
    statusForm->addItem(new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding));

    auto *helpPage = new QWidget(controlToolBox_);
    auto *helpLayout = new QVBoxLayout(helpPage);
    auto *helpLabel = new QLabel(helpPage);
    helpLabel->setWordWrap(true);
    helpLabel->setText(
        "左侧图标说明:\n"
        "端口/配置/监视(通道波形)/日志/运行/状态/停止/帮助\n\n"
        "端口页支持自动识别串口，可点击“刷新端口”重扫。\n"
        "监视页支持新增/删除通道，并支持自定义通道名称与数据源。\n\n"
        "串口调试助手指令:\n"
        "read <addr> <count> (0x03)\nreadi <addr> <count> (0x04)\nwrite <addr> <value>\nwritem <addr> <v1> <v2> ...\n"
        "m1state | m1pos | m1velo | m1curr\n"
        "motor <0|1> | move <0|1>\n"
        "setposf <float> | setvelof <float>\n"
        "通道源示例: speed / position / current / fault / 0x2000\n\n"
        "canread <index> <sub>\ncanwrite <index> <sub> <value>\ncanrpdo <value>\n"
        "cantpdo | heartbeat | emcy <code> | emcyread | nmt <state>");
    helpLayout->addWidget(helpLabel);
    helpLayout->addStretch();

    controlToolBox_->addItem(modbusPage, style()->standardIcon(QStyle::SP_DriveHDIcon), "RS485 Modbus RTU");
    controlToolBox_->addItem(canPage, style()->standardIcon(QStyle::SP_BrowserReload), "CANopen调试");
    controlToolBox_->addItem(monitorPage, style()->standardIcon(QStyle::SP_ComputerIcon), "监视与波形");
    controlToolBox_->addItem(viewPage, style()->standardIcon(QStyle::SP_FileDialogDetailedView), "界面设置");
    controlToolBox_->addItem(statusPage, style()->standardIcon(QStyle::SP_DialogApplyButton), "运行状态");
    controlToolBox_->addItem(helpPage, style()->standardIcon(QStyle::SP_MessageBoxInformation), "帮助");

    controlCardLayout->addWidget(connectGroup);
    controlCardLayout->addWidget(controlToolBox_, 1);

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

    dashboardCanvas_->addPanel("speed_gauge", "速度仪表", speedGauge_, QRect(24, 24, 440, 320));
    dashboardCanvas_->addPanel("position_gauge", "位置仪表", positionGauge_, QRect(480, 24, 440, 320));
    dashboardCanvas_->addPanel("status_panel", "状态组件", statusPane, QRect(936, 24, 280, 320));

    auto *commandGroup = new QGroupBox("串口调试助手", rightPane);
    auto *commandLayout = new QHBoxLayout(commandGroup);
    commandInput_ = new QLineEdit(commandGroup);
    commandInput_->setPlaceholderText("read 0x2000 1 | write 0x2000 1200 | canread 0x2000 0");
    sendCommandButton_ = new QPushButton("发送", commandGroup);
    clearLogButton_ = new QPushButton("清空", commandGroup);
    commandLayout->addWidget(commandInput_, 1);
    commandLayout->addWidget(sendCommandButton_);
    commandLayout->addWidget(clearLogButton_);

    serialMonitorPanel_ = new QWidget(rightPane);
    auto *serialPanelLayout = new QVBoxLayout(serialMonitorPanel_);
    serialPanelLayout->setContentsMargins(0, 0, 0, 0);
    auto *serialGroup = new QGroupBox("串口监视区", serialMonitorPanel_);
    auto *serialGroupLayout = new QVBoxLayout(serialGroup);
    auto *serialToolsLayout = new QHBoxLayout();
    serialMonitorFilterCombo_ = new QComboBox(serialGroup);
    serialMonitorFilterCombo_->addItem("全部", "ALL");
    serialMonitorFilterCombo_->addItem("TX", "TX");
    serialMonitorFilterCombo_->addItem("RX", "RX");
    serialMonitorFilterCombo_->addItem("ERROR", "ERROR");
    serialMonitorPauseButton_ = new QPushButton("暂停", serialGroup);
    serialMonitorClearButton_ = new QPushButton("清空监视", serialGroup);
    serialToolsLayout->addWidget(new QLabel("过滤", serialGroup));
    serialToolsLayout->addWidget(serialMonitorFilterCombo_);
    serialToolsLayout->addStretch();
    serialToolsLayout->addWidget(serialMonitorPauseButton_);
    serialToolsLayout->addWidget(serialMonitorClearButton_);
    serialGroupLayout->addLayout(serialToolsLayout);
    serialMonitorOutput_ = new QPlainTextEdit(serialGroup);
    serialMonitorOutput_->setReadOnly(true);
    serialMonitorOutput_->setLineWrapMode(QPlainTextEdit::NoWrap);
    serialMonitorOutput_->setMaximumBlockCount(serialMonitorMaxLines_);
    serialGroupLayout->addWidget(serialMonitorOutput_);
    serialPanelLayout->addWidget(serialGroup);

    logPanel_ = new QWidget(rightPane);
    auto *logPanelLayout = new QVBoxLayout(logPanel_);
    logPanelLayout->setContentsMargins(0, 0, 0, 0);
    auto *logGroup = new QGroupBox("日志区", logPanel_);
    auto *logLayout = new QVBoxLayout(logGroup);
    logOutput_ = new QPlainTextEdit(logGroup);
    logOutput_->setReadOnly(true);
    logOutput_->setMaximumBlockCount(3000);
    logLayout->addWidget(logOutput_);
    logPanelLayout->addWidget(logGroup);

    rightLayout->addWidget(dashboardCanvas_, 1);
    rightLayout->addWidget(commandGroup);
    rightLayout->addWidget(serialMonitorPanel_, 1);
    rightLayout->addWidget(logPanel_, 1);

    splitter->addWidget(leftPane);
    splitter->addWidget(controlCard_);
    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 0);
    splitter->setStretchFactor(2, 1);
    splitter->setCollapsible(1, false);
    splitter->setSizes({92, 0, 1220});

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

    connect(portButton_, &QToolButton::clicked, this, &MainWindow::onPortClicked);
    connect(configButton_, &QToolButton::clicked, this, &MainWindow::onConfigClicked);
    connect(monitorButton_, &QToolButton::clicked, this, &MainWindow::onMonitorClicked);
    connect(logsButton_, &QToolButton::clicked, this, &MainWindow::onLogsClicked);
    connect(runButton_, &QToolButton::clicked, this, &MainWindow::onRunClicked);
    connect(statusButton_, &QToolButton::clicked, this, &MainWindow::onStatusClicked);
    connect(stopButton_, &QToolButton::clicked, this, &MainWindow::onStopClicked);
    connect(helpButton_, &QToolButton::clicked, this, &MainWindow::onHelpClicked);

    connect(connectButton_, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(refreshPortsButton_, &QPushButton::clicked, this, &MainWindow::onRefreshPortsClicked);

    connect(readHoldingButton_, &QPushButton::clicked, this, &MainWindow::onReadHoldingClicked);
    connect(readInputButton_, &QPushButton::clicked, this, &MainWindow::onReadInputClicked);
    connect(writeSingleButton_, &QPushButton::clicked, this, &MainWindow::onWriteSingleClicked);
    connect(writeMultipleButton_, &QPushButton::clicked, this, &MainWindow::onWriteMultipleClicked);
    connect(rs485QuickStartButton_, &QPushButton::clicked, this, &MainWindow::onRs485QuickStartClicked);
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
    connect(applyChannelConfigButton_, &QPushButton::clicked, this, &MainWindow::onApplyChannelConfigClicked);
    connect(addChannelButton_, &QPushButton::clicked, this, &MainWindow::onAddChannelClicked);
    connect(removeChannelButton_, &QPushButton::clicked, this, &MainWindow::onRemoveChannelClicked);
    connect(openWaveformButton_, &QPushButton::clicked, this, &MainWindow::onOpenWaveformClicked);
    connect(sendCommandButton_, &QPushButton::clicked, this, &MainWindow::onSendCommandClicked);
    connect(clearLogButton_, &QPushButton::clicked, this, &MainWindow::onClearLogClicked);
    connect(serialMonitorClearButton_, &QPushButton::clicked, this, &MainWindow::onSerialMonitorClearClicked);
    connect(serialMonitorPauseButton_, &QPushButton::clicked, this, &MainWindow::onSerialMonitorPauseClicked);
    connect(serialMonitorFilterCombo_, &QComboBox::currentIndexChanged, this, &MainWindow::onSerialMonitorFilterChanged);
    connect(controlToolBox_, &QToolBox::currentChanged, this, &MainWindow::onControlPageChanged);
    connect(commandInput_, &QLineEdit::returnPressed, this, &MainWindow::onSendCommandClicked);

    const int themeIndex = themeCombo_->findData(currentThemeId_);
    if (themeIndex >= 0) {
        themeCombo_->setCurrentIndex(themeIndex);
    }
    applyTheme(currentThemeId_);

    connect(controlCardCloseButton_, &QPushButton::clicked, this, &MainWindow::hideControlCard);
    session_.setRawFrameObserver([this](const QString &direction, const ByteBuffer &payload, const QString &message) {
        appendSerialFrameLog(direction, payload, message);
    });
    appendLog("图标化卡片控制台已启用。");
    appendSerialFrameLog("INFO", {}, "串口监视区已就绪，等待 TX/RX 帧。");
    refreshAvailablePorts(true, false);
        // 实链路下USB-485适配器和系统调度抖动更明显，适当放宽超时与重试提升联调稳定性。
        config.requestTimeoutMs = 300;
        config.retryCount = 2;
    onApplyChannelConfigClicked();

    if (QFileInfo::exists(workspacePath_)) {
        onLoadWorkspaceClicked();
    }
}

void MainWindow::onPortClicked()
{
    refreshAvailablePorts(true, false);
    toggleControlPage(0, "端口与RS485参数");
}

void MainWindow::onConfigClicked()
{
    toggleControlPage(1, "参数与CANopen配置");
}

void MainWindow::onMonitorClicked()
{
    toggleControlPage(2, "监视与波形");
}

void MainWindow::onLogsClicked()
{
    const bool visible = !logPanel_->isVisible();
    logPanel_->setVisible(visible);
    if (serialMonitorPanel_ != nullptr) {
        serialMonitorPanel_->setVisible(visible);
    }
    appendLog(visible ? "日志区已展开" : "日志区已隐藏");
}

void MainWindow::onRunClicked()
{
    if (!session_.isRunning()) {
        onConnectClicked();
    } else {
        appendLog("会话已连接，无需重复运行。");
    }
}

void MainWindow::onStopClicked()
{
    if (session_.isRunning()) {
        onConnectClicked();
    } else {
        appendLog("会话未连接，无需停止。", "WARN");
    }
}

void MainWindow::onStatusClicked()
{
    statusConnectedValue_->setText(session_.isRunning() ? "true" : "false");
    statusBusValue_->setText(busTypeToString(static_cast<BusType>(busCombo_->currentData().toInt())));

    QString health = "Offline";
    switch (session_.health()) {
    case LinkHealth::Online:
        health = "Online";
        break;
    case LinkHealth::Degraded:
        health = "Degraded";
        break;
    case LinkHealth::Offline:
        health = "Offline";
        break;
    }
    statusHealthValue_->setText(health);
    statusThemeValue_->setText(currentThemeId_);
    toggleControlPage(4, "运行状态");
}

void MainWindow::onHelpClicked()
{
    toggleControlPage(5, "帮助");
}

void MainWindow::onSendCommandClicked()
{
    const QString line = commandInput_->text().trimmed();
    if (line.isEmpty()) {
        return;
    }
    appendLog(QString("CMD> %1").arg(line), "TX");
    executeTextCommand(line);
    commandInput_->clear();
}

void MainWindow::onClearLogClicked()
{
    logOutput_->clear();
    appendLog("日志已清空。");
}

void MainWindow::onApplyChannelConfigClicked()
{
    // 将用户配置的通道名称与配色同步到同轴叠加波形窗口。
    QStringList channelNames;
    const int count = activeChannelCount();
    channelNames.reserve(count);
    for (int i = 0; i < count; ++i) {
        channelNames.push_back(channelDisplayName(i));
    }
    const QVector<QColor> colors = selectedChannelColors();

    if (waveformWindow_ != nullptr) {
        waveformWindow_->configureChannels(channelNames, colors);
    }
    appendLog(QString("通道配置已应用，当前通道数=%1。").arg(count));
}

void MainWindow::onAddChannelClicked()
{
    if (activeChannelCount_ >= maxChannelCount_) {
        appendLog(QString("通道数量已达上限（%1）。").arg(maxChannelCount_), "WARN");
        return;
    }

    // 增量展开一行通道配置，让用户按需增加监视通道。
    const int row = activeChannelCount_;
    if (row < channelRowLabels_.size()) {
        channelRowLabels_.at(row)->setVisible(true);
        channelNameEdits_.at(row)->setVisible(true);
        channelSourceEdits_.at(row)->setVisible(true);
        channelScaleSpins_.at(row)->setVisible(true);
        if (row < channelColorButtons_.size()) {
            channelColorButtons_.at(row)->setVisible(true);
        }
    }
    ++activeChannelCount_;
    addChannelButton_->setEnabled(activeChannelCount_ < maxChannelCount_);
    removeChannelButton_->setEnabled(activeChannelCount_ > 1);
    onApplyChannelConfigClicked();
}

void MainWindow::onRemoveChannelClicked()
{
    if (activeChannelCount_ <= 1) {
        appendLog("至少保留一个通道。", "WARN");
        return;
    }

    // 删除时仅隐藏最后一行，避免破坏现有用户输入配置。
    --activeChannelCount_;
    const int row = activeChannelCount_;
    if (row < channelRowLabels_.size()) {
        channelRowLabels_.at(row)->setVisible(false);
        channelNameEdits_.at(row)->setVisible(false);
        channelSourceEdits_.at(row)->setVisible(false);
        channelScaleSpins_.at(row)->setVisible(false);
        if (row < channelColorButtons_.size()) {
            channelColorButtons_.at(row)->setVisible(false);
        }
    }
    addChannelButton_->setEnabled(activeChannelCount_ < maxChannelCount_);
    removeChannelButton_->setEnabled(activeChannelCount_ > 1);
    onApplyChannelConfigClicked();
}

void MainWindow::onChannelColorClicked()
{
    auto *button = qobject_cast<QPushButton *>(sender());
    if (button == nullptr) {
        return;
    }

    const int index = button->property("channelIndex").toInt();
    const QColor current = channelColor(index);
    const QColor picked = QColorDialog::getColor(current, this, QString("选择 CH%1 波形颜色").arg(index + 1));
    if (!picked.isValid()) {
        return;
    }

    setChannelColorButton(index, picked);
    onApplyChannelConfigClicked();
}

void MainWindow::onRefreshPortsClicked()
{
    refreshAvailablePorts(true, true);
}

void MainWindow::onSerialMonitorClearClicked()
{
    if (serialMonitorOutput_ == nullptr) {
        return;
    }
    serialMonitorOutput_->clear();
    appendLog("串口监视已清空。");
}

void MainWindow::onSerialMonitorPauseClicked()
{
    serialMonitorPaused_ = !serialMonitorPaused_;
    serialMonitorPauseButton_->setText(serialMonitorPaused_ ? "继续" : "暂停");
    appendLog(serialMonitorPaused_ ? "串口监视已暂停。" : "串口监视已恢复。");
}

void MainWindow::onSerialMonitorFilterChanged(int)
{
    const QString filter = serialMonitorFilterCombo_ != nullptr ? serialMonitorFilterCombo_->currentData().toString() : "ALL";
    appendLog(QString("串口监视过滤: %1").arg(filter));
}

void MainWindow::onControlPageChanged(int index)
{
    activeControlPage_ = index;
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
        registerCache_.clear();
        refreshStatus("状态: 已断开");
        appendLog("连接已断开。");
        return;
    }

    const BusSessionConfig config = buildConfig();
    QString error;
    if (!session_.start(config, simulationModeCheck_->isChecked(), &error)) {
        refreshStatus(QString("状态: 连接失败 (%1)").arg(error));
        appendLog(QString("连接失败: %1").arg(error), "ERROR");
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
    appendLog(QString("连接成功: bus=%1 port=%2 baud=%3 node=%4 mode=%5")
                  .arg(busTypeToString(config.busType))
                  .arg(config.rs485.portName)
                  .arg(config.rs485.baudRate)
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

void MainWindow::onReadInputClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    Command command;
    command.commandCode = 0x04;
    command.index = static_cast<quint16>(addressSpin_->value());
    command.words = {static_cast<quint16>(quantitySpin_->value())};
    executeCommand(command, "读输入寄存器");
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

void MainWindow::onRs485QuickStartClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    const float targetPos = static_cast<float>(valueSpin_->value());

    Command enableCmd;
    enableCmd.commandCode = 0x06;
    enableCmd.index = 0x0202;
    enableCmd.words = {1};
    if (!executeCommand(enableCmd, "联调序列-电机使能")) {
        return;
    }

    Command setPosCmd;
    setPosCmd.commandCode = 0x10;
    setPosCmd.index = 0x0301;
    setPosCmd.words = encodeModbusFloatToWords(targetPos);
    if (!executeCommand(setPosCmd, "联调序列-写目标位置")) {
        return;
    }

    Command moveCmd;
    moveCmd.commandCode = 0x06;
    moveCmd.index = 0x0203;
    moveCmd.words = {1};
    if (!executeCommand(moveCmd, "联调序列-触发运动")) {
        return;
    }

    Command posCmd;
    posCmd.commandCode = 0x04;
    posCmd.index = 0x0101;
    posCmd.words = {2};
    executeCommand(posCmd, "联调序列-读位置");

    Command veloCmd;
    veloCmd.commandCode = 0x04;
    veloCmd.index = 0x0103;
    veloCmd.words = {2};
    executeCommand(veloCmd, "联调序列-读速度");

    Command currCmd;
    currCmd.commandCode = 0x04;
    currCmd.index = 0x0105;
    currCmd.words = {2};
    executeCommand(currCmd, "联调序列-读电流");
}

void MainWindow::onRs485MonitorClicked()
{
    if (!ensureRs485Connected()) {
        return;
    }

    rs485MonitorRunning_ = !rs485MonitorRunning_;
    if (rs485MonitorRunning_) {
        rs485MonitorPhase_ = 0;
        rs485MonitorTimer_.start();
        rs485MonitorButton_->setText("停止RS485监控");
        refreshStatus("状态: RS485 监控中 (位置/速度/电流/状态, 200ms 周期)");
    } else {
        rs485MonitorTimer_.stop();
        rs485MonitorButton_->setText("启动RS485监控");
        refreshStatus("状态: 已停止RS485监控");
    }
}

void MainWindow::onRs485MonitorTick()
{
    Command command;
    switch (rs485MonitorPhase_ % 4) {
    case 0:
        command.commandCode = 0x04;
        command.index = 0x0101;
        command.words = {2};
        executeCommand(command, "RS485监控-位置");
        break;
    case 1:
        command.commandCode = 0x04;
        command.index = 0x0103;
        command.words = {2};
        executeCommand(command, "RS485监控-速度");
        break;
    case 2:
        command.commandCode = 0x04;
        command.index = 0x0105;
        command.words = {2};
        executeCommand(command, "RS485监控-电流");
        break;
    default:
        command.commandCode = 0x03;
        command.index = 0x0001;
        command.words = {1};
        executeCommand(command, "RS485监控-状态");
        break;
    }
    ++rs485MonitorPhase_;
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
    QStringList channelNames;
    const int count = activeChannelCount();
    channelNames.reserve(count);
    for (int i = 0; i < count; ++i) {
        channelNames.push_back(channelDisplayName(i));
    }
    waveformWindow_->configureChannels(channelNames, selectedChannelColors());
    waveformWindow_->show();
    waveformWindow_->raise();
    waveformWindow_->activateWindow();

    // 打开波形窗口后立即刷新一次最近样本，避免用户看到空白页。
    if (hasLastSnapshot_) {
        appendWaveformSamples(lastSnapshot_);
    }
}

void MainWindow::onTelemetryTick()
{
    TelemetrySnapshot snapshot{};
    const bool simulationEnabled = simulationModeCheck_ != nullptr && simulationModeCheck_->isChecked();
    const bool useLiveSession = session_.isRunning() && !simulationEnabled;

    if (simulationEnabled || !session_.isRunning()) {
        snapshot = dataSource_.next();
    } else if (hasLastSnapshot_) {
        snapshot = lastSnapshot_;
    }

    const bool useRs485Cache = useLiveSession
        && static_cast<BusType>(busCombo_->currentData().toInt()) == BusType::Rs485
        && !simulationEnabled;
    if (useRs485Cache) {
        double value = 0.0;
        if (tryDecodeFloatFromCache(registerCache_, 0x0101, &value)) {
            snapshot.positionDeg = value;
        }
        if (tryDecodeFloatFromCache(registerCache_, 0x0103, &value)) {
            snapshot.speedRpm = value;
        }
        if (tryDecodeFloatFromCache(registerCache_, 0x0105, &value)) {
            snapshot.currentA = value;
        }
        if (registerCache_.contains(0x0001)) {
            const bool moveDone = registerCache_.value(0x0001, 0) != 0;
            snapshot.faultActive = !moveDone;
        }
    }
    lastSnapshot_ = snapshot;
    hasLastSnapshot_ = true;
    telemetryLabel_->setText(QString("Telemetry: speed=%1 rpm, position=%2 deg, current=%3 A, fault=%4")
                                 .arg(snapshot.speedRpm, 0, 'f', 1)
                                 .arg(snapshot.positionDeg, 0, 'f', 1)
                                 .arg(snapshot.currentA, 0, 'f', 2)
                                 .arg(snapshot.faultActive ? "ON" : "OFF"));

    speedGauge_->setValue(snapshot.speedRpm);
    positionGauge_->setValue(snapshot.positionDeg);

    appendWaveformSamples(snapshot);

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

int MainWindow::activeChannelCount() const
{
    return qBound(1, activeChannelCount_, maxChannelCount_);
}

QVector<QColor> MainWindow::selectedChannelColors() const
{
    QVector<QColor> colors;
    const int count = activeChannelCount();
    const QVector<QColor> defaults = channelPalette(count);
    colors.reserve(count);
    for (int i = 0; i < count; ++i) {
        QColor c = channelColor(i);
        if (!c.isValid()) {
            c = defaults.at(i);
        }
        colors.push_back(c);
    }
    return colors;
}

QColor MainWindow::channelColor(int channel) const
{
    if (channel < 0 || channel >= channelColorButtons_.size() || channelColorButtons_.at(channel) == nullptr) {
        return {};
    }
    const QString colorHex = channelColorButtons_.at(channel)->property("colorHex").toString();
    const QColor color(colorHex);
    return color.isValid() ? color : QColor();
}

void MainWindow::setChannelColorButton(int channel, const QColor &color)
{
    if (channel < 0 || channel >= channelColorButtons_.size() || channelColorButtons_.at(channel) == nullptr || !color.isValid()) {
        return;
    }

    auto *button = channelColorButtons_.at(channel);
    button->setProperty("colorHex", color.name(QColor::HexRgb));
    button->setText("颜色");
    button->setStyleSheet(channelColorButtonStyle(color));
}

void MainWindow::refreshAvailablePorts(bool keepCurrentSelection, bool appendLogEntry)
{
    if (portCombo_ == nullptr) {
        return;
    }

    const QString previous = portCombo_->currentText().trimmed();
    const QStringList ports = enumerateComPorts();

    // 刷新端口列表时屏蔽信号，避免触发无关槽函数。
    const QSignalBlocker blocker(portCombo_);
    portCombo_->clear();
    for (const QString &port : ports) {
        portCombo_->addItem(port);
    }

    if (ports.isEmpty()) {
        portCombo_->addItem("COM3");
        portCombo_->setCurrentText(previous.isEmpty() ? "COM3" : previous);
    } else if (keepCurrentSelection && !previous.isEmpty()) {
        const int idx = portCombo_->findText(previous, Qt::MatchExactly);
        if (idx >= 0) {
            portCombo_->setCurrentIndex(idx);
        } else {
            portCombo_->setEditText(previous);
        }
    } else {
        portCombo_->setCurrentIndex(0);
    }

    if (appendLogEntry) {
        appendLog(QString("端口刷新完成，检测到 %1 个可用串口。").arg(ports.size()));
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
    config.rs485.portName = portCombo_ != nullptr ? portCombo_->currentText().trimmed() : "COM3";
    int baud = 921600;
    if (baudRateCombo_ != nullptr) {
        baud = baudRateCombo_->currentData().toInt();
        if (baud <= 0) {
            bool ok = false;
            const int typedValue = baudRateCombo_->currentText().toInt(&ok);
            if (ok && typedValue > 0) {
                baud = typedValue;
            }
        }
    }
    config.rs485.baudRate = baud;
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
        appendLog(QString("%1失败: %2").arg(operationName, error), "ERROR");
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
    appendLog(QString("%1成功 words=[%2]").arg(operationName, wordsText), "RX");

    if ((command.commandCode == 0x03 || command.commandCode == 0x04) && !response.words.isEmpty()) {
        for (int i = 0; i < response.words.size(); ++i) {
            const quint16 addr = static_cast<quint16>(command.index + i);
            registerCache_[addr] = response.words.at(i);
        }

        if (command.commandCode == 0x04 && response.words.size() >= 2) {
            const float value = decodeModbusFloatFromWords(response.words.at(0), response.words.at(1));
            if (command.index == 0x0101) {
                appendLog(QString("位置反馈: %1").arg(value, 0, 'f', 4), "RX");
            } else if (command.index == 0x0103) {
                appendLog(QString("速度反馈: %1").arg(value, 0, 'f', 4), "RX");
            } else if (command.index == 0x0105) {
                appendLog(QString("电流反馈(iq): %1").arg(value, 0, 'f', 4), "RX");
            }
        }
    } else if (command.commandCode == 0x06 && !command.words.isEmpty()) {
        registerCache_[command.index] = command.words.first();
    } else if (command.commandCode == 0x10 && !command.words.isEmpty()) {
        for (int i = 0; i < command.words.size(); ++i) {
            const quint16 addr = static_cast<quint16>(command.index + i);
            registerCache_[addr] = command.words.at(i);
        }
    }
    return true;
}

void MainWindow::setModbusControlsEnabled(bool enabled)
{
    readHoldingButton_->setEnabled(enabled);
    readInputButton_->setEnabled(enabled);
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

void MainWindow::appendLog(const QString &message, const QString &level)
{
    if (logOutput_ == nullptr) {
        return;
    }
    const QString ts = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    logOutput_->appendPlainText(QString("[%1] [%2] %3").arg(ts, level, message));
}

void MainWindow::appendSerialFrameLog(const QString &direction, const QByteArray &payload, const QString &message)
{
    if (serialMonitorOutput_ == nullptr) {
        return;
    }
    const QString level = direction.trimmed().toUpper();
    if (serialMonitorPaused_ && level != "ERROR") {
        return;
    }
    const QString selectedFilter = serialMonitorFilterCombo_ != nullptr ? serialMonitorFilterCombo_->currentData().toString() : "ALL";
    if (selectedFilter != "ALL" && selectedFilter != level) {
        return;
    }

    const QString ts = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    QByteArray limitedPayload = payload;
    bool payloadTruncated = false;
    constexpr int kDisplayPayloadLimit = 256;
    if (limitedPayload.size() > kDisplayPayloadLimit) {
        limitedPayload = limitedPayload.left(kDisplayPayloadLimit);
        payloadTruncated = true;
    }
    QString payloadHex = limitedPayload.isEmpty() ? QString() : QString::fromLatin1(limitedPayload.toHex(' ')).toUpper();
    if (payloadTruncated) {
        payloadHex += " ...";
    }
    QString line = QString("[%1] [%2]").arg(ts, level);
    if (!payloadHex.isEmpty()) {
        line += QString(" %1").arg(payloadHex);
    }
    if (!message.isEmpty()) {
        line += QString(" | %1").arg(message);
    }
    serialMonitorOutput_->appendPlainText(line);
}

void MainWindow::appendWaveformSamples(const TelemetrySnapshot &snapshot)
{
    if (waveformWindow_ == nullptr) {
        return;
    }

    QVector<double> values;
    const int count = activeChannelCount();
    values.reserve(count);
    for (int i = 0; i < count; ++i) {
        const QString source = channelSourceEdits_.at(i)->text().trimmed();
        double scale = 1.0;
        if (i < channelScaleSpins_.size() && channelScaleSpins_.at(i) != nullptr) {
            scale = channelScaleSpins_.at(i)->value();
        }
        values.push_back(resolveChannelValue(snapshot, source) * scale);
    }
    waveformWindow_->appendSamples(values);
}

QString MainWindow::channelDisplayName(int channel) const
{
    if (channel < 0 || channel >= channelNameEdits_.size() || channelNameEdits_.at(channel) == nullptr) {
        return QString("CH%1").arg(channel + 1);
    }
    const QString text = channelNameEdits_.at(channel)->text().trimmed();
    return text.isEmpty() ? QString("CH%1").arg(channel + 1) : text;
}

double MainWindow::resolveChannelValue(const TelemetrySnapshot &snapshot, const QString &source) const
{
    const QString key = source.trimmed().toLower();
    if (key == "speed") {
        return snapshot.speedRpm;
    }
    if (key == "position" || key == "pos") {
        return snapshot.positionDeg;
    }
    if (key == "current" || key == "cur") {
        return snapshot.currentA;
    }
    if (key == "fault") {
        return snapshot.faultActive ? 1.0 : 0.0;
    }

    bool ok = false;
    const uint parsed = source.trimmed().toUInt(&ok, 0);
    if (ok && parsed <= 0xFFFF) {
        return static_cast<double>(registerCache_.value(static_cast<quint16>(parsed), 0));
    }
    return 0.0;
}

void MainWindow::toggleControlPage(int pageIndex, const QString &title)
{
    if (controlCard_ == nullptr) {
        return;
    }
    const bool expanded = controlCard_->isVisible() && controlCard_->maximumWidth() > 0;
    if (expanded && activeControlPage_ == pageIndex) {
        hideControlCard();
        return;
    }
    showControlCard(pageIndex, title);
}

void MainWindow::showControlCard(int pageIndex, const QString &title)
{
    if (controlCard_ == nullptr || controlToolBox_ == nullptr || controlCardAnim_ == nullptr) {
        return;
    }
    if (pageIndex >= 0 && pageIndex < controlToolBox_->count()) {
        controlToolBox_->setCurrentIndex(pageIndex);
        controlCardTitle_->setText(title.isEmpty() ? controlToolBox_->itemText(pageIndex) : title);
        activeControlPage_ = pageIndex;
    }

    controlCard_->setVisible(true);
    controlCard_->setMinimumWidth(0);
    if (controlCardAnim_->state() == QAbstractAnimation::Running) {
        controlCardAnim_->stop();
    }
    const int startWidth = qMax(0, controlCard_->maximumWidth());
    controlCardAnim_->setStartValue(startWidth);
    controlCardAnim_->setEndValue(controlCardExpandedWidth_);
    controlCardAnim_->start();
}

void MainWindow::hideControlCard()
{
    if (controlCard_ == nullptr || controlCardAnim_ == nullptr) {
        return;
    }
    if (controlCardAnim_->state() == QAbstractAnimation::Running) {
        controlCardAnim_->stop();
    }
    const int startWidth = qMax(0, controlCard_->maximumWidth());
    if (startWidth == 0) {
        controlCard_->setVisible(false);
        activeControlPage_ = -1;
        return;
    }
    controlCardAnim_->setStartValue(startWidth);
    controlCardAnim_->setEndValue(0);
    controlCardAnim_->start();
}

void MainWindow::onControlCardAnimationFinished()
{
    if (controlCard_ == nullptr) {
        return;
    }
    const int currentWidth = controlCard_->maximumWidth();
    if (currentWidth <= 0) {
        controlCard_->setVisible(false);
        controlCard_->setMaximumWidth(0);
        controlCard_->setMinimumWidth(0);
        activeControlPage_ = -1;
        return;
    }
    controlCard_->setVisible(true);
    controlCard_->setMinimumWidth(0);
}

bool MainWindow::parseTokenU16(const QString &token, quint16 *value) const
{
    bool ok = false;
    const uint parsed = token.toUInt(&ok, 0);
    if (!ok || parsed > 0xFFFF) {
        return false;
    }
    if (value != nullptr) {
        *value = static_cast<quint16>(parsed);
    }
    return true;
}

void MainWindow::executeTextCommand(const QString &line)
{
    const QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return;
    }

    const QString cmd = parts.first().toLower();
    auto usage = [this](const QString &u) { appendLog(QString("指令格式: %1").arg(u), "WARN"); };

    if (cmd == "read" && parts.size() == 3) {
        quint16 addr = 0;
        quint16 count = 0;
        if (!parseTokenU16(parts.at(1), &addr) || !parseTokenU16(parts.at(2), &count)) {
            usage("read <addr> <count>");
            return;
        }
        Command c;
        c.commandCode = 0x03;
        c.index = addr;
        c.words = {count};
        executeCommand(c, "CMD读寄存器");
        return;
    }

    if (cmd == "readi" && parts.size() == 3) {
        quint16 addr = 0;
        quint16 count = 0;
        if (!parseTokenU16(parts.at(1), &addr) || !parseTokenU16(parts.at(2), &count)) {
            usage("readi <addr> <count>");
            return;
        }
        Command c;
        c.commandCode = 0x04;
        c.index = addr;
        c.words = {count};
        executeCommand(c, "CMD读输入寄存器");
        return;
    }

    if (cmd == "write" && parts.size() == 3) {
        quint16 addr = 0;
        quint16 value = 0;
        if (!parseTokenU16(parts.at(1), &addr) || !parseTokenU16(parts.at(2), &value)) {
            usage("write <addr> <value>");
            return;
        }
        Command c;
        c.commandCode = 0x06;
        c.index = addr;
        c.words = {value};
        executeCommand(c, "CMD写单寄存器");
        return;
    }

    if (cmd == "writem" && parts.size() >= 4) {
        quint16 addr = 0;
        if (!parseTokenU16(parts.at(1), &addr)) {
            usage("writem <addr> <v1> <v2> ...");
            return;
        }
        QVector<quint16> values;
        for (int i = 2; i < parts.size(); ++i) {
            quint16 v = 0;
            if (!parseTokenU16(parts.at(i), &v)) {
                usage("writem <addr> <v1> <v2> ...");
                return;
            }
            values.push_back(v);
        }
        Command c;
        c.commandCode = 0x10;
        c.index = addr;
        c.words = values;
        executeCommand(c, "CMD写多寄存器");
        return;
    }

    if (cmd == "m1state") {
        Command c;
        c.commandCode = 0x03;
        c.index = 0x0001;
        c.words = {1};
        executeCommand(c, "CMD读M1状态");
        return;
    }

    if (cmd == "m1pos") {
        Command c;
        c.commandCode = 0x04;
        c.index = 0x0101;
        c.words = {2};
        executeCommand(c, "CMD读M1位置");
        return;
    }

    if (cmd == "m1velo") {
        Command c;
        c.commandCode = 0x04;
        c.index = 0x0103;
        c.words = {2};
        executeCommand(c, "CMD读M1速度");
        return;
    }

    if (cmd == "m1curr") {
        Command c;
        c.commandCode = 0x04;
        c.index = 0x0105;
        c.words = {2};
        executeCommand(c, "CMD读M1电流");
        return;
    }

    if (cmd == "motor" && parts.size() == 2) {
        quint16 enable = 0;
        if (!parseTokenU16(parts.at(1), &enable) || enable > 1) {
            usage("motor <0|1>");
            return;
        }
        Command c;
        c.commandCode = 0x06;
        c.index = 0x0202;
        c.words = {enable};
        executeCommand(c, "CMD电机使能");
        return;
    }

    if (cmd == "move" && parts.size() == 2) {
        quint16 trigger = 0;
        if (!parseTokenU16(parts.at(1), &trigger) || trigger > 1) {
            usage("move <0|1>");
            return;
        }
        Command c;
        c.commandCode = 0x06;
        c.index = 0x0203;
        c.words = {trigger};
        executeCommand(c, "CMD运动触发");
        return;
    }

    if (cmd == "setposf" && parts.size() == 2) {
        bool ok = false;
        const float target = parts.at(1).toFloat(&ok);
        if (!ok) {
            usage("setposf <float>");
            return;
        }
        Command c;
        c.commandCode = 0x10;
        c.index = 0x0301;
        c.words = encodeModbusFloatToWords(target);
        executeCommand(c, "CMD写目标位置(float)");
        return;
    }

    if (cmd == "setvelof" && parts.size() == 2) {
        bool ok = false;
        const float target = parts.at(1).toFloat(&ok);
        if (!ok) {
            usage("setvelof <float>");
            return;
        }
        Command c;
        c.commandCode = 0x10;
        c.index = 0x0303;
        c.words = encodeModbusFloatToWords(target);
        executeCommand(c, "CMD写目标速度(float)");
        return;
    }

    if (cmd == "canread" && parts.size() == 3) {
        quint16 index = 0;
        quint16 sub = 0;
        if (!parseTokenU16(parts.at(1), &index) || !parseTokenU16(parts.at(2), &sub)) {
            usage("canread <index> <sub>");
            return;
        }
        Command c;
        c.commandCode = 0x40;
        c.index = index;
        c.words = {sub};
        executeCommand(c, "CMD CAN SDO读");
        return;
    }

    if (cmd == "canwrite" && parts.size() == 4) {
        quint16 index = 0;
        quint16 sub = 0;
        quint16 value = 0;
        if (!parseTokenU16(parts.at(1), &index) || !parseTokenU16(parts.at(2), &sub) || !parseTokenU16(parts.at(3), &value)) {
            usage("canwrite <index> <sub> <value>");
            return;
        }
        Command c;
        c.commandCode = 0x23;
        c.index = index;
        c.words = {sub, value};
        executeCommand(c, "CMD CAN SDO写");
        return;
    }

    if (cmd == "canrpdo" && parts.size() == 2) {
        quint16 value = 0;
        if (!parseTokenU16(parts.at(1), &value)) {
            usage("canrpdo <value>");
            return;
        }
        Command c;
        c.commandCode = 0x20;
        c.index = 0x1600;
        c.words = {value};
        executeCommand(c, "CMD CAN RPDO写");
        return;
    }

    if (cmd == "cantpdo") {
        Command c;
        c.commandCode = 0x1A;
        c.index = 0x1A00;
        executeCommand(c, "CMD CAN TPDO读");
        return;
    }

    if (cmd == "heartbeat") {
        Command c;
        c.commandCode = 0x70;
        c.index = 0x1017;
        executeCommand(c, "CMD Heartbeat");
        return;
    }

    if (cmd == "emcy" && parts.size() == 2) {
        quint16 code = 0;
        if (!parseTokenU16(parts.at(1), &code)) {
            usage("emcy <code>");
            return;
        }
        Command c;
        c.commandCode = 0x81;
        c.index = 0x1001;
        c.words = {code};
        executeCommand(c, "CMD 注入EMCY");
        return;
    }

    if (cmd == "emcyread") {
        Command c;
        c.commandCode = 0x80;
        c.index = 0x1003;
        executeCommand(c, "CMD 读取EMCY");
        return;
    }

    if (cmd == "nmt" && parts.size() == 2) {
        quint16 state = 0;
        if (!parseTokenU16(parts.at(1), &state)) {
            usage("nmt <state>");
            return;
        }
        Command c;
        c.commandCode = 0x01;
        c.index = 0x0000;
        c.words = {state};
        executeCommand(c, "CMD NMT");
        return;
    }

    appendLog("未知指令，点击帮助图标查看示例。", "WARN");
}
