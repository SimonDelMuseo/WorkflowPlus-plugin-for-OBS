#pragma once
#include <QWidget>
#include "src/widgets/box.hpp"

class QComboBox;
class QRadioButton;
class WorkflowModel;

class VideoSettings : public Box
{
    Q_OBJECT
public:
    explicit VideoSettings(QWidget *parent = nullptr);
    void setModel(WorkflowModel *m);

private:
    WorkflowModel   *model = nullptr;
    QComboBox     *deinterlaceCombo = nullptr;
    QRadioButton  *topFieldBtn = nullptr;
    QRadioButton  *bottomFieldBtn = nullptr;
};
