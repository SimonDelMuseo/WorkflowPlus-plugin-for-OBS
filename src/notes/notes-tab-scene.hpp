#pragma once

#include "notes-tab.hpp"

class WorkflowModel;

class SceneNotesTab : public NotesTab
{
public:
    explicit SceneNotesTab(WorkflowModel *model, QWidget *parent = nullptr);
protected:
    QString uuidForCurrent() const override;
};
