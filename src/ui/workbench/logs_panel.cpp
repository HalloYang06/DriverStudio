#include "ui/workbench/logs_panel.h"

#include <QPlainTextEdit>
#include <QVBoxLayout>

LogsPanel::LogsPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("logsPanel");
    auto *layout = new QVBoxLayout(this);
    logOutput_ = new QPlainTextEdit(this);
    logOutput_->setReadOnly(true);
    layout->addWidget(logOutput_, 1);
}

void LogsPanel::appendLogLine(const QString &line)
{
    if (logOutput_ != nullptr) {
        logOutput_->appendPlainText(line);
    }
}
