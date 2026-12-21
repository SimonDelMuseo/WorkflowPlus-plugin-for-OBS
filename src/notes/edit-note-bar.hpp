#pragma once

#include <QColor>
#include <QList>
#include <QMenu>
#include <QObject>
#include <QPair>
#include <QString>
#include <QWidget>

class QAction;
class QEvent;
class QLineEdit;
class QResizeEvent;
class QPushButton;
class QTextEdit;
class SpecialCharsDialog;
class QStyleOptionMenuItem;
class QToolButton;

class FontMenu : public QMenu
{
public:
    using QMenu::QMenu;

protected:
    void initStyleOption(QStyleOptionMenuItem *option,
                         const QAction *action) const override;
};





struct NoteActions {
    QAction *undo = nullptr;
    QAction *redo = nullptr;
    QAction *cut = nullptr;
    QAction *copy = nullptr;
    QAction *paste = nullptr;
    QAction *pastePlain = nullptr;
    QAction *selectAll = nullptr;
    QList<QAction *> fonts;
    QAction *moreFonts = nullptr;
    QAction *styleRegular = nullptr;
    QAction *bold = nullptr;
    QAction *italic = nullptr;
    QAction *underline = nullptr;
    QAction *strike = nullptr;
    QAction *caseUpper = nullptr;
    QAction *caseLower = nullptr;
    QAction *caseSwap = nullptr;
    QAction *textColor = nullptr;
    QAction *highlightNone = nullptr;
    QList<QAction *> highlightColors;
    QAction *alignLeft = nullptr;
    QAction *alignCenter = nullptr;
    QAction *alignRight = nullptr;
    QList<QAction *> list;
    QAction *listNone = nullptr;
    QAction *indentIncrease = nullptr;
    QAction *indentDecrease = nullptr;
    QAction *spacing1 = nullptr;
    QAction *spacing15 = nullptr;
    QAction *spacing2 = nullptr;
    QAction *insertDate = nullptr;
    QAction *insertTime = nullptr;
    QAction *insertDateTime = nullptr;
    QAction *clearFormat = nullptr;
    QAction *specialChars = nullptr;
};

class NoteEditActions : public QObject
{
public:
    explicit NoteEditActions(QTextEdit *editor, QObject *parent = nullptr);

    const NoteActions &actions() const { return m_a; }
    QTextEdit *editor() const { return m_editor; }

    void refresh();
    void updateColorIcons();
    void showTextColorMenu(const QPoint &pos);
    void applyThemeIcons();
    void setThemeTint(const QColor &tint, bool repaint = true);

    void applyFontSize(int pt);
    int currentFontSize() const;

private:
    void build();
    void registerThemeIcon(QAction *action, const char *themeName);
    enum Glyph {
        GIndentMore, GIndentLess, GBold, GItalic, GUnderline, GStrike,
        GRegular, GAlignLeft, GAlignCenter, GAlignRight,
        GInsert, GPastePlain, GListNone, GSpecialChars, GClearFormat,
        GHighlightNone, GUndo, GRedo, GCut, GCopy, GPaste, GSelectAll
    };
    void buildPaintedIcons();
    QColor currentTint() const;
    void showSpecialChars();

    QTextEdit *m_editor = nullptr;
    NoteActions m_a;
    QList<QPair<QAction *, QString>> m_themeIcons;
    QList<QPair<QAction *, Glyph>> m_paintedIcons;
    QColor m_themeTint;
    SpecialCharsDialog *m_specialDlg = nullptr;
};




class FontSizeGroup : public QWidget
{
public:
    explicit FontSizeGroup(NoteEditActions *acts,
                           QWidget *parent = nullptr);

    void syncFromEditor();

protected:
    void changeEvent(QEvent *event) override;

private:
    NoteEditActions *m_acts = nullptr;
    QLineEdit *m_edit = nullptr;
    QPushButton *m_minus = nullptr;
    QPushButton *m_plus = nullptr;
};

class EditNoteBar : public QWidget
{
public:
    explicit EditNoteBar(NoteEditActions *acts, QWidget *parent = nullptr);

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    NoteEditActions *m_acts = nullptr;
    QPushButton *m_listBtn = nullptr;
    QPushButton *m_hlBtn = nullptr;
    QPushButton *m_tcBtn = nullptr;
    QPushButton *m_caseBtn = nullptr;
    QPushButton *m_alignBtn = nullptr;
    QPushButton *m_spacingBtn = nullptr;
    QPushButton *m_insertBtn = nullptr;
    QPushButton *m_fontBtn = nullptr;
    FontSizeGroup *m_fontSizeGroup = nullptr;
    void updateHighlightIcon();
    void updateFontButton();
};

class NotesMenuStrip : public QWidget
{
public:
    explicit NotesMenuStrip(NoteEditActions *acts, QWidget *parent = nullptr);

private:
    NoteEditActions *m_acts = nullptr;
    QPushButton *m_fontBtn = nullptr;
    QPushButton *m_hlBtn = nullptr;
    QPushButton *m_tcBtn = nullptr;
    void updateFontButton();
    void updateHighlightIcon();
};
