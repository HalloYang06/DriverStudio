#pragma once

#include <QWidget>

class QLineEdit;
class QPlainTextEdit;

class DiagnosticsPanel : public QWidget {
    Q_OBJECT

public:
    explicit DiagnosticsPanel(QWidget *parent = nullptr);

    void appendFrame(const QString &direction, const QByteArray &payload, const QString &message);
    void appendSerialLog(const QString &line);

signals:
    void textCommandSubmitted(const QString &line);

private:
    QPlainTextEdit *serialMonitorOutput_{nullptr};
    QLineEdit *commandInput_{nullptr};
};
