#include <QtTest>

#include "core/bus_session_config.h"
#include "core/canopen_codec.h"
#include "core/modbus_rtu_codec.h"
#include "factory/transport_factory.h"
#include "motor/modbus_motor_protocol_profile.h"
#include "protocol/canopen_adapter.h"
#include "protocol/modbus_rtu_adapter.h"
#include "service/motor_control_service.h"
#include "service/session_service.h"
#include "service/justfloat_stream_parser.h"
#include "transport/simulated_transport.h"
#include "ui/main_window.h"
#include "ui/theme_manager.h"
#include "ui/waveform_channel_model.h"
#include "ui/waveform_workspace.h"
#include "ui/workbench/motor_control_panel.h"
#include "ui/workbench/settings_panel.h"
#include "ui/workspace_state.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QLineEdit>
#include <QMap>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolButton>

class BusSessionConfigTest : public QObject {
    Q_OBJECT

private slots:
    void roundTripShouldKeepCoreFields();
    void fromJsonShouldRejectInvalidNodeId();
};

void BusSessionConfigTest::roundTripShouldKeepCoreFields()
{
    BusSessionConfig config;
    config.busType = BusType::Can;
    config.nodeId = 7;
    config.requestTimeoutMs = 450;
    config.retryCount = 3;
    config.autoReconnect = false;
    config.can.channel = "can1";

    QString error;
    const auto parsed = BusSessionConfig::fromJson(config.toJson(), &error);

    QVERIFY2(parsed.has_value(), qPrintable(error));
    QCOMPARE(parsed->busType, BusType::Can);
    QCOMPARE(parsed->nodeId, 7);
    QCOMPARE(parsed->requestTimeoutMs, 450);
    QCOMPARE(parsed->retryCount, 3);
    QCOMPARE(parsed->autoReconnect, false);
    QCOMPARE(parsed->can.channel, QString("can1"));
}

void BusSessionConfigTest::fromJsonShouldRejectInvalidNodeId()
{
    QJsonObject json;
    json["busType"] = "RS485";
    json["nodeId"] = 0;

    QString error;
    const auto parsed = BusSessionConfig::fromJson(json, &error);

    QVERIFY(!parsed.has_value());
    QVERIFY(error.contains("nodeId"));
}

class TransportFactoryTest : public QObject {
    Q_OBJECT

private slots:
    void createShouldReturnSimulationTransportInSimulationMode();
    void createShouldReturnSpecificTransportWhenSimulationDisabled();
};

void TransportFactoryTest::createShouldReturnSimulationTransportInSimulationMode()
{
    auto transport = TransportFactory::create(BusType::Rs485, true);

    QVERIFY(transport != nullptr);
    QVERIFY(dynamic_cast<SimulatedTransport *>(transport.get()) != nullptr);
}

void TransportFactoryTest::createShouldReturnSpecificTransportWhenSimulationDisabled()
{
    auto rs485Transport = TransportFactory::create(BusType::Rs485, false);
    auto canTransport = TransportFactory::create(BusType::Can, false);

    QVERIFY(rs485Transport != nullptr);
    QVERIFY(canTransport != nullptr);
    QVERIFY(dynamic_cast<SimulatedTransport *>(rs485Transport.get()) == nullptr);
    QVERIFY(dynamic_cast<SimulatedTransport *>(canTransport.get()) == nullptr);
}

class ModbusRtuAdapterTest : public QObject {
    Q_OBJECT

private slots:
    void buildReadRequestShouldIncludeExpectedCrc();
    void buildInputReadRequestShouldIncludeValidCrc();
    void parseReadResponseShouldDecodeWords();
    void parseInputReadResponseShouldDecodeWords();
    void parseExceptionShouldMapError();
};

void ModbusRtuAdapterTest::buildReadRequestShouldIncludeExpectedCrc()
{
    ModbusRtuAdapter adapter;

    Command command;
    command.nodeId = 0x01;
    command.commandCode = 0x03;
    command.index = 0x0000;
    command.words = {0x000A};

    const ByteBuffer frame = adapter.buildRequest(command);
    QCOMPARE(QString(frame.toHex().toUpper()), QString("01030000000AC5CD"));
}

