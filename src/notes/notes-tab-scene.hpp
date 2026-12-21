#pragma once

#include "notes-tab.hpp"

class EditorModel;

class SceneNotesTab : public NotesTab
{
public:
    explicit SceneNotesTab(EditorModel *model, QWidget *parent = nullptr);

protected:
    QString uuidForCurrent() const override;
};