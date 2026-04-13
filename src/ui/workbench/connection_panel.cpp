#include "ui/workbench/connection_panel.h"

#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

ConnectionPanel::ConnectionPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("connectionPanel");
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Connection", this));

    auto *form = new QFormLayout();
    statusLabel_ = new QLabel("Offline", this);
    form->addRow("Status", statusLabel_);
    layout->addLayout(form);
    layout->addStretch();
}

void ConnectionPanel::setStatusText(const QString &status)
{
    if (statusLabel_ != nullptr) {
        statusLabel_->setText(status);
    }
}
