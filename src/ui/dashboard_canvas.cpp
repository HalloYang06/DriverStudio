#include "ui/dashboard_canvas.h"

#include <QPainter>

#include "ui/dashboard_panel.h"

DashboardCanvas::DashboardCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(360);
    setAutoFillBackground(true);
}

DashboardPanel *DashboardCanvas::addPanel(const QString &panelId,
                                          const QString &title,
                                          QWidget *content,
                                          const QRect &initialGeometry)
{
    if (panels_.contains(panelId)) {
        return panels_.value(panelId);
    }

    auto *panel = new DashboardPanel(panelId, title, this);
    panel->setGridSize(gridSize_);
    panel->setContentWidget(content);
    panel->setGeometry(initialGeometry);
    panel->show();

    panels_.insert(panelId, panel);
    defaultGeometries_.insert(panelId, initialGeometry);
    return panel;
}

QVector<PanelState> DashboardCanvas::panelStates() const
{
    QVector<PanelState> states;
    for (auto it = panels_.cbegin(); it != panels_.cend(); ++it) {
        PanelState state;
        state.id = it.key();
        state.geometry = it.value()->geometry();
        state.visible = it.value()->isVisible();
        states.push_back(state);
    }
    return states;
}

void DashboardCanvas::applyPanelStates(const QVector<PanelState> &states)
{
    for (const PanelState &state : states) {
        if (!panels_.contains(state.id)) {
            continue;
        }

        DashboardPanel *panel = panels_.value(state.id);
        panel->setVisible(state.visible);
        panel->setGeometry(state.geometry);
    }
}

void DashboardCanvas::resetToDefaultLayout()
{
    for (auto it = panels_.begin(); it != panels_.end(); ++it) {
        it.value()->setVisible(true);
        it.value()->setGeometry(defaultGeometries_.value(it.key()));
    }
}

void DashboardCanvas::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setPen(QPen(QColor(58, 80, 107, 70), 1));

    for (int x = 0; x < width(); x += gridSize_) {
        painter.drawLine(x, 0, x, height());
    }
    for (int y = 0; y < height(); y += gridSize_) {
        painter.drawLine(0, y, width(), y);
    }
}
