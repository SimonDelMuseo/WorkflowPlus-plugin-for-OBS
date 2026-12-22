#include "notes-tab-scene.hpp"
#include "workflow-model.hpp"

#include <obs-module.h>

SceneNotesTab::SceneNotesTab(WorkflowModel *model, QWidget *parent)
    : NotesTab(QStringLiteral("notes-scenes.json"), model, parent)
{
    refresh();
}

QString SceneNotesTab::uuidForCurrent() const
{
    obs_source_t *src = model ? model->sceneSourcePtr() : nullptr;
    if (!src)
        return QString();
    const char *uuid = obs_source_get_uuid(src);
    return uuid ? QString::fromUtf8(uuid) : QString();
}
