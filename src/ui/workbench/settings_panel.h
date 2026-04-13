#pragma once

#include <QWidget>

class QLabel;
class QComboBox;

class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPanel(QWidget *parent = nullptr);

    void setThemeSelection(const QString &themeId, const QString &accentId);

signals:
    void themeSelectionChanged(const QString &themeId, const QString &accentId);
    void saveWorkspaceRequested();
    void loadWorkspaceRequested();
    void resetWorkspaceRequested();

private:
    void emitThemeSelection();

    QComboBox *themeCombo_{nullptr};
    QComboBox *accentCombo_{nullptr};
    QLabel *huadaoPreview_{nullptr};
};