void ModbusRtuAdapterTest::buildInputReadRequestShouldIncludeValidCrc()
{
    ModbusRtuAdapter adapter;

    Command command;
    command.nodeId = 0x01;
    command.commandCode = 0x04;
    command.index = 0x0101;
    command.words = {0x0002};

    const ByteBuffer frame = adapter.buildRequest(command);
    QVERIFY(!frame.isEmpty());
    QCOMPARE(static_cast<quint8>(frame.at(0)), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame.at(1)), static_cast<quint8>(0x04));
    QVERIFY(modbusHasValidCrc(frame));
}

void ModbusRtuAdapterTest::parseReadResponseShouldDecodeWords()
{
    ModbusRtuAdapter adapter;

    ByteBuffer response;
    response.append(static_cast<char>(0x01));
    response.append(static_cast<char>(0x03));
    response.append(static_cast<char>(0x04));
    response.append(static_cast<char>(0x00));
    response.append(static_cast<char>(0x0A));
    response.append(static_cast<char>(0x01));
    response.append(static_cast<char>(0x02));
    modbusAppendCrc(&response);

    const ProtocolResponse parsed = adapter.parseResponse(response);
    QVERIFY(parsed.success);
    QCOMPARE(parsed.words.size(), 2);
    QCOMPARE(parsed.words.at(0), static_cast<quint16>(10));
    QCOMPARE(parsed.words.at(1), static_cast<quint16>(0x0102));
}

void ModbusRtuAdapterTest::parseInputReadResponseShouldDecodeWords()
{
    ModbusRtuAdapter adapter;

    ByteBuffer response;
    response.append(static_cast<char>(0x01));
    response.append(static_cast<char>(0x04));
    response.append(static_cast<char>(0x04));
    response.append(static_cast<char>(0x42));
    response.append(static_cast<char>(0x48));
    response.append(static_cast<char>(0x00));
    response.append(static_cast<char>(0x00));
    modbusAppendCrc(&response);

    const ProtocolResponse parsed = adapter.parseResponse(response);
    QVERIFY(parsed.success);
    QCOMPARE(parsed.words.size(), 2);
    QCOMPARE(parsed.words.at(0), static_cast<quint16>(0x4248));
    QCOMPARE(parsed.words.at(1), static_cast<quint16>(0x0000));
}

void ModbusRtuAdapterTest::parseExceptionShouldMapError()
{
    ModbusRtuAdapter adapter;

    ByteBuffer response;
    response.append(static_cast<char>(0x01));
    response.append(static_cast<char>(0x83));
    response.append(static_cast<char>(0x02));
    modbusAppendCrc(&response);

    const ProtocolResponse parsed = adapter.parseResponse(response);
    QVERIFY(!parsed.success);
    QCOMPARE(parsed.errorCode, 0x02);
    QVERIFY(parsed.errorMessage.contains("非法数据地址"));
}

class CanopenAdapterTest : public QObject {
    Q_OBJECT

private slots:
    void buildRequestShouldGenerateParseableFrame();
    void parseResponseShouldDecodeWords();
    void parseErrorResponseShouldMapMessage();
};

void CanopenAdapterTest::buildRequestShouldGenerateParseableFrame()
{
    CanopenAdapter adapter;

    Command command;
    command.nodeId = 2;
    command.commandCode = 0x40;
    command.index = 0x2000;
    command.words = {0x0000};

    const ByteBuffer raw = adapter.buildRequest(command);
    QVERIFY(!raw.isEmpty());

    CanopenWireFrame frame;
    QString error;
    QVERIFY2(parseCanopenFrame(raw, 0xCA, &frame, &error), qPrintable(error));
    QCOMPARE(frame.nodeId, static_cast<quint8>(2));
    QCOMPARE(frame.commandCode, static_cast<quint8>(0x40));
    QCOMPARE(frame.index, static_cast<quint16>(0x2000));
    QCOMPARE(frame.words, QVector<quint16>({0x0000}));
}

void CanopenAdapterTest::parseResponseShouldDecodeWords()
{
    CanopenAdapter adapter;

    CanopenWireFrame frame;
    frame.nodeId = 2;
    frame.commandCode = 0x1A;
    frame.status = 0;
    frame.index = 0x1A00;
    frame.words = {1500, 45, 50, 0};

    const ByteBuffer raw = buildCanopenFrame(0xCB, frame);
    const ProtocolResponse parsed = adapter.parseResponse(raw);

    QVERIFY(parsed.success);
    QCOMPARE(parsed.functionCode, static_cast<quint8>(0x1A));
    QCOMPARE(parsed.words.size(), 4);
    QCOMPARE(parsed.words.at(0), static_cast<quint16>(1500));
}

