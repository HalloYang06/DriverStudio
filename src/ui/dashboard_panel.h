#pragma once

#include <QFrame>

class QLabel;
class QSizeGrip;

class DashboardPanel : public QFrame {
    Q_OBJECT

public:
    explicit DashboardPanel(const QString &panelId, const QString &title, QWidget *parent = nullptr);

    QString panelId() const;
    void setContentWidget(QWidget *content);
    void setGridSize(int gridSize);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void snapToGrid();

    QString panelId_;
    QWidget *contentHost_{nullptr};
    QLabel *titleLabel_{nullptr};
    QSizeGrip *sizeGrip_{nullptr};
    bool dragging_{false};
    QPoint dragOffset_;
    int gridSize_{12};
};
