#pragma once
#include <QFrame>

class Box : public QFrame
{
    Q_OBJECT

public:
    explicit Box(QWidget *parent = nullptr);
protected:
    void paintEvent(QPaintEvent *event) override;
};
