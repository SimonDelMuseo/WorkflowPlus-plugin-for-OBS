#pragma once

#include <QWidget>

class QPushButton;
class Box;
class WorkflowModel;

class CopyPaste : public QWidget
{
    Q_OBJECT
public:
    explicit CopyPaste(QWidget *parent = nullptr);
    void setModel(WorkflowModel *m) { model = m; }

    bool hasClipboard() const;
    void refreshStates();
private:
    WorkflowModel *model = nullptr;

    QPushButton *btnCopy = nullptr;
    QPushButton *btnPasteRef = nullptr;
    QPushButton *btnPasteDup = nullptr;
};