void CanopenAdapterTest::parseErrorResponseShouldMapMessage()
{
    CanopenAdapter adapter;

    CanopenWireFrame frame;
    frame.nodeId = 2;
    frame.commandCode = 0x40;
    frame.status = 0x10;
    frame.index = 0x9999;

    const ByteBuffer raw = buildCanopenFrame(0xCB, frame);
    const ProtocolResponse parsed = adapter.parseResponse(raw);

    QVERIFY(!parsed.success);
    QCOMPARE(parsed.errorCode, 0x10);
    QVERIFY(parsed.errorMessage.contains("对象不存在"));
}

class SimulatedTransportTest : public QObject {
    Q_OBJECT

private slots:
    void receiveShouldTimeoutWhenQueueIsEmpty();
};

void SimulatedTransportTest::receiveShouldTimeoutWhenQueueIsEmpty()
{
    SimulatedTransport transport;
    BusSessionConfig config;
    config.busType = BusType::Can;
    QVERIFY(transport.open(config));

    QString error;
    const auto buffer = transport.receive(1, &error);

    QVERIFY(!buffer.has_value());
    QVERIFY(!error.isEmpty());
}

class Rs485SessionLoopTest : public QObject {
    Q_OBJECT

private slots:
    void readWriteReadShouldFormClosedLoop();
    void writeMultipleShouldUpdateConsecutiveRegisters();
};

void Rs485SessionLoopTest::readWriteReadShouldFormClosedLoop()
{
    BusSessionConfig config;
    config.busType = BusType::Rs485;
    config.nodeId = 1;

    SessionService service;
    QString error;
    QVERIFY2(service.start(config, true, &error), qPrintable(error));

    Command write;
    write.commandCode = 0x06;
    write.index = 0x2000;
    write.words = {2222};

    ProtocolResponse writeResp;
    QVERIFY2(service.sendCommand(write, &writeResp, &error), qPrintable(error));
    QVERIFY(writeResp.success);

    Command read;
    read.commandCode = 0x03;
    read.index = 0x2000;
    read.words = {1};

    ProtocolResponse readResp;
    QVERIFY2(service.sendCommand(read, &readResp, &error), qPrintable(error));
    QVERIFY(readResp.success);
    QCOMPARE(readResp.words.size(), 1);
    QCOMPARE(readResp.words.first(), static_cast<quint16>(2222));
}

void Rs485SessionLoopTest::writeMultipleShouldUpdateConsecutiveRegisters()
{
    BusSessionConfig config;
    config.busType = BusType::Rs485;
    config.nodeId = 1;

    SessionService service;
    QString error;
    QVERIFY2(service.start(config, true, &error), qPrintable(error));

    Command write;
    write.commandCode = 0x10;
    write.index = 0x2100;
    write.words = {11, 22, 33};

    ProtocolResponse writeResp;
    QVERIFY2(service.sendCommand(write, &writeResp, &error), qPrintable(error));
    QVERIFY(writeResp.success);

    Command read;
    read.commandCode = 0x03;
    read.index = 0x2100;
    read.words = {3};

    ProtocolResponse readResp;
    QVERIFY2(service.sendCommand(read, &readResp, &error), qPrintable(error));
    QVERIFY(readResp.success);
    QCOMPARE(readResp.words, QVector<quint16>({11, 22, 33}));
}

class CanSessionLoopTest : public QObject {
    Q_OBJECT

private slots:
    void nmtSdoPdoAndEmcyShouldFormClosedLoop();
    void missingObjectShouldReturnMappedError();
};

