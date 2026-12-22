#pragma once

#include "notes-tab.hpp"

class WorkflowModel;
class QPropertyAnimation;

class SourceNotesTab : public NotesTab
{
public:
    explicit SourceNotesTab(WorkflowModel *model, QWidget *parent = nullptr);

protected:
    QString uuidForCurrent() const override;
    QString jsonFileForCurrent() const override;
    void onNoEntity() override;
    void onEntityPresent() override;

private:
    QPropertyAnimation *contentAnim = nullptr;
    bool contentShown = false;
    void setContentVisible(bool wantVisible);
    void startContentAnim(const QRect &from, const QRect &to,
                          bool hideAtEnd);
    void clearContent();
};
