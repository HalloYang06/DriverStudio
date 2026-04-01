#pragma once

#include <QHash>
#include <QWidget>

#include "ui/workspace_state.h"

class DashboardPanel;

class DashboardCanvas : public QWidget {
    Q_OBJECT

public:
    explicit DashboardCanvas(QWidget *parent = nullptr);

    DashboardPanel *addPanel(const QString &panelId,
                             const QString &title,
                             QWidget *content,
                             const QRect &initialGeometry);
    QVector<PanelState> panelStates() const;
    void applyPanelStates(const QVector<PanelState> &states);
    void resetToDefaultLayout();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int gridSize_{12};
    QHash<QString, DashboardPanel *> panels_;
    QHash<QString, QRect> defaultGeometries_;
};