void CanSessionLoopTest::nmtSdoPdoAndEmcyShouldFormClosedLoop()
{
    BusSessionConfig config;
    config.busType = BusType::Can;
    config.nodeId = 2;

    SessionService service;
    QString error;
    QVERIFY2(service.start(config, true, &error), qPrintable(error));

    Command nmt;
    nmt.commandCode = 0x01;
    nmt.index = 0x0000;
    nmt.words = {1};
    ProtocolResponse nmtResp;
    QVERIFY2(service.sendCommand(nmt, &nmtResp, &error), qPrintable(error));
    QCOMPARE(nmtResp.words.first(), static_cast<quint16>(1));

    Command writeSdo;
    writeSdo.commandCode = 0x23;
    writeSdo.index = 0x3000;
    writeSdo.words = {0, 555};
    ProtocolResponse writeResp;
    QVERIFY2(service.sendCommand(writeSdo, &writeResp, &error), qPrintable(error));

    Command readSdo;
    readSdo.commandCode = 0x40;
    readSdo.index = 0x3000;
    readSdo.words = {0};
    ProtocolResponse readResp;
    QVERIFY2(service.sendCommand(readSdo, &readResp, &error), qPrintable(error));
    QCOMPARE(readResp.words.size(), 2);
    QCOMPARE(readResp.words.at(1), static_cast<quint16>(555));

    Command rpdo;
    rpdo.commandCode = 0x20;
    rpdo.index = 0x1600;
    rpdo.words = {1500};
    ProtocolResponse rpdoResp;
    QVERIFY2(service.sendCommand(rpdo, &rpdoResp, &error), qPrintable(error));

    Command tpdo;
    tpdo.commandCode = 0x1A;
    tpdo.index = 0x1A00;
    ProtocolResponse tpdoResp;
    QVERIFY2(service.sendCommand(tpdo, &tpdoResp, &error), qPrintable(error));
    QVERIFY(tpdoResp.words.size() >= 4);
    QVERIFY(tpdoResp.words.at(0) >= 1500);

    Command inject;
    inject.commandCode = 0x81;
    inject.index = 0x1001;
    inject.words = {0x2310};
    ProtocolResponse injectResp;
    QVERIFY2(service.sendCommand(inject, &injectResp, &error), qPrintable(error));

    Command readEmcy;
    readEmcy.commandCode = 0x80;
    readEmcy.index = 0x1003;
    ProtocolResponse emcyResp;
    QVERIFY2(service.sendCommand(readEmcy, &emcyResp, &error), qPrintable(error));
    QCOMPARE(emcyResp.words.first(), static_cast<quint16>(0x2310));

    ProtocolResponse emcyResp2;
    error.clear();
    QVERIFY(!service.sendCommand(readEmcy, &emcyResp2, &error));
    QVERIFY(error.contains("EMCY"));
}

void CanSessionLoopTest::missingObjectShouldReturnMappedError()
{
    BusSessionConfig config;
    config.busType = BusType::Can;
    config.nodeId = 2;

    SessionService service;
    QString error;
    QVERIFY2(service.start(config, true, &error), qPrintable(error));

    Command readSdo;
    readSdo.commandCode = 0x40;
    readSdo.index = 0x9999;
    readSdo.words = {0};

    ProtocolResponse response;
    QVERIFY(!service.sendCommand(readSdo, &response, &error));
    QVERIFY(error.contains("对象不存在"));
}

class ModbusMotorProtocolProfileTest : public QObject {
    Q_OBJECT

private slots:
    void startMotionShouldBuildExpectedWriteSequence();
    void readTuningShouldDecodeCentralizedRegisterBlock();
};

void ModbusMotorProtocolProfileTest::startMotionShouldBuildExpectedWriteSequence()
{
    ModbusMotorProtocolProfile profile;

    MotorMotionCommand motion;
    motion.mode = MotorControlMode::Position;
    motion.targetPositionDeg = 90.0;
    motion.targetSpeedRpm = 320.0;
    motion.targetCurrentA = 1.5;
    motion.acceleration = 600.0;
    motion.deceleration = 500.0;
    motion.runTimeMs = 1500.0;

    const QVector<Command> commands = profile.buildStartMotion(motion, 1);
    QCOMPARE(commands.size(), 6);
    QCOMPARE(commands.at(0).index, static_cast<quint16>(0x0301));
    QCOMPARE(commands.at(1).index, static_cast<quint16>(0x0303));
    QCOMPARE(commands.at(2).index, static_cast<quint16>(0x0305));
    QCOMPARE(commands.back().index, static_cast<quint16>(0x0203));
}

