#pragma once

#include <QWidget>

class QLabel;

class ConnectionPanel : public QWidget {
    Q_OBJECT

public:
    explicit ConnectionPanel(QWidget *parent = nullptr);
    void setStatusText(const QString &status);

private:
    QLabel *statusLabel_{nullptr};
};
