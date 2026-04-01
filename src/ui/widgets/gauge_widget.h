#pragma once

#include <QWidget>

class GaugeWidget : public QWidget {
    Q_OBJECT

public:
    explicit GaugeWidget(const QString &title, double minValue, double maxValue, QWidget *parent = nullptr);

    void setValue(double value);
    double value() const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString title_;
    double minValue_{0.0};
    double maxValue_{100.0};
    double value_{0.0};
};
