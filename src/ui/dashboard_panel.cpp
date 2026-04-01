#include "ui/dashboard_panel.h"

#include <QLabel>
#include <QLayout>
#include <QMouseEvent>
#include <QSizeGrip>
#include <QVBoxLayout>

DashboardPanel::DashboardPanel(const QString &panelId, const QString &title, QWidget *parent)
    : QFrame(parent), panelId_(panelId)
{
    setFrameShape(QFrame::StyledPanel);
    setObjectName(QString("panel_%1").arg(panelId));
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("QFrame { border: 1px solid #3A506B; border-radius: 6px; }");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 6, 8, 8);
    layout->setSpacing(4);

    titleLabel_ = new QLabel(title, this);
    titleLabel_->setStyleSheet("font-weight: bold;");
    layout->addWidget(titleLabel_);

    contentHost_ = new QWidget(this);
    contentHost_->setObjectName("contentHost");
    auto *hostLayout = new QVBoxLayout(contentHost_);
    hostLayout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(contentHost_, 1);

    sizeGrip_ = new QSizeGrip(this);
    sizeGrip_->setFixedSize(16, 16);
}

QString DashboardPanel::panelId() const
{
    return panelId_;
}

void DashboardPanel::setContentWidget(QWidget *content)
{
    auto *hostLayout = contentHost_->layout();
    while (hostLayout->count() > 0) {
        QLayoutItem *item = hostLayout->takeAt(0);
        if (item->widget() != nullptr) {
            item->widget()->setParent(nullptr);
        }
        delete item;
    }
    if (content != nullptr) {
        content->setParent(contentHost_);
        hostLayout->addWidget(content);
    }
}

void DashboardPanel::setGridSize(int gridSize)
{
    gridSize_ = qMax(4, gridSize);
}

void DashboardPanel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && event->position().y() <= 28) {
        dragging_ = true;
        dragOffset_ = event->position().toPoint();
        event->accept();
        return;
    }
    QFrame::mousePressEvent(event);
}

void DashboardPanel::mouseMoveEvent(QMouseEvent *event)
{
    if (!dragging_ || parentWidget() == nullptr) {
        QFrame::mouseMoveEvent(event);
        return;
    }

    QPoint target = mapToParent(event->position().toPoint() - dragOffset_);
    target.setX(qBound(0, target.x(), parentWidget()->width() - width()));
    target.setY(qBound(0, target.y(), parentWidget()->height() - height()));
    move(target);
    event->accept();
}

void DashboardPanel::mouseReleaseEvent(QMouseEvent *event)
{
    if (dragging_ && event->button() == Qt::LeftButton) {
        dragging_ = false;
        snapToGrid();
        event->accept();
        return;
    }
    QFrame::mouseReleaseEvent(event);
}

void DashboardPanel::resizeEvent(QResizeEvent *event)
{
    QFrame::resizeEvent(event);
    sizeGrip_->move(width() - sizeGrip_->width(), height() - sizeGrip_->height());
}

void DashboardPanel::snapToGrid()
{
    if (parentWidget() == nullptr) {
        return;
    }

    QPoint target = pos();
    target.setX((target.x() + gridSize_ / 2) / gridSize_ * gridSize_);
    target.setY((target.y() + gridSize_ / 2) / gridSize_ * gridSize_);
    target.setX(qBound(0, target.x(), parentWidget()->width() - width()));
    target.setY(qBound(0, target.y(), parentWidget()->height() - height()));
    move(target);
}
