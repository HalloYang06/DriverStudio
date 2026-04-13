#include "ui/workbench/diagnostics_panel.h"

#include <QByteArray>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

DiagnosticsPanel::DiagnosticsPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("diagnosticsPanel");
    auto *layout = new QVBoxLayout(this);
    serialMonitorOutput_ = new QPlainTextEdit(this);
    serialMonitorOutput_->setReadOnly(true);
    layout->addWidget(serialMonitorOutput_, 1);

    commandInput_ = new QLineEdit(this);
    commandInput_->setObjectName("diagnosticCommandInput");
    commandInput_->setPlaceholderText("Text command / raw diagnostic note");
    layout->addWidget(commandInput_);
    connect(commandInput_, &QLineEdit::returnPressed, this, [this]() {
        emit textCommandSubmitted(commandInput_->text());
        commandInput_->clear();
    });
}

void DiagnosticsPanel::appendFrame(const QString &direction, const QByteArray &payload, const QString &message)
{
    if (serialMonitorOutput_ != nullptr) {
        serialMonitorOutput_->appendPlainText(QString("[%1] %2 %3").arg(direction, QString(payload.toHex(' ')), message));
    }
}

void DiagnosticsPanel::appendSerialLog(const QString &line)
{
    if (serialMonitorOutput_ != nullptr) {
        serialMonitorOutput_->appendPlainText(line);
    }
}
