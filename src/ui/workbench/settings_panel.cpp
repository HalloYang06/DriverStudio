#include "ui/workbench/settings_panel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/theme_manager.h"

SettingsPanel::SettingsPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("settingsPanel");
    auto *layout = new QVBoxLayout(this);

    auto *themeRow = new QHBoxLayout();
    themeCombo_ = new QComboBox(this);
    themeCombo_->setObjectName("themeCombo");
    for (const QString &themeId : availableThemeIds()) {
        themeCombo_->addItem(themeId, themeId);
    }

    accentCombo_ = new QComboBox(this);
    accentCombo_->setObjectName("accentCombo");
    for (const QString &accentId : availableAccentIds()) {
        accentCombo_->addItem(accentId, accentId);
    }
    themeRow->addWidget(new QLabel("Theme", this));
    themeRow->addWidget(themeCombo_);
    themeRow->addWidget(new QLabel("Accent", this));
    themeRow->addWidget(accentCombo_);
    layout->addLayout(themeRow);

    huadaoPreview_ = new QLabel(this);
    huadaoPreview_->setObjectName("huadaoPreview");
    huadaoPreview_->setPixmap(QPixmap(":/icons/huadao.jpg").scaledToWidth(160, Qt::SmoothTransformation));
    layout->addWidget(huadaoPreview_);

    auto *workspaceRow = new QHBoxLayout();
    auto *saveButton = new QPushButton("Save Workspace", this);
    auto *loadButton = new QPushButton("Load Workspace", this);
    auto *resetButton = new QPushButton("Reset Workspace", this);
    workspaceRow->addWidget(saveButton);
    workspaceRow->addWidget(loadButton);
    workspaceRow->addWidget(resetButton);
    workspaceRow->addStretch();
    layout->addLayout(workspaceRow);
    layout->addStretch();

    connect(themeCombo_, &QComboBox::currentIndexChanged, this, [this](int) { emitThemeSelection(); });
    connect(accentCombo_, &QComboBox::currentIndexChanged, this, [this](int) { emitThemeSelection(); });
    connect(saveButton, &QPushButton::clicked, this, &SettingsPanel::saveWorkspaceRequested);
    connect(loadButton, &QPushButton::clicked, this, &SettingsPanel::loadWorkspaceRequested);
    connect(resetButton, &QPushButton::clicked, this, &SettingsPanel::resetWorkspaceRequested);
}

void SettingsPanel::setThemeSelection(const QString &themeId, const QString &accentId)
{
    const int themeIndex = themeCombo_->findData(themeId);
    if (themeIndex >= 0) {
        themeCombo_->setCurrentIndex(themeIndex);
    }

    const int accentIndex = accentCombo_->findData(accentId);
    if (accentIndex >= 0) {
        accentCombo_->setCurrentIndex(accentIndex);
    }
}

void SettingsPanel::emitThemeSelection()
{
    emit themeSelectionChanged(themeCombo_->currentData().toString(), accentCombo_->currentData().toString());
}
