#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QApplication>
#include <QMainWindow>
#include <QPointer>

#include "plugin.hpp"
#include "editor-dock.hpp"
#include "editor-controller.hpp"
#include "editor-model.hpp"

static EditorController *controller = nullptr;
static QPointer<EditorDock> editorDock;
static EditorModel      *model      = nullptr;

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

    model = new EditorModel();

    auto *mainWindow = static_cast<QMainWindow *>(obs_frontend_get_main_window());
    editorDock = new EditorDock(model, mainWindow);

    controller = new EditorController(editorDock, model);

    obs_frontend_add_dock_by_id(
        "Workflow+",
        obs_module_text("PanelName"),
        editorDock.data()
    );

    return true;
}

void obs_module_unload(void)
{
    blog(LOG_INFO, "[Workflow+] Unloaded");

    delete controller;
    controller = nullptr;

    obs_frontend_remove_dock("Workflow+");
    if (editorDock) {
        delete editorDock;
        editorDock = nullptr;
    }

    delete model;
    model = nullptr;
}