void ModbusMotorProtocolProfileTest::readTuningShouldDecodeCentralizedRegisterBlock()
{
    QMap<quint16, quint16> cache{
        {0x0401, 0x3F80}, {0x0402, 0x0000},
        {0x0403, 0x4000}, {0x0404, 0x0000},
        {0x0405, 0x4040}, {0x0406, 0x0000},
        {0x0411, 0x3FC0}, {0x0412, 0x0000},
        {0x0413, 0x4020}, {0x0414, 0x0000},
        {0x0415, 0x4060}, {0x0416, 0x0000},
        {0x0421, 0x4080}, {0x0422, 0x0000},
        {0x0423, 0x40A0}, {0x0424, 0x0000},
        {0x0425, 0x40C0}, {0x0426, 0x0000},
    };

    ModbusMotorProtocolProfile profile;
    const ThreeLoopTuning tuning = profile.decodeTuning(cache);

    QCOMPARE(tuning.currentKp, 1.0);
    QCOMPARE(tuning.speedKi, 2.5);
    QCOMPARE(tuning.positionAccelerationFeedforward, 6.0);
}

class MotorControlServiceTest : public QObject {
    Q_OBJECT

private slots:
    void startMotionShouldRoundTripThroughSimulation();
};

void MotorControlServiceTest::startMotionShouldRoundTripThroughSimulation()
{
    BusSessionConfig config;
    config.busType = BusType::Rs485;
    config.nodeId = 1;

    SessionService session;
    QString error;
    QVERIFY2(session.start(config, true, &error), qPrintable(error));

    MotorControlService service(&session);
    MotorMotionCommand motion;
    motion.mode = MotorControlMode::Position;
    motion.targetPositionDeg = 180.0;
    motion.targetSpeedRpm = 400.0;
    motion.targetCurrentA = 2.0;
    motion.acceleration = 800.0;
    motion.deceleration = 800.0;
    motion.runTimeMs = 500.0;

    QVERIFY2(service.startMotion(motion, &error), qPrintable(error));

    MotorTelemetry telemetry;
    QVERIFY2(service.refreshTelemetry(&telemetry, &error), qPrintable(error));
    QVERIFY(telemetry.moving);
}

class JustFloatStreamParserTest : public QObject {
    Q_OBJECT

private slots:
    void pushBytesShouldParseFloatFrameWithFooter();
    void appendFrameShouldGrowChannelModelBeyondSix();
    void exportCsvShouldIncludeVisibleChannelHeaders();
};

void JustFloatStreamParserTest::pushBytesShouldParseFloatFrameWithFooter()
{
    JustFloatStreamParser parser;

    QByteArray frame;
    const float values[] = {1.0f, 2.5f, -3.0f};
    frame.append(reinterpret_cast<const char *>(&values[0]), 4);
    frame.append(reinterpret_cast<const char *>(&values[1]), 4);
    frame.append(reinterpret_cast<const char *>(&values[2]), 4);
    frame.append(QByteArray::fromHex("0000807F"));

    const auto parsed = parser.pushBytes(frame);
    QVERIFY(parsed.has_value());
    QCOMPARE(parsed->size(), 3);
    QCOMPARE(parsed->at(0), 1.0f);
    QCOMPARE(parsed->at(1), 2.5f);
    QCOMPARE(parsed->at(2), -3.0f);
}

void JustFloatStreamParserTest::appendFrameShouldGrowChannelModelBeyondSix()
{
    WaveformChannelModel model;
    model.resetToDefaultChannels();
    model.appendFrame({1, 2, 3, 4, 5, 6, 7, 8});

    QCOMPARE(model.channelCount(), 8);
    QCOMPARE(model.channelName(6), QString("CH7"));
    QCOMPARE(model.channelName(7), QString("CH8"));
}

void JustFloatStreamParserTest::exportCsvShouldIncludeVisibleChannelHeaders()
{
    WaveformChannelModel model;
    model.resetToDefaultChannels();
    model.setChannelVisible(1, false);
    model.appendFrame({10, 20, 30, 40, 50, 60});

    const QByteArray csv = model.exportCsv();
    QVERIFY(csv.startsWith("sample,CH1,CH3,CH4,CH5,CH6"));
    QVERIFY(!csv.contains(",CH2,"));
}

class MotorControlPanelTest : public QObject {
    Q_OBJECT

private slots:
    void capabilitiesShouldDisableUnsupportedActions();
    void tuningPageShouldExposeThreeTabs();
};

