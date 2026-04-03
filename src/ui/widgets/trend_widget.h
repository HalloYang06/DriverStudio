#pragma once

#include <QVector>
#include <QWidget>

class TrendWidget : public QWidget {
    Q_OBJECT

public:
    explicit TrendWidget(const QString &title, QWidget *parent = nullptr);

    void appendValue(double value);
    void clear();
    void setTitle(const QString &title);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString title_;
    QVector<double> values_;
    int maxSamples_{180};
};
