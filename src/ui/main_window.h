#pragma once

#include <QByteArray>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>

#include "service/session_service.h"
#include "service/simulation_data_source.h"

class DashboardCanvas;
class GaugeWidget;
class StateLampWidget;
class WaveformWindow;
class QToolBox;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onPortClicked();
    void onConfigClicked();
    void onMonitorClicked();
    void onLogsClicked();
    void onRunClicked();
    void onStopClicked();
    void onStatusClicked();
    void onHelpClicked();

    void onConnectClicked();

    void onReadHoldingClicked();
    void onReadInputClicked();
    void onWriteSingleClicked();
    void onWriteMultipleClicked();
    void onRs485QuickStartClicked();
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

    void onThemeChanged(int index);
    void onSaveWorkspaceClicked();
    void onLoadWorkspaceClicked();
    void onResetWorkspaceClicked();
    void onOpenWaveformClicked();
    void onSendCommandClicked();
    void onClearLogClicked();
    void onApplyChannelConfigClicked();
    void onAddChannelClicked();
    void onRemoveChannelClicked();
    void onChannelColorClicked();
    void onRefreshPortsClicked();
    void onSerialMonitorClearClicked();
    void onSerialMonitorPauseClicked();
    void onSerialMonitorFilterChanged(int index);
    void onControlPageChanged(int index);
    void onControlCardAnimationFinished();

    void onTelemetryTick();

private:
    BusSessionConfig buildConfig() const;
    bool ensureRs485Connected() const;
    bool ensureCanConnected() const;
    bool executeCommand(const Command &command, const QString &operationName);
    void setModbusControlsEnabled(bool enabled);
    void setCanControlsEnabled(bool enabled);
    void applyTheme(const QString &themeId);
    void refreshStatus(const QString &message);
    void appendLog(const QString &message, const QString &level = "INFO");
    void appendSerialFrameLog(const QString &direction, const QByteArray &payload, const QString &message = QString());
    void appendWaveformSamples(const TelemetrySnapshot &snapshot);
    QString channelDisplayName(int channel) const;
    double resolveChannelValue(const TelemetrySnapshot &snapshot, const QString &source) const;
    void refreshAvailablePorts(bool keepCurrentSelection = true, bool appendLogEntry = true);
    int activeChannelCount() const;
    QVector<QColor> selectedChannelColors() const;
    QColor channelColor(int channel) const;
    void setChannelColorButton(int channel, const QColor &color);
    void toggleControlPage(int pageIndex, const QString &title);
    void showControlCard(int pageIndex, const QString &title = QString());
    void hideControlCard();
    bool parseTokenU16(const QString &token, quint16 *value) const;
    void executeTextCommand(const QString &line);

    SessionService session_{};
    SimulationDataSource dataSource_{};

    QLabel *phaseLabel_{nullptr};
    QLabel *statusLabel_{nullptr};
    QLabel *telemetryLabel_{nullptr};
    QLabel *responseLabel_{nullptr};

    QComboBox *busCombo_{nullptr};
    QComboBox *portCombo_{nullptr};
    QPushButton *refreshPortsButton_{nullptr};
    QComboBox *baudRateCombo_{nullptr};
    QCheckBox *simulationModeCheck_{nullptr};
    QSpinBox *nodeIdSpin_{nullptr};
    QPushButton *connectButton_{nullptr};

    QSpinBox *addressSpin_{nullptr};
    QSpinBox *quantitySpin_{nullptr};
    QSpinBox *valueSpin_{nullptr};
    QPushButton *readHoldingButton_{nullptr};
    QPushButton *readInputButton_{nullptr};
    QPushButton *writeSingleButton_{nullptr};
    QPushButton *writeMultipleButton_{nullptr};
    QPushButton *rs485QuickStartButton_{nullptr};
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

    QToolBox *controlToolBox_{nullptr};
    QComboBox *themeCombo_{nullptr};
    QPushButton *saveWorkspaceButton_{nullptr};
    QPushButton *loadWorkspaceButton_{nullptr};
    QPushButton *resetWorkspaceButton_{nullptr};
    QPushButton *openWaveformButton_{nullptr};
    QLabel *workspacePathLabel_{nullptr};
    DashboardCanvas *dashboardCanvas_{nullptr};

    GaugeWidget *speedGauge_{nullptr};
    GaugeWidget *positionGauge_{nullptr};
    StateLampWidget *stateLamp_{nullptr};
    QProgressBar *faultBar_{nullptr};
    WaveformWindow *waveformWindow_{nullptr};
    QPushButton *applyChannelConfigButton_{nullptr};
    QPushButton *addChannelButton_{nullptr};
    QPushButton *removeChannelButton_{nullptr};
    QGridLayout *channelGridLayout_{nullptr};
    QVector<QLabel *> channelRowLabels_{};
    QVector<QPushButton *> channelColorButtons_{};
    QVector<QLineEdit *> channelNameEdits_{};
    QVector<QLineEdit *> channelSourceEdits_{};
    QVector<QDoubleSpinBox *> channelScaleSpins_{};

    QWidget *controlCard_{nullptr};
    QLabel *controlCardTitle_{nullptr};
    QPushButton *controlCardCloseButton_{nullptr};
    QPropertyAnimation *controlCardAnim_{nullptr};
    int controlCardExpandedWidth_{520};
    QLabel *statusConnectedValue_{nullptr};
    QLabel *statusBusValue_{nullptr};
    QLabel *statusHealthValue_{nullptr};
    QLabel *statusThemeValue_{nullptr};

    QToolButton *portButton_{nullptr};
    QToolButton *configButton_{nullptr};
    QToolButton *helpButton_{nullptr};
    QToolButton *logsButton_{nullptr};
    QToolButton *monitorButton_{nullptr};
    QToolButton *runButton_{nullptr};
    QToolButton *statusButton_{nullptr};
    QToolButton *stopButton_{nullptr};

    QPlainTextEdit *logOutput_{nullptr};
    QLineEdit *commandInput_{nullptr};
    QPushButton *sendCommandButton_{nullptr};
    QPushButton *clearLogButton_{nullptr};
    QPlainTextEdit *serialMonitorOutput_{nullptr};
    QComboBox *serialMonitorFilterCombo_{nullptr};
    QPushButton *serialMonitorPauseButton_{nullptr};
    QPushButton *serialMonitorClearButton_{nullptr};
    QWidget *serialMonitorPanel_{nullptr};
    QWidget *logPanel_{nullptr};
    int activeControlPage_{-1};
    bool serialMonitorPaused_{false};
    int serialMonitorMaxLines_{3000};
    int maxChannelCount_{12};
    int activeChannelCount_{6};
    QMap<quint16, quint16> registerCache_{};
    TelemetrySnapshot lastSnapshot_{};
    bool hasLastSnapshot_{false};

    QString currentThemeId_{"engineering"};
    QString workspacePath_;

    QTimer telemetryTimer_{};
    QTimer rs485MonitorTimer_{};
    QTimer canMonitorTimer_{};
    bool rs485MonitorRunning_{false};
    bool canMonitorRunning_{false};
    int rs485MonitorPhase_{0};
};
