#pragma once

#include <optional>

#include <QJsonObject>
#include <QRect>
#include <QString>
#include <QVector>

struct PanelState {
    QString id;
    QRect geometry;
    bool visible{true};
};

struct WorkspaceSnapshot {
    QString themeId;
    QString accentId{"green"};
    QString activeWorkbench{"connection"};
    QVector<PanelState> panels;
};

QJsonObject workspaceToJson(const WorkspaceSnapshot &snapshot);
std::optional<WorkspaceSnapshot> workspaceFromJson(const QJsonObject &json, QString *error = nullptr);

bool saveWorkspaceToFile(const QString &filePath, const WorkspaceSnapshot &snapshot, QString *error = nullptr);
std::optional<WorkspaceSnapshot> loadWorkspaceFromFile(const QString &filePath, QString *error = nullptr);
