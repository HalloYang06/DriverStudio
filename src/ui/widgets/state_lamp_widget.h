#pragma once

#include <QWidget>

class StateLampWidget : public QWidget {
    Q_OBJECT

public:
    explicit StateLampWidget(QWidget *parent = nullptr);

    void setActive(bool active);
    bool isActive() const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool active_{false};
};
