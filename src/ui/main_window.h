#pragma once

#include <QMainWindow>
#include <QString>

#include "service/motor_control_service.h"
#include "service/session_service.h"
#include "ui/workbench/workbench_ids.h"
#include "ui/workspace_state.h"

class ConnectionPanel;
class DiagnosticsPanel;
class LogsPanel;
class MotorControlPanel;
class QStackedWidget;
class QToolButton;
class SettingsPanel;
class WaveformWorkspace;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    QString activeWorkbenchId() const;
    WorkspaceSnapshot captureWorkspaceSnapshotForTest() const;
    void activateWorkbenchForTest(const QString &workbenchId);
    void applyThemeSelectionForTest(const QString &themeId, const QString &accentId);

private:
    void activateWorkbench(const QString &workbenchId);
    void applyTheme(const QString &themeId, const QString &accentId);
    void bindWorkbenchSignals();
    void refreshMotorTelemetry();

    SessionService session_{};
    MotorControlService motorControl_{&session_};
    QString currentThemeId_{"engineering"};
    QString currentAccentId_{"green"};
    QString activeWorkbenchId_{WorkbenchIds::kConnection};

    QStackedWidget *centerStack_{nullptr};
    QStackedWidget *rightPanelStack_{nullptr};
    QToolButton *connectionButton_{nullptr};
    QToolButton *motorControlButton_{nullptr};
    QToolButton *waveformButton_{nullptr};
    QToolButton *diagnosticsButton_{nullptr};
    QToolButton *logsButton_{nullptr};
    QToolButton *settingsButton_{nullptr};

    ConnectionPanel *connectionPanel_{nullptr};
    MotorControlPanel *motorControlPanel_{nullptr};
    WaveformWorkspace *waveformWorkspace_{nullptr};
    DiagnosticsPanel *diagnosticsPanel_{nullptr};
    LogsPanel *logsPanel_{nullptr};
    SettingsPanel *settingsPanel_{nullptr};
};
