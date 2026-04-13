#pragma once

#include <QWidget>

class QPlainTextEdit;

class LogsPanel : public QWidget {
    Q_OBJECT

public:
    explicit LogsPanel(QWidget *parent = nullptr);
    void appendLogLine(const QString &line);

private:
    QPlainTextEdit *logOutput_{nullptr};
};