void MotorControlPanelTest::capabilitiesShouldDisableUnsupportedActions()
{
    MotorControlPanel panel;
    MotorCapabilities capabilities;
    capabilities.supportsSetZero = false;
    capabilities.supportsClearFault = false;

    panel.setCapabilities(capabilities);

    auto *setZeroButton = panel.findChild<QPushButton *>("setZeroButton");
    auto *clearFaultButton = panel.findChild<QPushButton *>("clearFaultButton");
    QVERIFY(setZeroButton != nullptr);
    QVERIFY(clearFaultButton != nullptr);
    QVERIFY(!setZeroButton->isEnabled());
    QVERIFY(!clearFaultButton->isEnabled());
}

void MotorControlPanelTest::tuningPageShouldExposeThreeTabs()
{
    MotorControlPanel panel;
    auto *tabs = panel.findChild<QTabWidget *>("motorControlTabs");
    QVERIFY(tabs != nullptr);
    QCOMPARE(tabs->tabText(0), QString("鏉╂劕濮╅崨鎴掓姢"));
    QCOMPARE(tabs->tabText(1), QString("娑撳骞嗛崣鍌涙殶"));
    QCOMPARE(tabs->tabText(2), QString("閸欏倹鏆熸０鍕啎"));
}

class SettingsPanelTest : public QObject {
    Q_OBJECT

private slots:
    void accentSelectorShouldExposeApprovedPalette();
};

void SettingsPanelTest::accentSelectorShouldExposeApprovedPalette()
{
    SettingsPanel panel;
    auto *accentCombo = panel.findChild<QComboBox *>("accentCombo");
    QVERIFY(accentCombo != nullptr);
    QCOMPARE(accentCombo->count(), 4);
    QCOMPARE(accentCombo->itemData(0).toString(), QString("green"));
}

class MainWindowWorkbenchTest : public QObject {
    Q_OBJECT

private slots:
    void clickingWorkbenchIconShouldShowOnlyMatchingPanel();
    void workspaceSaveLoadShouldRestoreAccentAndActiveWorkbench();
};

void MainWindowWorkbenchTest::clickingWorkbenchIconShouldShowOnlyMatchingPanel()
{
    MainWindow window;
    window.show();

    auto *motorButton = window.findChild<QToolButton *>("navMotorControlButton");
    auto *diagnosticsButton = window.findChild<QToolButton *>("navDiagnosticsButton");
    auto *motorPanel = window.findChild<QWidget *>("motorControlPanel");
    auto *diagnosticsPanel = window.findChild<QWidget *>("diagnosticsPanel");

    QVERIFY(motorButton != nullptr);
    QVERIFY(diagnosticsButton != nullptr);
    QVERIFY(motorPanel != nullptr);
    QVERIFY(diagnosticsPanel != nullptr);

    QTest::mouseClick(motorButton, Qt::LeftButton);
    QVERIFY(motorPanel->isVisible());
    QVERIFY(!diagnosticsPanel->isVisible());

    QTest::mouseClick(diagnosticsButton, Qt::LeftButton);
    QVERIFY(!motorPanel->isVisible());
    QVERIFY(diagnosticsPanel->isVisible());
}

void MainWindowWorkbenchTest::workspaceSaveLoadShouldRestoreAccentAndActiveWorkbench()
{
    MainWindow window;
    window.activateWorkbenchForTest("diagnostics");
    window.applyThemeSelectionForTest("engineering", "blue");

    const WorkspaceSnapshot snapshot = window.captureWorkspaceSnapshotForTest();
    QCOMPARE(snapshot.activeWorkbench, QString("diagnostics"));
    QCOMPARE(snapshot.accentId, QString("blue"));
}

class FinalWorkbenchRegressionTest : public QObject {
    Q_OBJECT

private slots:
    void diagnosticsShouldOwnTextCommandEntry();
    void waveformWorkspaceShouldSwitchToJustFloatMode();
};

void FinalWorkbenchRegressionTest::diagnosticsShouldOwnTextCommandEntry()
{
    MainWindow window;
    window.show();

    auto *motorCommandInput = window.findChild<QLineEdit *>("motorCommandInput");
    auto *diagnosticCommandInput = window.findChild<QLineEdit *>("diagnosticCommandInput");

    QVERIFY(motorCommandInput == nullptr);
    QVERIFY(diagnosticCommandInput != nullptr);
}

