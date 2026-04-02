#include "ui/dashboard_canvas.h"

#include <QLinearGradient>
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
    QLinearGradient gradient(rect().topLeft(), rect().bottomLeft());
    gradient.setColorAt(0.0, QColor(11, 15, 16, 210));
    gradient.setColorAt(1.0, QColor(17, 24, 28, 185));
    painter.fillRect(rect(), gradient);
}
