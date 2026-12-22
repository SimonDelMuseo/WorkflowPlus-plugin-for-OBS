#pragma once
#include <QWidget>

#define VERSION "2.0.0"

class QLabel;
class QPropertyAnimation;
class WorkflowModel;

class Sign : public QWidget
{
    Q_OBJECT

public:
    explicit Sign(WorkflowModel *model, QWidget *parent = nullptr);
protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void refreshState();
private:
    void animateTo(bool wantShow);

    WorkflowModel *model     = nullptr;
    QLabel *label          = nullptr;
    QPropertyAnimation *anim = nullptr;
    bool shown             = false;
    bool firstRefresh      = true;
};
