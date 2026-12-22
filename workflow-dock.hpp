#pragma once

#include <QFrame>
#include <QList>
#include <QPointer>

class WorkflowWidget;
class WorkflowModel;
class Information;
class ControlMedia;
class FiltersHeader;
class FiltersRenderer;
class Header;
class QPropertyAnimation;
class QResizeEvent;

struct obs_source;

class WorkflowDock : public QFrame
{
    Q_OBJECT

public:
    explicit WorkflowDock(WorkflowModel *model, QWidget *parent = nullptr);
    ~WorkflowDock();
    void registerPopout(QWidget *w);

private:
    WorkflowWidget *workflowWidget = nullptr;
    WorkflowModel  *model        = nullptr;
    Information *information   = nullptr;

    QWidget *topBar     = nullptr;
    QWidget *bottomBar  = nullptr;
    FiltersHeader *filtersHeader = nullptr;
    Header *header = nullptr;

    QWidget *filtersBar = nullptr;
    void setFiltersBarVisible(bool show);
    QPropertyAnimation *filtersBarAnim = nullptr;
    bool filtersBarShown = false;

    QWidget *mediaBar = nullptr;
    ControlMedia *mediaControl = nullptr;
    void setMediaBarVisible(bool show);
    void refreshMediaBar();
    QPropertyAnimation *mediaBarAnim = nullptr;
    bool mediaBarShown = false;
    QList<QPointer<QWidget>> openPopouts;
    void refreshUI();

    FiltersRenderer *currentRenderer() const;
    void refreshFiltersHeaderStates();
    void applyDefaultCategoryForSource();
    obs_source *lastCategorySource = nullptr;

    void registerHotkeys();
    void unregisterHotkeys();
    void hotkeyDispatch(size_t id);
    size_t hotkeyIds[8] = {};
private slots:
    void onTabChanged(int index);
};
