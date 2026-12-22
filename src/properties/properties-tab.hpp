#pragma once

#include <QWidget>
#include <QPointer>

extern "C" {
#include <obs.h>
}

class WorkflowModel;
class QVBoxLayout;
class OBSPropertiesView;
class QPropertyAnimation;

class PropertiesTab : public QWidget
{
    Q_OBJECT
public:
    explicit PropertiesTab(WorkflowModel *model, QWidget *parent = nullptr);
    void resetToDefaults();
private slots:
    void refreshUI();

private:
    void buildPropertiesUI(obs_source_t *source);
    void showNoSourceMessage();
    void animateReveal();
    void animatePushOut(QWidget *oldView);
    void stopContentAnims();

private:
    WorkflowModel        *model        = nullptr;
    QVBoxLayout        *mainLayout   = nullptr;
    QWidget            *contentBox   = nullptr;
    QWidget            *resetFooter  = nullptr;
    OBSPropertiesView  *propertiesUI = nullptr;

    obs_source_t       *lastSource   = nullptr;
    QList<QPropertyAnimation *> contentAnims;
    QPointer<QWidget>            outgoingView;
};