void FinalWorkbenchRegressionTest::waveformWorkspaceShouldSwitchToJustFloatMode()
{
    WaveformWorkspace workspace;
    workspace.show();

    auto *sourceCombo = workspace.findChild<QComboBox *>("waveformSourceCombo");
    QVERIFY(sourceCombo != nullptr);
    sourceCombo->setCurrentIndex(1);
    QCOMPARE(sourceCombo->currentData().toString(), QString("justfloat"));
}

class WorkspaceStateTest : public QObject {
    Q_OBJECT

private slots:
    void saveAndLoadShouldRoundTrip();
    void loadInvalidWorkspaceShouldFail();
};

void WorkspaceStateTest::saveAndLoadShouldRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    WorkspaceSnapshot snapshot;
    snapshot.themeId = "engineering";
    snapshot.accentId = "orange";
    snapshot.activeWorkbench = "motor_control";
    snapshot.panels = {
        {"speed_gauge", QRect(10, 20, 200, 150), true},
        {"trend", QRect(40, 60, 300, 180), false},
    };

    const QString path = tempDir.filePath("workspace.json");
    QString error;
    QVERIFY2(saveWorkspaceToFile(path, snapshot, &error), qPrintable(error));

    const auto loaded = loadWorkspaceFromFile(path, &error);
    QVERIFY2(loaded.has_value(), qPrintable(error));
    QCOMPARE(loaded->themeId, QString("engineering"));
    QCOMPARE(loaded->accentId, QString("orange"));
    QCOMPARE(loaded->activeWorkbench, QString("motor_control"));
    QCOMPARE(loaded->panels.size(), 2);
    QCOMPARE(loaded->panels.at(0).id, QString("speed_gauge"));
    QCOMPARE(loaded->panels.at(1).visible, false);
}

void WorkspaceStateTest::loadInvalidWorkspaceShouldFail()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString path = tempDir.filePath("broken.json");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("{\"themeId\":\"engineering\",\"panels\":[]}");
    file.close();

    QString error;
    const auto loaded = loadWorkspaceFromFile(path, &error);
    QVERIFY(!loaded.has_value());
    QVERIFY(!error.isEmpty());
}

class ThemeManagerTest : public QObject {
    Q_OBJECT

private slots:
    void themeTokensShouldContainRequiredFields();
    void styleSheetShouldContainPrimaryColor();
    void accentPaletteShouldOverridePrimaryColor();
};

void ThemeManagerTest::themeTokensShouldContainRequiredFields()
{
    const QStringList ids = availableThemeIds();
    QVERIFY(ids.contains("light"));
    QVERIFY(ids.contains("dark"));
    QVERIFY(ids.contains("engineering"));

    const ThemeTokens engineering = themeTokens("engineering");
    QVERIFY(!engineering.colorPrimary.isEmpty());
    QVERIFY(!engineering.colorWarn.isEmpty());
    QVERIFY(!engineering.colorError.isEmpty());
    QVERIFY(!engineering.bgSurface.isEmpty());
    QVERIFY(!engineering.fontFamily.isEmpty());
}

void ThemeManagerTest::styleSheetShouldContainPrimaryColor()
{
    const ThemeTokens tokens = themeTokens("light");
    const QString sheet = buildAppStyleSheet(tokens);
    QVERIFY(sheet.contains(tokens.colorPrimary));
    QVERIFY(sheet.contains(tokens.bgSurface));
}

void ThemeManagerTest::accentPaletteShouldOverridePrimaryColor()
{
    QVERIFY(availableAccentIds().contains("orange"));

    const ThemeTokens tokens = themeTokens("engineering", "orange");
    QCOMPARE(tokens.colorPrimary, QString("#FF9F1C"));
    QVERIFY(buildAppStyleSheet(tokens).contains("#FF9F1C"));
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    int status = 0;

    {
        BusSessionConfigTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        TransportFactoryTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        ModbusRtuAdapterTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        CanopenAdapterTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        SimulatedTransportTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        Rs485SessionLoopTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        CanSessionLoopTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        ModbusMotorProtocolProfileTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        MotorControlServiceTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        JustFloatStreamParserTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        MotorControlPanelTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        SettingsPanelTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        MainWindowWorkbenchTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        FinalWorkbenchRegressionTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        WorkspaceStateTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }
    {
        ThemeManagerTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }

    return status;
}

#include "test_main.moc"
