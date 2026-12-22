#pragma once

#include <QWidget>
#include <QTabWidget>

class WorkflowModel;
class QPropertyAnimation;

class WorkflowWidget : public QWidget
{
    Q_OBJECT
public:
    explicit WorkflowWidget(WorkflowModel *model, QWidget *parent = nullptr);
    QTabWidget *getTabs() const { return tabs; }

    void showSourceTab();
    void showPropertiesTab();
    void showFiltersTab();
    void showSceneFiltersTab();
    void showTransformTab();
    void showSceneNotesTab();
    void showSourceNotesTab();
signals:
    void tabChanged(int index);

private:
    QTabWidget *tabs  = nullptr;
    WorkflowModel *model = nullptr;
    void animateTabSwitch(int from, int to);

    int lastTabIndex = 0;
    QWidget *switchOldPage = nullptr;
    QWidget *switchNewPage = nullptr;
    QList<QPropertyAnimation *> tabSwitchAnims;
private slots:
    void onTabChanged(int index);
};
