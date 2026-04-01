#include <QtTest>

#include "core/bus_session_config.h"
#include "factory/transport_factory.h"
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

class SimulatedTransportTest : public QObject {
    Q_OBJECT

private slots:
    void openSendReceiveShouldWork();
    void receiveShouldTimeoutWhenQueueIsEmpty();
};

void SimulatedTransportTest::openSendReceiveShouldWork()
{
    SimulatedTransport transport;
    BusSessionConfig config;
    config.busType = BusType::Rs485;

    QVERIFY(transport.open(config));
    QVERIFY(transport.send(ByteBuffer("01030000")));

    auto buffer = transport.receive(1);
    QVERIFY(buffer.has_value());
    QVERIFY(buffer->startsWith("SIM_ACK:RS485"));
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
        SimulatedTransportTest tc;
        status |= QTest::qExec(&tc, argc, argv);
    }

    return status;
}

#include "test_main.moc"

