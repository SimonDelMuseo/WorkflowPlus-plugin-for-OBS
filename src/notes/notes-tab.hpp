#pragma once

#include <QJsonObject>
#include <QSet>
#include <QString>
#include <QVector>
#include <QWidget>

class WorkflowModel;
class QCheckBox;
class QTabBar;
class QPushButton;
class QLineEdit;
class QTextEdit;
class QTimer;
class NoteEditActions;
class EditNoteBar;

class NotesTab : public QWidget
{
    Q_OBJECT

public:
    explicit NotesTab(const QString &jsonFile, WorkflowModel *model,
                      QWidget *parent = nullptr);
    ~NotesTab() override;

protected:
    virtual QString uuidForCurrent() const = 0;
    virtual QString jsonFileForCurrent() const;
    virtual void onNoEntity();
    virtual void onEntityPresent() {}
    void refresh();

    WorkflowModel *model = nullptr;
    QTextEdit *editor = nullptr;
    NoteEditActions *editActions = nullptr;
    EditNoteBar *editBar = nullptr;

    QWidget *content = nullptr;
    QString currentUuid;
    bool loading = false;
    bool refreshed = false;

    struct NoteTab {
        QString name;
        QString text;
        QString color;
        bool locked = false;
    };
    QVector<NoteTab> tabs;
    QTabBar *bar = nullptr;
    QPushButton *addBtn = nullptr;
    QPushButton *delBtn = nullptr;
    QPushButton *dupBtn = nullptr;
    QCheckBox *lockBtn = nullptr;
    QPushButton *colorBtn = nullptr;
    Qt::FocusPolicy editorFocusPolicy = Qt::TabFocus;
    QLineEdit *renameEdit = nullptr;

    QString m_jsonFile;
    QString m_jsonPath;
    QJsonObject *data = nullptr;
    bool uiDirty = false;
    bool fileDirty = false;
    QSet<QString> m_failedPaths;
    QTimer *saveTimer = nullptr;

    void load();
    void loadEntity(const QString &uuid);
    QJsonObject serializeEntity() const;
    QString defaultTabName() const;
    void scheduleSave();
    void flush();
    bool eventFilter(QObject *watched, QEvent *ev) override;

    void onBarCurrentChanged(int index);
    void onTabCloseRequested(int index);
    void onAddTab();
    void startRename(int index);
    void commitRename(int index, const QString &original);
    void cancelRename();
    void clearBar();

    void applyNoteAppearance();
    void showNoteColorMenu();
    void setNoteColor(const QString &hex);
    void setNoteLocked(bool locked);
    void duplicateTab();
};
