#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QApplication>
#include <QMainWindow>
#include <QPointer>

#include "plugin.hpp"
#include "workflow-dock.hpp"
#include "workflow-controller.hpp"
#include "workflow-model.hpp"

static WorkflowController *controller = nullptr;
static QPointer<WorkflowDock> workflowDock;
static WorkflowModel      *model      = nullptr;

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("Workflow+", "en-US")

bool obs_module_load(void)
{
    blog(LOG_INFO, "[Workflow+] Loaded");

    if (!QApplication::instance()) {
        int argc = 0;
        char **argv = nullptr;
        new QApplication(argc, argv);
    }

    model = new WorkflowModel();
    auto *mainWindow = static_cast<QMainWindow *>(obs_frontend_get_main_window());
    workflowDock = new WorkflowDock(model, mainWindow);
    controller = new WorkflowController(workflowDock, model);

    obs_frontend_add_dock_by_id(
        "Workflow+",
        obs_module_text("PanelName"),
        workflowDock.data()
    );
    return true;
}

void obs_module_unload(void)
{
    blog(LOG_INFO, "[Workflow+] Unloaded");
    delete controller;
    controller = nullptr;

    obs_frontend_remove_dock("Workflow+");
    if (workflowDock) {
        delete workflowDock;
        workflowDock = nullptr;
    }
    delete model;
    model = nullptr;
}
