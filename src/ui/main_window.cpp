#include "ui/main_window.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QSize>
#include <QStackedWidget>
#include <QStatusBar>
#include <QToolButton>
#include <QVBoxLayout>

#include "ui/theme_manager.h"
#include "ui/waveform_workspace.h"
#include "ui/workbench/connection_panel.h"
#include "ui/workbench/diagnostics_panel.h"
#include "ui/workbench/logs_panel.h"
#include "ui/workbench/motor_control_panel.h"
#include "ui/workbench/settings_panel.h"

namespace {

QToolButton *createWorkbenchButton(const QString &objectName,
                                   const QString &iconPath,
                                   const QString &text,
                                   QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setObjectName(objectName);
    button->setIcon(QIcon(iconPath));
    button->setIconSize(QSize(28, 28));
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setText(text);
    button->setMinimumSize(82, 68);
    button->setCheckable(true);
    button->setAutoRaise(true);
    return button;
}

QWidget *createDashboardPlaceholder(QWidget *parent)
{
    auto *page = new QWidget(parent);
    auto *layout = new QVBoxLayout(page);
    auto *title = new QLabel("Motor Workbench", page);
    title->setObjectName("workbenchTitle");
    auto *hint = new QLabel("Select a workbench from the left navigation.", page);
    hint->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(hint);
    layout->addStretch();
    return page;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setObjectName("mainWindow");
    setWindowTitle("Driver Studio - Motor Workbench");
    resize(1320, 860);

    auto *central = new QWidget(this);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *leftPane = new QWidget(central);
    leftPane->setObjectName("leftNavigation");
    auto *leftLayout = new QVBoxLayout(leftPane);
    leftLayout->setContentsMargins(6, 8, 6, 8);
    leftLayout->setSpacing(6);

    connectionButton_ = createWorkbenchButton("navConnectionButton", ":/icons/com.png", "Connection", leftPane);
    motorControlButton_ = createWorkbenchButton("navMotorControlButton", ":/icons/control.png", "Motor", leftPane);
    waveformButton_ = createWorkbenchButton("navWaveformButton", ":/icons/monitor.png", "Waveform", leftPane);
    diagnosticsButton_ = createWorkbenchButton("navDiagnosticsButton", ":/icons/config.png", "Diagnostics", leftPane);
    logsButton_ = createWorkbenchButton("navLogsButton", ":/icons/logs.png", "Logs", leftPane);
    settingsButton_ = createWorkbenchButton("navSettingsButton", ":/icons/status.png", "Settings", leftPane);

    leftLayout->addWidget(connectionButton_);
    leftLayout->addWidget(motorControlButton_);
    leftLayout->addWidget(waveformButton_);
    leftLayout->addWidget(diagnosticsButton_);
    leftLayout->addWidget(logsButton_);
    leftLayout->addWidget(settingsButton_);
    leftLayout->addStretch();
    root->addWidget(leftPane);

    centerStack_ = new QStackedWidget(central);
    centerStack_->setObjectName("centerWorkbenchStack");
    centerStack_->addWidget(createDashboardPlaceholder(centerStack_));
    waveformWorkspace_ = new WaveformWorkspace(centerStack_);
    waveformWorkspace_->setObjectName("waveformWorkspace");
    centerStack_->addWidget(waveformWorkspace_);
    root->addWidget(centerStack_, 1);

    rightPanelStack_ = new QStackedWidget(central);
    rightPanelStack_->setObjectName("rightPanelStack");
    connectionPanel_ = new ConnectionPanel(rightPanelStack_);
    motorControlPanel_ = new MotorControlPanel(rightPanelStack_);
    diagnosticsPanel_ = new DiagnosticsPanel(rightPanelStack_);
    logsPanel_ = new LogsPanel(rightPanelStack_);
    settingsPanel_ = new SettingsPanel(rightPanelStack_);
    rightPanelStack_->addWidget(connectionPanel_);
    rightPanelStack_->addWidget(motorControlPanel_);
    rightPanelStack_->addWidget(diagnosticsPanel_);
    rightPanelStack_->addWidget(logsPanel_);
    rightPanelStack_->addWidget(settingsPanel_);
    root->addWidget(rightPanelStack_);

    setCentralWidget(central);
    statusBar()->showMessage("Ready");

    connect(connectionButton_, &QToolButton::clicked, this, [this]() { activateWorkbench(WorkbenchIds::kConnection); });
    connect(motorControlButton_, &QToolButton::clicked, this, [this]() { activateWorkbench(WorkbenchIds::kMotorControl); });
    connect(waveformButton_, &QToolButton::clicked, this, [this]() { activateWorkbench(WorkbenchIds::kWaveform); });
    connect(diagnosticsButton_, &QToolButton::clicked, this, [this]() { activateWorkbench(WorkbenchIds::kDiagnostics); });
    connect(logsButton_, &QToolButton::clicked, this, [this]() { activateWorkbench(WorkbenchIds::kLogs); });
    connect(settingsButton_, &QToolButton::clicked, this, [this]() { activateWorkbench(WorkbenchIds::kSettings); });

    bindWorkbenchSignals();
    applyTheme(currentThemeId_, currentAccentId_);
    activateWorkbench(activeWorkbenchId_);
}

QString MainWindow::activeWorkbenchId() const
{
    return activeWorkbenchId_;
}

WorkspaceSnapshot MainWindow::captureWorkspaceSnapshotForTest() const
{
    WorkspaceSnapshot snapshot;
    snapshot.themeId = currentThemeId_;
    snapshot.accentId = currentAccentId_;
    snapshot.activeWorkbench = activeWorkbenchId_;
    snapshot.panels = {
        {"focused_shell", QRect(0, 0, qMax(1, width()), qMax(1, height())), true},
    };
    return snapshot;
}

void MainWindow::activateWorkbenchForTest(const QString &workbenchId)
{
    activateWorkbench(workbenchId);
}

void MainWindow::applyThemeSelectionForTest(const QString &themeId, const QString &accentId)
{
    applyTheme(themeId, accentId);
}

void MainWindow::activateWorkbench(const QString &workbenchId)
{
    activeWorkbenchId_ = workbenchId;

    const bool waveformMode = workbenchId == WorkbenchIds::kWaveform;
    centerStack_->setCurrentIndex(waveformMode ? 1 : 0);

    QWidget *targetPanel = settingsPanel_;
    if (workbenchId == WorkbenchIds::kConnection) {
        targetPanel = connectionPanel_;
    } else if (workbenchId == WorkbenchIds::kMotorControl) {
        targetPanel = motorControlPanel_;
        refreshMotorTelemetry();
    } else if (workbenchId == WorkbenchIds::kDiagnostics) {
        targetPanel = diagnosticsPanel_;
    } else if (workbenchId == WorkbenchIds::kLogs) {
        targetPanel = logsPanel_;
    }
    rightPanelStack_->setCurrentWidget(targetPanel);

    const QVector<QToolButton *> buttons = {
        connectionButton_,
        motorControlButton_,
        waveformButton_,
        diagnosticsButton_,
        logsButton_,
        settingsButton_,
    };
    const QVector<QString> ids = {
        WorkbenchIds::kConnection,
        WorkbenchIds::kMotorControl,
        WorkbenchIds::kWaveform,
        WorkbenchIds::kDiagnostics,
        WorkbenchIds::kLogs,
        WorkbenchIds::kSettings,
    };
    for (int i = 0; i < buttons.size(); ++i) {
        buttons.at(i)->setChecked(ids.at(i) == workbenchId);
    }
}

void MainWindow::applyTheme(const QString &themeId, const QString &accentId)
{
    currentThemeId_ = themeId;
    currentAccentId_ = accentId;
    if (settingsPanel_ != nullptr) {
        settingsPanel_->setThemeSelection(themeId, accentId);
    }
    qApp->setStyleSheet(buildAppStyleSheet(themeTokens(themeId, accentId)));
}

void MainWindow::bindWorkbenchSignals()
{
    connect(settingsPanel_, &SettingsPanel::themeSelectionChanged, this, [this](const QString &themeId, const QString &accentId) {
        applyTheme(themeId, accentId);
    });

    connect(motorControlPanel_, &MotorControlPanel::quickActionRequested, this, [this](MotorQuickAction action) {
        QString error;
        if (!motorControl_.applyQuickAction(action, &error)) {
            statusBar()->showMessage(error);
            return;
        }
        refreshMotorTelemetry();
    });

    connect(motorControlPanel_, &MotorControlPanel::startMotionRequested, this, [this](const MotorMotionCommand &motion) {
        QString error;
        if (!motorControl_.startMotion(motion, &error)) {
            statusBar()->showMessage(error);
            return;
        }
        refreshMotorTelemetry();
    });

    connect(motorControlPanel_, &MotorControlPanel::stopMotionRequested, this, [this]() {
        QString error;
        if (!motorControl_.stopMotion(&error)) {
            statusBar()->showMessage(error);
            return;
        }
        refreshMotorTelemetry();
    });

    connect(motorControlPanel_, &MotorControlPanel::tuningReadRequested, this, [this]() {
        ThreeLoopTuning tuning;
        QString error;
        if (!motorControl_.readTuning(&tuning, &error)) {
            statusBar()->showMessage(error);
            return;
        }
        motorControlPanel_->setTuning(tuning);
    });

    connect(motorControlPanel_, &MotorControlPanel::tuningApplyRequested, this, [this](const ThreeLoopTuning &tuning) {
        QString error;
        if (!motorControl_.applyTuning(tuning, &error)) {
            statusBar()->showMessage(error);
            return;
        }
        statusBar()->showMessage("Motor tuning applied");
    });
}

void MainWindow::refreshMotorTelemetry()
{
    MotorTelemetry telemetry;
    QString error;
    if (!motorControl_.refreshTelemetry(&telemetry, &error)) {
        return;
    }
    motorControlPanel_->setTelemetry(telemetry);
    waveformWorkspace_->appendDeviceSamples({telemetry.speedRpm, telemetry.positionDeg, telemetry.currentA});
}
