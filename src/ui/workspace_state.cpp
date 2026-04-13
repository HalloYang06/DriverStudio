#include "ui/workspace_state.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

namespace {

bool fail(const QString &message, QString *error)
{
    if (error != nullptr) {
        *error = message;
    }
    return false;
}

QJsonObject rectToJson(const QRect &rect)
{
    QJsonObject obj;
    obj["x"] = rect.x();
    obj["y"] = rect.y();
    obj["w"] = rect.width();
    obj["h"] = rect.height();
    return obj;
}

QRect rectFromJson(const QJsonObject &obj)
{
    return {obj.value("x").toInt(), obj.value("y").toInt(), obj.value("w").toInt(), obj.value("h").toInt()};
}

} // namespace

QJsonObject workspaceToJson(const WorkspaceSnapshot &snapshot)
{
    QJsonObject root;
    root["themeId"] = snapshot.themeId;
    root["accentId"] = snapshot.accentId;
    root["activeWorkbench"] = snapshot.activeWorkbench;

    QJsonArray panels;
    for (const PanelState &panel : snapshot.panels) {
        QJsonObject obj;
        obj["id"] = panel.id;
        obj["visible"] = panel.visible;
        obj["geometry"] = rectToJson(panel.geometry);
        panels.push_back(obj);
    }

    root["panels"] = panels;
    return root;
}

std::optional<WorkspaceSnapshot> workspaceFromJson(const QJsonObject &json, QString *error)
{
    WorkspaceSnapshot snapshot;
    snapshot.themeId = json.value("themeId").toString("engineering");
    snapshot.accentId = json.value("accentId").toString("green");
    snapshot.activeWorkbench = json.value("activeWorkbench").toString("connection");

    const QJsonArray panels = json.value("panels").toArray();
    for (const QJsonValue &value : panels) {
        if (!value.isObject()) {
            return std::nullopt;
        }

        const QJsonObject obj = value.toObject();
        PanelState panel;
        panel.id = obj.value("id").toString();
        panel.visible = obj.value("visible").toBool(true);
        panel.geometry = rectFromJson(obj.value("geometry").toObject());

        if (panel.id.isEmpty() || panel.geometry.width() <= 0 || panel.geometry.height() <= 0) {
            return std::nullopt;
        }
        snapshot.panels.push_back(panel);
    }

    if (snapshot.panels.isEmpty()) {
        return std::nullopt;
    }
    return snapshot;
}

bool saveWorkspaceToFile(const QString &filePath, const WorkspaceSnapshot &snapshot, QString *error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return fail(QString("无法写入工作区文件: %1").arg(file.errorString()), error);
    }

    const QJsonDocument doc(workspaceToJson(snapshot));
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

std::optional<WorkspaceSnapshot> loadWorkspaceFromFile(const QString &filePath, QString *error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        fail(QString("无法读取工作区文件: %1").arg(file.errorString()), error);
        return std::nullopt;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        fail(QString("工作区 JSON 解析失败: %1").arg(parseError.errorString()), error);
        return std::nullopt;
    }

    auto snapshot = workspaceFromJson(doc.object(), error);
    if (!snapshot.has_value()) {
        fail("工作区内容无效", error);
    }
    return snapshot;
}
