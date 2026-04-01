#include <QtTest>

#include "core/bus_session_config.h"
#include "core/modbus_rtu_codec.h"
#include "factory/transport_factory.h"
#include "protocol/modbus_rtu_adapter.h"
#include "service/session_service.h"
#include "transport/simulated_transport.h"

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
    auto parsed = BusSessionConfig::fromJson(config.toJson(), &error);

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
    auto parsed = BusSessionConfig::fromJson(json, &error);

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
    void parseReadResponseShouldDecodeWords();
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

class SimulatedTransportTest : public QObject {
    Q_OBJECT

private slots:
    void canOpenSendReceiveShouldWork();
    void receiveShouldTimeoutWhenQueueIsEmpty();
};

void SimulatedTransportTest::canOpenSendReceiveShouldWork()
{
    SimulatedTransport transport;
    BusSessionConfig config;
    config.busType = BusType::Can;

    QVERIFY(transport.open(config));
    QVERIFY(transport.send(ByteBuffer("01030000")));

    auto buffer = transport.receive(1);
    QVERIFY(buffer.has_value());
    QVERIFY(buffer->startsWith("SIM_ACK:CAN"));
    QCOMPARE(transport.pendingFrameCount(), 0);
}

void SimulatedTransportTest::receiveShouldTimeoutWhenQueueIsEmpty()
{
    SimulatedTransport transport;
    BusSessionConfig config;
    config.busType = BusType::Can;
    QVERIFY(transport.open(config));

    QString error;
    auto buffer = transport.receive(1, &error);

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

int main(int argc, char **argv)
{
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
        SimulatedTransportTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }

    {
        Rs485SessionLoopTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }

    return status;
}

#include "test_main.moc"
