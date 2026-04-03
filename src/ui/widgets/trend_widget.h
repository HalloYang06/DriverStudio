#pragma once

#include <QColor>
#include <QVector>
#include <QWidget>

class TrendWidget : public QWidget {
    Q_OBJECT

public:
    explicit TrendWidget(const QString &title, QWidget *parent = nullptr);

    void appendValue(double value);
    void clear();
    void setTitle(const QString &title);
    void setLineColor(const QColor &color);
    void setDisplayRange(double minValue, double maxValue);
    void setRangeExpandOnly(bool enabled);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString title_;
    QVector<double> values_;
    int maxSamples_{180};
    QColor lineColor_{QColor("#00A896")};
    bool hasDisplayRange_{false};
    double displayMin_{0.0};
    double displayMax_{1.0};
    bool rangeExpandOnly_{true};
};
