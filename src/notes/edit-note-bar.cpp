#include "edit-note-bar.hpp"
#include "special-chars-dialog.hpp"

#include <obs-module.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QColorDialog>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QEvent>
#include <QFile>
#include <QFontDialog>
#include <QFontInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QLocale>
#include <QLayout>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <QShortcut>
#include <QStyleOptionButton>
#include <QStyleOptionMenuItem>
#include <QStylePainter>
#include <QSvgRenderer>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextFormat>
#include <QTextList>
#include <QTextListFormat>
#include <QTime>
#include <QValidator>
#include <QVector>
#include <QWidgetAction>

namespace
{

QString T(const char *key)
{
    return QString::fromUtf8(obs_module_text(key));
}

QString accel(QKeySequence::StandardKey key)
{
    if (QCoreApplication::testAttribute(
            Qt::AA_DontShowShortcutsInContextMenus))
        return QString();
    return QLatin1Char('\t') +
           QKeySequence(key).toString(QKeySequence::NativeText);
}

QString accelSeq(const QKeySequence &seq)
{
    if (QCoreApplication::testAttribute(
            Qt::AA_DontShowShortcutsInContextMenus))
        return QString();
    return QLatin1Char('\t') + seq.toString(QKeySequence::NativeText);
}

const QTextListFormat::Style kListStyles[8] = {
    QTextListFormat::ListDisc,
    QTextListFormat::ListCircle,
    QTextListFormat::ListSquare,
    QTextListFormat::ListDecimal,
    QTextListFormat::ListLowerAlpha,
    QTextListFormat::ListUpperAlpha,
    QTextListFormat::ListLowerRoman,
    QTextListFormat::ListUpperRoman,
};
const char *const kListKeys[8] = {
    "NotesListDisc",       "NotesListCircle",       "NotesListSquare",
    "NotesListDecimal",    "NotesListLowerAlpha",   "NotesListUpperAlpha",
    "NotesListLowerRoman", "NotesListUpperRoman",
};

struct HlOpt { const char *key; const char *hex; };
const HlOpt kHighlightColors[6] = {
    {"NotesColorYellow", "#fff59d"},
    {"NotesColorGreen", "#a5d6a7"},
    {"NotesColorBlue", "#90caf9"},
    {"NotesColorPink", "#f48fb1"},
    {"NotesColorOrange", "#ffcc80"},
    {"NotesColorPurple", "#ce93d8"},
};

const char *const kTextColorHex[11] = {
    "#000000", "#9e9e9e", "#ffffff",
    "#f44336", "#ff9800", "#ffeb3b", "#4caf50",
    "#2196f3", "#9c27b0", "#e91e63", "#795548",
};

const char *const kFontFamilies[14] = {
    "Cambria Math",   "Arial",        "Calibri",   "Comic Sans MS",
    "Consolas",       "Courier New",  "Georgia",   "Impact",
    "Segoe Print",    "Segoe Script", "Segoe UI",  "Tahoma",
    "Times New Roman", "Verdana",
};

QIcon fluentIcon(const char *name, const QColor &color)
{
    QFile f(QStringLiteral(":/icons/fluent/") +
            QString::fromLatin1(name) + QStringLiteral(".svg"));
    if (!f.open(QIODevice::ReadOnly))
        return QIcon();
    QSvgRenderer renderer(f.readAll());
    if (!renderer.isValid())
        return QIcon();
    QIcon icon;
    const int px = 18;
    for (int dpr = 1; dpr <= 2; ++dpr) {
        QPixmap pm(px * dpr, px * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        renderer.render(&p, QRectF(0, 0, px * dpr, px * dpr));
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(QRectF(0, 0, px * dpr, px * dpr), color);
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

QIcon textColorIcon(const QColor &tint, const QColor &barColor)
{
    QFile f(QStringLiteral(":/icons/fluent/text-color-16-regular.svg"));
    if (!f.open(QIODevice::ReadOnly))
        return QIcon();
    QSvgRenderer renderer(f.readAll());
    if (!renderer.isValid())
        return QIcon();
    QIcon icon;
    const int px = 18;
    for (int dpr = 1; dpr <= 2; ++dpr) {
        QPixmap pm(px * dpr, px * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        renderer.render(&p, QRectF(0, 0, px * dpr, px * dpr));
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(QRectF(0, 0, px * dpr, px * dpr), tint);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        if (barColor.isValid()) {
            const qreal s = qreal(px * dpr) / 16.0;
            p.setPen(Qt::NoPen);
            p.setBrush(barColor);
            p.drawRoundedRect(QRectF(3.0 * s, 11.0 * s,
                                     10.0 * s, 3.0 * s),
                              0.5 * s, 0.5 * s);
        }
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

QIcon tcSwatchIcon(const QColor &fill, const QColor &border)
{
    const int px = 18;
    QIcon icon;
    for (int dpr = 1; dpr <= 2; ++dpr) {
        QPixmap pm(px * dpr, px * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        QPen pen(border, 1.4 * dpr);
        pen.setCosmetic(false);
        p.setPen(pen);
        p.setBrush(fill);
        p.drawRoundedRect(QRectF(2 * dpr, 2 * dpr, 14 * dpr, 14 * dpr),
                          3 * dpr, 3 * dpr);
        icon.addPixmap(pm);
    }
    return icon;
}


void syncFontBtn(QPushButton *btn, NoteEditActions *acts,
                 const QFont &baseFont)
{
    if (!btn || !acts || !acts->editor())
        return;
    const QString fam = acts->editor()->currentFont().family();
    if (fam.isEmpty())
        return;
    if (btn->text() != fam) {
        QFont f = baseFont;
        f.setFamily(fam);
        btn->setFont(f);
        btn->setText(fam);
        btn->setToolTip(
            T("NotesFontMenu") + QStringLiteral(": ") + fam);
    }
    QFont ref = btn->font();
    ref.setFamily(QStringLiteral("Segoe Print"));
    const int w = QFontMetrics(ref)
                      .horizontalAdvance(QStringLiteral("Segoe Print")) +
                  19;
    if (btn->width() != w)
        btn->setFixedWidth(w);
}

void syncHlIcon(QPushButton *btn, NoteEditActions *acts,
                const QPalette &pal)
{
    if (!btn || !acts || !acts->editor())
        return;
    QColor tint = pal.color(QPalette::Text);
    const QBrush b =
        acts->editor()->textCursor().charFormat().background();
    if (b.style() == Qt::SolidPattern && b.color().isValid())
        tint = b.color();
    const QIcon ic = fluentIcon("highlight-16-regular", tint);
    if (!ic.isNull())
        btn->setIcon(ic);
}

class FontBtn : public QPushButton
{
public:
    explicit FontBtn(QWidget *parent = nullptr) : QPushButton(parent) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        const int pad = 3;
        const int arrowW = 10;

        QStyleOptionButton opt;
        initStyleOption(&opt);

        QStyleOptionButton base = opt;
        base.text.clear();
        QStylePainter p(this);
        p.drawControl(QStyle::CE_PushButton, base);

        QFontMetrics fm(font());
        const int avail = width() - (pad + arrowW + pad) - pad;
        const QString txt =
            fm.elidedText(opt.text, Qt::ElideRight, qMax(0, avail));
        const int tw = txt.isEmpty() ? 0 : fm.horizontalAdvance(txt);
        QStyleOptionButton lbl = opt;
        lbl.rect = QRect(pad, 0, tw, height());
        lbl.text = txt;
        p.drawControl(QStyle::CE_PushButtonLabel, lbl);

        const QRect arrowR(width() - pad - arrowW, 0, arrowW, height());
        const QPointF c(arrowR.center());
        QPolygonF tri;
        tri << QPointF(c.x() - arrowW / 2.0, c.y() - 2.5)
            << QPointF(c.x() + arrowW / 2.0, c.y() - 2.5)
            << QPointF(c.x(), c.y() + 2.5);
        p.setPen(Qt::NoPen);
        p.setBrush(palette().color(
            isEnabled() ? QPalette::Active : QPalette::Disabled,
            QPalette::Text));
        p.drawPolygon(tri);
    }
};

class SizeEdit : public QLineEdit
{
public:
    explicit SizeEdit(QWidget *parent = nullptr) : QLineEdit(parent) {}

protected:
    void focusInEvent(QFocusEvent *ev) override
    {
        QLineEdit::focusInEvent(ev);
        selectAll();
    }
};

class BarFlowLayout : public QLayout
{
public:
    explicit BarFlowLayout(QWidget *parent) : QLayout(parent) {}

    void addItem(QLayoutItem *item) override { m_items.append(item); }
    int count() const override { return m_items.size(); }
    QLayoutItem *itemAt(int i) const override { return m_items.value(i); }
    QLayoutItem *takeAt(int i) override
    {
        return (i >= 0 && i < m_items.size()) ? m_items.takeAt(i)
                                              : nullptr;
    }

    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override
    {
        return doLayout(QRect(0, 0, w, 0), false);
    }

    QSize sizeHint() const override
    {
        return QSize(singleRowWidth(), doLayout(
                         QRect(0, 0, 1000000, 0), false));
    }

    QSize minimumSize() const override
    {
        int maxW = 0;
        for (QLayoutItem *it : m_items)
            maxW = qMax(maxW, it->sizeHint().width());
        return QSize(maxW + contentsMargins().left() +
                         contentsMargins().right(),
                     doLayout(QRect(0, 0, 1000000, 0), false));
    }

    void setGeometry(const QRect &rect) override
    {
        QLayout::setGeometry(rect);
        doLayout(rect, true);
    }

private:
    int singleRowWidth() const
    {
        int w = 0;
        for (int i = 0; i < m_items.size(); ++i)
            w += m_items.at(i)->sizeHint().width() +
                 (i > 0 ? qMax(0, spacing()) : 0);
        return w + contentsMargins().left() + contentsMargins().right();
    }

    int doLayout(const QRect &rect, bool place) const
    {
        const QMargins m = contentsMargins();
        const int sp = qMax(0, spacing());
        const int avail = rect.width() - m.left() - m.right();

        struct Entry { QLayoutItem *item; int w; int h; };
        QVector<Entry> row;
        int rowW = 0;
        int rowH = 0;
        int y = rect.y() + m.top();

        auto flushRow = [&]() {
            if (row.isEmpty())
                return;
            const int startX =
                rect.x() + m.left() + qMax(0, (avail - rowW) / 2);
            if (place) {
                int cx = startX;
                for (const Entry &e : row) {
                    e.item->setGeometry(
                        QRect(cx, y + (rowH - e.h) / 2, e.w, e.h));
                    cx += e.w + sp;
                }
            }
            y += rowH;
            row.clear();
            rowW = 0;
            rowH = 0;
        };

        for (QLayoutItem *it : m_items) {
            const QSize sh = it->sizeHint();
            if (!row.isEmpty() && rowW + sp + sh.width() > avail)
                flushRow();
            const int gap = row.isEmpty() ? 0 : sp;
            row.append({it, sh.width(), sh.height()});
            rowW += gap + sh.width();
            rowH = qMax(rowH, sh.height());
        }
        flushRow();

        return y + m.bottom() - rect.y();
    }

    QList<QLayoutItem *> m_items;
};

}

void FontMenu::initStyleOption(QStyleOptionMenuItem *option,
                               const QAction *action) const
{
    QMenu::initStyleOption(option, action);
    if (option && action && !action->font().family().isEmpty())
        option->font = action->font();
}

FontSizeGroup::FontSizeGroup(NoteEditActions *acts, QWidget *parent)
    : QWidget(parent)
    , m_acts(acts)
{
    setObjectName(QStringLiteral("notesFontSizeGroup"));

    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    const NoteActions &a = acts->actions();

    m_minus = new QPushButton(this);
    m_minus->setObjectName(QStringLiteral("notesFontSizeMinus"));
    m_minus->setFixedSize(24, 26);
    m_minus->setIconSize(QSize(18, 18));
    m_minus->setAutoRepeat(true);
    m_minus->setAutoRepeatDelay(400);
    m_minus->setAutoRepeatInterval(100);
    m_minus->setStyleSheet(QStringLiteral(
        "#notesFontSizeMinus { height: 24px; min-height: 24px;"
        " max-height: 24px; margin: 0px; padding: 0px;"
        " border-right-width: 0px;"
        " border-top-right-radius: 0px;"
        " border-bottom-right-radius: 0px; }"));

    m_plus = new QPushButton(this);
    m_plus->setObjectName(QStringLiteral("notesFontSizePlus"));
    m_plus->setFixedSize(24, 26);
    m_plus->setIconSize(QSize(18, 18));
    m_plus->setAutoRepeat(true);
    m_plus->setAutoRepeatDelay(400);
    m_plus->setAutoRepeatInterval(100);
    m_plus->setStyleSheet(QStringLiteral(
        "#notesFontSizePlus { height: 24px; min-height: 24px;"
        " max-height: 24px; margin: 0px; padding: 0px;"
        " border-left-width: 0px;"
        " border-top-left-radius: 0px;"
        " border-bottom-left-radius: 0px; }"));

    const QColor tint = palette().color(QPalette::Text);
    m_minus->setIcon(fluentIcon("subtract-16-regular", tint));
    m_plus->setIcon(fluentIcon("add-16-regular", tint));

    m_edit = new SizeEdit(this);
    m_edit->setObjectName(QStringLiteral("notesFontSizeEdit"));
    m_edit->setFixedWidth(36);
    m_edit->setAlignment(Qt::AlignCenter);
    m_edit->setValidator(new QIntValidator(1, 99, m_edit));
    m_edit->setStyleSheet(QStringLiteral(
        "#notesFontSizeEdit { border: 1px solid palette(button); }"));

    const QString tip = T("NotesFontSize");
    m_minus->setToolTip(tip);
    m_edit->setToolTip(tip);
    m_plus->setToolTip(tip);

    lay->addWidget(m_minus);
    lay->addWidget(m_edit);
    lay->addWidget(m_plus);

    connect(m_minus, &QPushButton::clicked, this, [this]() {
        if (!m_acts)
            return;
        m_acts->applyFontSize(m_acts->currentFontSize() - 1);
        syncFromEditor();
    });
    connect(m_plus, &QPushButton::clicked, this, [this]() {
        if (!m_acts)
            return;
        m_acts->applyFontSize(m_acts->currentFontSize() + 1);
        syncFromEditor();
    });

    connect(m_edit, &QLineEdit::editingFinished, this, [this]() {
        if (!m_acts)
            return;
        bool ok = false;
        const int v = m_edit->text().trimmed().toInt(&ok);
        if (ok)
            m_acts->applyFontSize(v);
        const int real = m_acts->currentFontSize();
        if (m_edit->text() != QString::number(real))
            m_edit->setText(QString::number(real));
    });

    if (a.moreFonts) {
        setEnabled(a.moreFonts->isEnabled());
        connect(a.moreFonts, &QAction::changed, this, [this]() {
            if (m_acts && m_acts->actions().moreFonts)
                setEnabled(m_acts->actions().moreFonts->isEnabled());
        });
    }

    if (QTextEdit *ed = acts->editor()) {
        connect(ed, &QTextEdit::currentCharFormatChanged, this,
                [this](const QTextCharFormat &) { syncFromEditor(); });
        connect(ed, &QTextEdit::cursorPositionChanged, this,
                [this]() { syncFromEditor(); });
        connect(ed, &QTextEdit::textChanged, this,
                [this]() { syncFromEditor(); });
    }

    syncFromEditor();
}

void FontSizeGroup::syncFromEditor()
{
    if (!m_acts || !m_acts->editor() || !m_edit)
        return;
    if (m_edit->hasFocus())
        return;
    const QString want = QString::number(m_acts->currentFontSize());
    if (m_edit->text() != want)
        m_edit->setText(want);
}

void FontSizeGroup::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    switch (event->type()) {
    case QEvent::StyleChange:
    case QEvent::PaletteChange:
    case QEvent::ThemeChange: {
        const QColor c = palette().color(QPalette::Text);
        if (m_minus)
            m_minus->setIcon(fluentIcon("subtract-16-regular", c));
        if (m_plus)
            m_plus->setIcon(fluentIcon("add-16-regular", c));
        break;
    }
    default:
        break;
    }
}

NoteEditActions::NoteEditActions(QTextEdit *editor, QObject *parent)
    : QObject(parent)
    , m_editor(editor)
{
    m_themeTint = editor ? editor->palette().color(QPalette::Text)
                         : QApplication::palette().color(QPalette::Text);
    build();
    refresh();
    updateColorIcons();
}

void NoteEditActions::showSpecialChars()
{
    if (!m_editor)
        return;
    const bool first = !m_specialDlg;
    if (first)
        m_specialDlg = new SpecialCharsDialog(m_editor, m_editor);
    m_specialDlg->show();
    m_specialDlg->raise();
    m_specialDlg->activateWindow();
    if (first) {
        const QPoint c = m_editor->mapToGlobal(m_editor->rect().center());
        m_specialDlg->move(c - QPoint(m_specialDlg->width() / 2,
                                      m_specialDlg->height() / 2));
    }
}

void NoteEditActions::build()
{
    m_a.undo = new QAction(T("NotesUndo") + accel(QKeySequence::Undo), this);
    m_a.undo->setObjectName(QStringLiteral("edit-undo"));
    registerThemeIcon(m_a.undo, "edit-undo");
    connect(m_a.undo, &QAction::triggered, m_editor, &QTextEdit::undo);

    m_a.redo = new QAction(T("NotesRedo") + accel(QKeySequence::Redo), this);
    m_a.redo->setObjectName(QStringLiteral("edit-redo"));
    registerThemeIcon(m_a.redo, "edit-redo");
    connect(m_a.redo, &QAction::triggered, m_editor, &QTextEdit::redo);

    m_a.cut = new QAction(T("NotesCut") + accel(QKeySequence::Cut), this);
    m_a.cut->setObjectName(QStringLiteral("edit-cut"));
    registerThemeIcon(m_a.cut, "edit-cut");
    connect(m_a.cut, &QAction::triggered, m_editor, &QTextEdit::cut);

    m_a.copy = new QAction(T("NotesCopy") + accel(QKeySequence::Copy), this);
    m_a.copy->setObjectName(QStringLiteral("edit-copy"));
    registerThemeIcon(m_a.copy, "edit-copy");
    connect(m_a.copy, &QAction::triggered, m_editor, &QTextEdit::copy);

    m_a.paste =
        new QAction(T("NotesPaste") + accel(QKeySequence::Paste), this);
    m_a.paste->setObjectName(QStringLiteral("edit-paste"));
    registerThemeIcon(m_a.paste, "edit-paste");
    connect(m_a.paste, &QAction::triggered, m_editor, &QTextEdit::paste);

    m_a.pastePlain = new QAction(
        T("NotesPastePlain") +
            accelSeq(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V)),
        this);
    m_a.pastePlain->setObjectName(QStringLiteral("edit-paste-plain"));
    connect(m_a.pastePlain, &QAction::triggered, this, [this]() {
        const QString t = QApplication::clipboard()->text();
        if (!t.isEmpty())
            m_editor->textCursor().insertText(t);
    });

    m_a.selectAll = new QAction(
        T("NotesSelectAll") + accel(QKeySequence::SelectAll), this);
    m_a.selectAll->setObjectName(QStringLiteral("select-all"));
    registerThemeIcon(m_a.selectAll, "edit-select-all");
    connect(m_a.selectAll, &QAction::triggered, m_editor,
            &QTextEdit::selectAll);

    for (const char *fam : kFontFamilies) {
        const QString name = QString::fromLatin1(fam);
        auto *fa = new QAction(name, this);
        fa->setCheckable(true);
        QFont itemFont = QApplication::font();
        itemFont.setFamily(name);
        fa->setFont(itemFont);
        connect(fa, &QAction::triggered, this, [this, name]() {
            QFont f = m_editor->currentFont();
            f.setFamily(name);
            m_editor->setCurrentFont(f);
            refresh();
        });
        m_a.fonts.append(fa);
    }

    m_a.moreFonts = new QAction(T("NotesMoreFonts"), this);
    registerThemeIcon(m_a.moreFonts, "preferences-desktop-font");
    connect(m_a.moreFonts, &QAction::triggered, this, [this]() {
        bool ok = false;
        const QFont f = QFontDialog::getFont(&ok, m_editor->currentFont(),
                                             m_editor, T("NotesFont"));
        if (ok)
            m_editor->setCurrentFont(f);
    });

    m_a.styleRegular = new QAction(T("NotesStyleRegular"), this);
    m_a.styleRegular->setObjectName(QStringLiteral("format-regular"));
    connect(m_a.styleRegular, &QAction::triggered, this, [this]() {
        QTextCharFormat f;
        f.setFontWeight(QFont::Normal);
        f.setFontItalic(false);
        f.setFontUnderline(false);
        f.setFontStrikeOut(false);
        m_editor->mergeCurrentCharFormat(f);
    });

    m_a.bold = new QAction(T("NotesBold"), this);
    m_a.bold->setCheckable(true);
    m_a.bold->setObjectName(QStringLiteral("format-bold"));
    connect(m_a.bold, &QAction::triggered, this, [this]() {
        QTextCharFormat f;
        f.setFontWeight(m_editor->textCursor().charFormat().fontWeight() >=
                                QFont::Bold
                            ? QFont::Normal
                            : QFont::Bold);
        m_editor->mergeCurrentCharFormat(f);
    });

    m_a.italic = new QAction(T("NotesItalic"), this);
    m_a.italic->setCheckable(true);
    m_a.italic->setObjectName(QStringLiteral("format-italic"));
    connect(m_a.italic, &QAction::triggered, this, [this]() {
        QTextCharFormat f;
        f.setFontItalic(
            !m_editor->textCursor().charFormat().fontItalic());
        m_editor->mergeCurrentCharFormat(f);
    });

    m_a.underline = new QAction(T("NotesUnderline"), this);
    m_a.underline->setCheckable(true);
    m_a.underline->setObjectName(QStringLiteral("format-underline"));
    connect(m_a.underline, &QAction::triggered, this, [this]() {
        QTextCharFormat f;
        f.setFontUnderline(
            !m_editor->textCursor().charFormat().fontUnderline());
        m_editor->mergeCurrentCharFormat(f);
    });

    m_a.strike = new QAction(T("NotesStrike"), this);
    m_a.strike->setCheckable(true);
    m_a.strike->setObjectName(QStringLiteral("format-strike"));
    connect(m_a.strike, &QAction::triggered, this, [this]() {
        QTextCharFormat f;
        f.setFontStrikeOut(
            !m_editor->textCursor().charFormat().fontStrikeOut());
        m_editor->mergeCurrentCharFormat(f);
    });

    m_a.caseUpper = new QAction(T("NotesCaseUpper"), this);
    m_a.caseLower = new QAction(T("NotesCaseLower"), this);
    m_a.caseSwap = new QAction(T("NotesCaseSwap"), this);
    auto applyCase = [this](int mode) {
        QTextCursor c = m_editor->textCursor();
        if (!c.hasSelection())
            return;
        QTextDocument *doc = m_editor->document();
        c.beginEditBlock();
        QTextBlock b = doc->findBlock(c.selectionStart());
        while (b.isValid() && b.position() <= c.selectionEnd()) {
            const int bs = qMax(c.selectionStart(), b.position());
            const int be = qMin(c.selectionEnd(),
                                b.position() + b.length() - 1);
            if (be > bs) {
                QTextCursor bc(doc);
                bc.setPosition(bs);
                bc.setPosition(be, QTextCursor::KeepAnchor);
                const QString t = bc.selectedText();
                QString out;
                out.reserve(t.size());
                for (const QChar &ch : t) {
                    if (mode == 0)
                        out += ch.toUpper();
                    else if (mode == 1)
                        out += ch.toLower();
                    else if (ch.isUpper())
                        out += ch.toLower();
                    else if (ch.isLower())
                        out += ch.toUpper();
                    else
                        out += ch;
                }
                bc.insertText(out);
            }
            b = b.next();
        }
        c.endEditBlock();
        refresh();
    };
    connect(m_a.caseUpper, &QAction::triggered, this,
            [applyCase]() { applyCase(0); });
    connect(m_a.caseLower, &QAction::triggered, this,
            [applyCase]() { applyCase(1); });
    connect(m_a.caseSwap, &QAction::triggered, this,
            [applyCase]() { applyCase(2); });

    m_a.textColor = new QAction(T("NotesTextColor"), this);

    m_a.highlightNone = new QAction(T("NotesHighlightNone"), this);
    m_a.highlightNone->setObjectName(QStringLiteral("highlight-none"));
    connect(m_a.highlightNone, &QAction::triggered, this, [this]() {
        QTextCharFormat f;
        f.setBackground(QBrush(Qt::NoBrush));
        m_editor->mergeCurrentCharFormat(f);
        refresh();
    });
    for (const HlOpt &o : kHighlightColors) {
        QAction *ha = new QAction(T(o.key), this);
        const QColor col = QColor(QLatin1String(o.hex));
        const QIcon hlIc = fluentIcon("highlight-16-regular", col);
        if (!hlIc.isNull())
            ha->setIcon(hlIc);
        connect(ha, &QAction::triggered, this, [this, col]() {
            m_editor->setTextBackgroundColor(col);
        });
        m_a.highlightColors.append(ha);
    }

    m_a.alignLeft = new QAction(
        T("NotesAlignLeft") +
            accelSeq(QKeySequence(Qt::CTRL | Qt::Key_L)),
        this);
    m_a.alignLeft->setCheckable(true);
    connect(m_a.alignLeft, &QAction::triggered, this,
            [this]() { m_editor->setAlignment(Qt::AlignLeft); });

    m_a.alignCenter = new QAction(
        T("NotesAlignCenter") +
            accelSeq(QKeySequence(Qt::CTRL | Qt::Key_E)),
        this);
    m_a.alignCenter->setCheckable(true);
    connect(m_a.alignCenter, &QAction::triggered, this,
            [this]() { m_editor->setAlignment(Qt::AlignHCenter); });

    m_a.alignRight = new QAction(
        T("NotesAlignRight") +
            accelSeq(QKeySequence(Qt::CTRL | Qt::Key_R)),
        this);
    m_a.alignRight->setCheckable(true);
    connect(m_a.alignRight, &QAction::triggered, this,
            [this]() { m_editor->setAlignment(Qt::AlignRight); });

    m_a.listNone = new QAction(T("NotesListNone"), this);
    m_a.listNone->setCheckable(true);
    connect(m_a.listNone, &QAction::triggered, this, [this]() {
        QTextCursor c = m_editor->textCursor();
        if (QTextList *l = c.block().textList()) {
            c.beginEditBlock();
            const int n = l->count();
            for (int i = 0; i < n; ++i)
                l->removeItem(0);
            c.endEditBlock();
        }
        refresh();
    });

    for (int i = 0; i < 8; ++i) {
        QAction *la = new QAction(T(kListKeys[i]), this);
        la->setCheckable(true);
        const QTextListFormat::Style st = kListStyles[i];
        connect(la, &QAction::triggered, this, [this, st]() {
            QTextCursor c = m_editor->textCursor();
            c.beginEditBlock();
            if (QTextList *l = c.currentList()) {
                QTextListFormat f = l->format();
                f.setStyle(st);
                l->setFormat(f);
            } else {
                c.createList(st);
            }
            c.endEditBlock();
            refresh();
        });
        m_a.list.append(la);
    }

    m_a.indentIncrease = new QAction(T("NotesIndentIncrease"), this);
    registerThemeIcon(m_a.indentIncrease, "format-indent-more");
    connect(m_a.indentIncrease, &QAction::triggered, this, [this]() {
        QTextCursor c = m_editor->textCursor();
        QTextBlockFormat bf = c.block().blockFormat();
        bf.setIndent(bf.indent() + 1);
        c.beginEditBlock();
        c.setBlockFormat(bf);
        c.endEditBlock();
    });

    m_a.indentDecrease = new QAction(T("NotesIndentDecrease"), this);
    registerThemeIcon(m_a.indentDecrease, "format-indent-less");
    connect(m_a.indentDecrease, &QAction::triggered, this, [this]() {
        QTextCursor c = m_editor->textCursor();
        const QTextBlockFormat bf = c.block().blockFormat();
        c.beginEditBlock();
        if (bf.indent() > 0) {
            QTextBlockFormat f = bf;
            f.setIndent(bf.indent() - 1);
            c.setBlockFormat(f);
        } else if (QTextList *l = c.block().textList()) {
            const int n = l->count();
            for (int i = 0; i < n; ++i)
                l->removeItem(0);
        }
        c.endEditBlock();
    });

    auto applySpacing = [this](int pct) {
        QTextCursor c = m_editor->textCursor();
        const int start = c.selectionStart();
        const int end = c.selectionEnd();
        QTextDocument *doc = m_editor->document();
        c.beginEditBlock();
        QTextBlock b = doc->findBlock(start);
        while (b.isValid() && b.position() <= end) {
            QTextBlockFormat bf = b.blockFormat();
            bf.setLineHeight(pct, QTextBlockFormat::ProportionalHeight);
            QTextCursor bc(doc);
            bc.setPosition(b.position());
            bc.setBlockFormat(bf);
            b = b.next();
        }
        c.endEditBlock();
        refresh();
    };
    m_a.spacing1 = new QAction(T("NotesLineSpacing1"), this);
    m_a.spacing1->setCheckable(true);
    connect(m_a.spacing1, &QAction::triggered, this,
            [applySpacing]() { applySpacing(100); });
    m_a.spacing15 = new QAction(T("NotesLineSpacing15"), this);
    m_a.spacing15->setCheckable(true);
    connect(m_a.spacing15, &QAction::triggered, this,
            [applySpacing]() { applySpacing(150); });
    m_a.spacing2 = new QAction(T("NotesLineSpacing2"), this);
    m_a.spacing2->setCheckable(true);
    connect(m_a.spacing2, &QAction::triggered, this,
            [applySpacing]() { applySpacing(200); });

    m_a.insertDate = new QAction(T("NotesInsertDate"), this);
    connect(m_a.insertDate, &QAction::triggered, this, [this]() {
        m_editor->textCursor().insertText(
            QLocale().toString(QDate::currentDate(), QLocale::ShortFormat));
    });
    m_a.insertTime = new QAction(T("NotesInsertTime"), this);
    connect(m_a.insertTime, &QAction::triggered, this, [this]() {
        m_editor->textCursor().insertText(
            QLocale().toString(QTime::currentTime(), QLocale::ShortFormat));
    });
    m_a.insertDateTime = new QAction(T("NotesInsertDateTime"), this);
    connect(m_a.insertDateTime, &QAction::triggered, this, [this]() {
        m_editor->textCursor().insertText(QLocale().toString(
            QDateTime::currentDateTime(), QLocale::ShortFormat));
    });

    m_a.specialChars = new QAction(
        T("NotesSpecialChars") +
            accelSeq(QKeySequence(Qt::CTRL | Qt::Key_S)),
        this);
    connect(m_a.specialChars, &QAction::triggered, this,
            &NoteEditActions::showSpecialChars);

    auto bind = [this](const QKeySequence &seq, QAction *act) {
        auto *sc = new QShortcut(seq, m_editor);
        sc->setContext(Qt::WidgetShortcut);
        connect(sc, &QShortcut::activated, act, &QAction::trigger);
    };
    bind(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V), m_a.pastePlain);
    bind(QKeySequence(Qt::CTRL | Qt::Key_L), m_a.alignLeft);
    bind(QKeySequence(Qt::CTRL | Qt::Key_E), m_a.alignCenter);
    bind(QKeySequence(Qt::CTRL | Qt::Key_R), m_a.alignRight);
    bind(QKeySequence(Qt::CTRL | Qt::Key_S), m_a.specialChars);

    m_a.clearFormat = new QAction(T("NotesClearFormat"), this);
    registerThemeIcon(m_a.clearFormat, "edit-clear");
    connect(m_a.clearFormat, &QAction::triggered, this, [this]() {
        QTextCursor cur = m_editor->textCursor();
        if (!cur.hasSelection())
            return;
        cur.beginEditBlock();
        QTextCharFormat def;
        def.setFont(m_editor->font());
        cur.setCharFormat(def);
        cur.endEditBlock();
    });

    QList<QAction *> all = {
        m_a.undo,        m_a.redo,           m_a.cut,
        m_a.copy,        m_a.paste,          m_a.pastePlain,
        m_a.selectAll,   m_a.moreFonts,      m_a.styleRegular,
        m_a.bold,        m_a.italic,         m_a.underline,
        m_a.strike,      m_a.caseUpper,      m_a.caseLower,
        m_a.caseSwap,    m_a.textColor,      m_a.highlightNone,
        m_a.alignLeft,   m_a.alignCenter,    m_a.alignRight,
        m_a.listNone,    m_a.indentIncrease, m_a.indentDecrease,
        m_a.spacing1,    m_a.spacing15,      m_a.spacing2,
        m_a.insertDate,  m_a.insertTime,     m_a.insertDateTime,
        m_a.clearFormat,
        m_a.specialChars,
    };
    all.append(m_a.highlightColors);
    for (QAction *a : all) {
        QString tip = a->text();
        tip.replace(QLatin1Char('\t'), QStringLiteral("    "));
        a->setToolTip(tip);
    }
    for (QAction *la : std::as_const(m_a.list))
        la->setToolTip(la->text());

    m_paintedIcons = {
        {m_a.pastePlain, GPastePlain},
        {m_a.styleRegular, GRegular},
        {m_a.bold, GBold},
        {m_a.italic, GItalic},
        {m_a.underline, GUnderline},
        {m_a.strike, GStrike},
        {m_a.alignLeft, GAlignLeft},
        {m_a.alignCenter, GAlignCenter},
        {m_a.alignRight, GAlignRight},
        {m_a.listNone, GListNone},
        {m_a.indentIncrease, GIndentMore},
        {m_a.indentDecrease, GIndentLess},
        {m_a.insertDate, GInsert},
        {m_a.insertTime, GInsert},
        {m_a.insertDateTime, GInsert},
        {m_a.specialChars, GSpecialChars},
        {m_a.clearFormat, GClearFormat},
        {m_a.highlightNone, GHighlightNone},
        {m_a.undo, GUndo},
        {m_a.redo, GRedo},
        {m_a.cut, GCut},
        {m_a.copy, GCopy},
        {m_a.paste, GPaste},
        {m_a.selectAll, GSelectAll},
    };
    buildPaintedIcons();

    connect(m_editor->document(), &QTextDocument::undoAvailable,
            this, &NoteEditActions::refresh);
    connect(m_editor->document(), &QTextDocument::redoAvailable,
            this, &NoteEditActions::refresh);
    connect(m_editor, &QTextEdit::textChanged,
            this, &NoteEditActions::refresh);
    connect(m_editor, &QTextEdit::selectionChanged,
            this, &NoteEditActions::refresh);
    connect(m_editor, &QTextEdit::cursorPositionChanged,
            this, &NoteEditActions::refresh);
    connect(m_editor, &QTextEdit::currentCharFormatChanged, this,
            [this](const QTextCharFormat &) {
                refresh();
                updateColorIcons();
            });
    connect(QApplication::clipboard(), &QClipboard::dataChanged,
            this, &NoteEditActions::refresh);
}

void NoteEditActions::registerThemeIcon(QAction *action,
                                        const char *themeName)
{
    const QString name = QString::fromUtf8(themeName);
    m_themeIcons.append(qMakePair(action, name));
    const QIcon icon = QIcon::fromTheme(name);
    if (!icon.isNull())
        action->setIcon(icon);
}

void NoteEditActions::applyThemeIcons()
{
    for (const auto &entry : std::as_const(m_themeIcons)) {
        const QIcon icon = QIcon::fromTheme(entry.second);
        if (!icon.isNull())
            entry.first->setIcon(icon);
    }
    buildPaintedIcons();
}

void NoteEditActions::setThemeTint(const QColor &tint, bool repaint)
{
    if (!tint.isValid() || tint == m_themeTint)
        return;
    m_themeTint = tint;
    if (repaint) {
        buildPaintedIcons();
        updateColorIcons();
    }
}

QColor NoteEditActions::currentTint() const
{
    if (m_themeTint.isValid())
        return m_themeTint;
    return QApplication::palette().color(QPalette::Text);
}

void NoteEditActions::buildPaintedIcons()
{
    if (!m_editor)
        return;
    const QColor c = currentTint();
    for (const auto &e : std::as_const(m_paintedIcons)) {
        if (!e.first)
            continue;
        const char *name = nullptr;
        switch (e.second) {
        case GIndentMore:
            name = "text-indent-increase-16-regular";
            break;
        case GIndentLess:
            name = "text-indent-decrease-16-regular";
            break;
        case GBold:
            name = "text-bold-16-regular";
            break;
        case GItalic:
            name = "text-italic-16-regular";
            break;
        case GUnderline:
            name = "text-underline-16-filled";
            break;
        case GStrike:
            name = "text-strikethrough-16-regular";
            break;
        case GRegular:
            name = "text-16-regular";
            break;
        case GAlignLeft:
            name = "text-align-left-16-regular";
            break;
        case GAlignCenter:
            name = "text-align-center-16-regular";
            break;
        case GAlignRight:
            name = "text-align-right-16-regular";
            break;
        case GInsert:
            name = "calendar-clock-16-regular";
            break;
        case GPastePlain:
            name = "clipboard-letter-16-regular";
            break;
        case GListNone:
            name = "apps-list-20-regular";
            break;
        case GSpecialChars:
            name = "symbols-16-regular";
            break;
        case GClearFormat:
            name = "eraser-20-regular";
            break;
        case GHighlightNone:
            name = "highlight-16-regular";
            break;
        case GUndo:
            name = "arrow-undo-16-regular";
            break;
        case GRedo:
            name = "arrow-redo-16-regular";
            break;
        case GCut:
            name = "cut-16-regular";
            break;
        case GCopy:
            name = "copy-16-regular";
            break;
        case GPaste:
            name = "clipboard-paste-16-regular";
            break;
        case GSelectAll:
            name = "app-folder-hint-20-regular";
            break;
        }
        if (!name)
            continue;
        const QIcon ic = fluentIcon(name, c);
        if (!ic.isNull())
            e.first->setIcon(ic);
    }
}

void NoteEditActions::applyFontSize(int pt)
{
    if (!m_editor)
        return;
    QTextCharFormat f;
    f.setFontPointSize(qBound(1, pt, 99));
    m_editor->mergeCurrentCharFormat(f);
    refresh();
}

int NoteEditActions::currentFontSize() const
{
    if (!m_editor)
        return 10;
    qreal ps = m_editor->textCursor().charFormat().fontPointSize();
    if (ps <= 0.0)
        ps = m_editor->currentFont().pointSizeF();
    if (ps <= 0.0)
        ps = QFontInfo(m_editor->currentFont()).pointSizeF();
    if (ps <= 0.0)
        ps = 10.0;
    return qBound(1, qRound(ps), 99);
}

void NoteEditActions::refresh()
{
    if (!m_editor)
        return;

    const bool ro = m_editor->isReadOnly();
    const bool sel = m_editor->textCursor().hasSelection();

    m_a.undo->setEnabled(!ro && m_editor->document()->isUndoAvailable());
    m_a.redo->setEnabled(!ro && m_editor->document()->isRedoAvailable());
    m_a.cut->setEnabled(!ro && sel);
    m_a.copy->setEnabled(sel);

    const QMimeData *mime = QApplication::clipboard()->mimeData();
    m_a.paste->setEnabled(!ro && mime &&
                          (mime->hasText() || mime->hasHtml()));
    m_a.pastePlain->setEnabled(!ro && mime && mime->hasText());

    m_a.selectAll->setEnabled(!m_editor->document()->isEmpty());

    for (QAction *fa : std::as_const(m_a.fonts))
        fa->setEnabled(!ro);
    m_a.moreFonts->setEnabled(!ro);
    m_a.styleRegular->setEnabled(!ro);
    m_a.bold->setEnabled(!ro);
    m_a.italic->setEnabled(!ro);
    m_a.underline->setEnabled(!ro);
    m_a.strike->setEnabled(!ro);
    m_a.caseUpper->setEnabled(!ro && sel);
    m_a.caseLower->setEnabled(!ro && sel);
    m_a.caseSwap->setEnabled(!ro && sel);
    m_a.textColor->setEnabled(!ro);
    m_a.highlightNone->setEnabled(!ro);
    for (QAction *ha : std::as_const(m_a.highlightColors))
        ha->setEnabled(!ro);
    m_a.alignLeft->setEnabled(!ro);
    m_a.alignCenter->setEnabled(!ro);
    m_a.alignRight->setEnabled(!ro);
    m_a.listNone->setEnabled(!ro);
    m_a.indentIncrease->setEnabled(!ro);
    m_a.indentDecrease->setEnabled(!ro);
    m_a.spacing1->setEnabled(!ro);
    m_a.spacing15->setEnabled(!ro);
    m_a.spacing2->setEnabled(!ro);
    m_a.insertDate->setEnabled(!ro);
    m_a.insertTime->setEnabled(!ro);
    m_a.insertDateTime->setEnabled(!ro);
    m_a.clearFormat->setEnabled(!ro && sel);
    m_a.specialChars->setEnabled(!ro);

    const QTextCharFormat cf = m_editor->textCursor().charFormat();
    m_a.bold->setChecked(cf.fontWeight() >= QFont::Bold);
    m_a.italic->setChecked(cf.fontItalic());
    m_a.underline->setChecked(cf.fontUnderline());
    m_a.strike->setChecked(cf.fontStrikeOut());

    const QString fam = m_editor->currentFont().family();
    for (QAction *fa : std::as_const(m_a.fonts))
        fa->setChecked(
            fa->text().compare(fam, Qt::CaseInsensitive) == 0);

    const Qt::Alignment al = m_editor->alignment();
    m_a.alignLeft->setChecked(al.testFlag(Qt::AlignLeft));
    m_a.alignCenter->setChecked(al.testFlag(Qt::AlignHCenter));
    m_a.alignRight->setChecked(al.testFlag(Qt::AlignRight));

    const QTextBlockFormat bf =
        m_editor->textCursor().block().blockFormat();
    const bool prop =
        bf.lineHeightType() == QTextBlockFormat::ProportionalHeight;
    m_a.spacing1->setChecked(prop && bf.lineHeight() == 100.0);
    m_a.spacing15->setChecked(prop && bf.lineHeight() == 150.0);
    m_a.spacing2->setChecked(prop && bf.lineHeight() == 200.0);

    QTextCursor c = m_editor->textCursor();
    const QTextList *l = c.currentList();
    const QTextListFormat::Style cur =
        l ? l->format().style() : QTextListFormat::Style(0);
    m_a.listNone->setChecked(cur == QTextListFormat::Style(0));
    for (int i = 0; i < m_a.list.size(); ++i)
        m_a.list[i]->setChecked(kListStyles[i] == cur);
}

void NoteEditActions::updateColorIcons()
{
    if (!m_editor || !m_a.textColor)
        return;

    const QColor tint = currentTint();
    QColor fill;
    const QBrush fg =
        m_editor->textCursor().charFormat().foreground();
    if (fg.style() == Qt::SolidPattern && fg.color().isValid())
        fill = fg.color();
    const QIcon ic = textColorIcon(tint, fill);
    if (!ic.isNull())
        m_a.textColor->setIcon(ic);
}

void NoteEditActions::showTextColorMenu(const QPoint &pos)
{
    if (!m_editor || m_editor->isReadOnly())
        return;

    auto *m = new QMenu(m_editor);
    m->setObjectName(QStringLiteral("notesTextColorMenu"));

    auto *gridW = new QWidget;
    auto *grid = new QGridLayout(gridW);
    grid->setContentsMargins(6, 6, 6, 6);
    grid->setSpacing(3);

    const QColor border = currentTint();
    auto makeBtn = [](const QIcon &ic, const QString &tip) {
        auto *b = new QPushButton;
        b->setFixedSize(26, 26);
        b->setIconSize(QSize(18, 18));
        b->setIcon(ic);
        b->setToolTip(tip);
        b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::NoFocus);
        return b;
    };

    QPushButton *defBtn =
        makeBtn(tcSwatchIcon(QColor(0, 0, 0, 0), border),
                T("NotesColorDefault"));
    grid->addWidget(defBtn, 0, 0);
    connect(defBtn, &QPushButton::clicked, m, [this, m]() {
        QTextCharFormat f;
        f.setForeground(QBrush(Qt::NoBrush));
        m_editor->mergeCurrentCharFormat(f);
        updateColorIcons();
        m->hide();
    });

    for (int i = 0; i < 11; ++i) {
        const QColor c = QColor(QLatin1String(kTextColorHex[i]));
        QPushButton *b = makeBtn(tcSwatchIcon(c, border), QString());
        grid->addWidget(b, (i + 1) / 4, (i + 1) % 4);
        connect(b, &QPushButton::clicked, m, [this, m, c]() {
            m_editor->setTextColor(c);
            updateColorIcons();
            m->hide();
        });
    }

    auto *wa = new QWidgetAction(m);
    wa->setDefaultWidget(gridW);
    m->addAction(wa);
    connect(m, &QMenu::aboutToHide, m, &QObject::deleteLater);
    m->popup(pos);
}

EditNoteBar::EditNoteBar(NoteEditActions *acts, QWidget *parent)
    : QWidget(parent)
    , m_acts(acts)
{
    setObjectName(QStringLiteral("notesEditBar"));

    m_acts->setThemeTint(palette().color(QPalette::Text));

    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    auto *lay = new BarFlowLayout(this);
    lay->setContentsMargins(14, 1, 14, 7);
    lay->setSpacing(3);

    const NoteActions &a = acts->actions();

    QHBoxLayout *g = nullptr;
    auto newGroup = [this, lay]() -> QHBoxLayout * {
        auto *cont = new QWidget(this);
        auto *gl = new QHBoxLayout(cont);
        gl->setContentsMargins(0, 0, 0, 0);
        gl->setSpacing(0);
        lay->addWidget(cont);
        return gl;
    };

    auto addBtn = [](QHBoxLayout *grp, QAction *act, int iconPx) {
        auto *b = new QPushButton(grp->parentWidget());
        b->setFixedSize(26, 26);
        b->setIconSize(QSize(iconPx, iconPx));
        auto sync = [b, act]() {
            b->setIcon(act->icon());
            b->setEnabled(act->isEnabled());
            b->setToolTip(act->toolTip());
        };
        sync();
        connect(act, &QAction::changed, b, sync);
        connect(b, &QPushButton::clicked, act, &QAction::trigger);
        grp->addWidget(b);
    };

    auto addSep = [this, lay]() {
        auto *sep = new QFrame(this);
        sep->setFrameShape(QFrame::VLine);
        sep->setFrameShadow(QFrame::Plain);
        sep->setFixedHeight(18);
        lay->addWidget(sep);
    };

    auto addMenuBtn = [](QHBoxLayout *grp, const char *objName,
                         const QString &tip, const QIcon &icon,
                         QMenu *menu) {
        auto *b = new QPushButton(grp->parentWidget());
        b->setObjectName(QString::fromUtf8(objName));
        b->setToolTip(tip);
        b->setFixedSize(26, 26);
        b->setIconSize(QSize(18, 18));
        b->setIcon(icon);
        connect(b, &QPushButton::clicked, b, [b, menu]() {
            menu->popup(b->mapToGlobal(QPoint(0, b->height())));
        });
        grp->addWidget(b);
        return b;
    };

    g = newGroup();
    addBtn(g, a.undo, 18);
    addBtn(g, a.redo, 18);
    addBtn(g, a.cut, 18);
    addBtn(g, a.copy, 18);
    addBtn(g, a.paste, 18);
    addBtn(g, a.pastePlain, 18);
    addBtn(g, a.selectAll, 18);
    addBtn(g, a.clearFormat, 18);
    addSep();

    g = newGroup();
    m_fontBtn = new FontBtn(this);
    m_fontBtn->setObjectName(QStringLiteral("notesFontButton"));
    m_fontBtn->setFixedHeight(26);
    m_fontBtn->setStyleSheet(QStringLiteral(
        "#notesFontButton { height: 24px; max-height: 24px;"
        " min-height: 24px; margin: 0px; padding: 0px; }"));
    auto *fontMenu = new FontMenu(this);
    for (QAction *fa : a.fonts)
        fontMenu->addAction(fa);
    fontMenu->addSeparator();
    fontMenu->addAction(a.moreFonts);
    connect(m_fontBtn, &QPushButton::clicked, this, [this, fontMenu]() {
        fontMenu->popup(
            m_fontBtn->mapToGlobal(QPoint(0, m_fontBtn->height())));
    });
    connect(fontMenu, &QMenu::aboutToShow, acts,
            &NoteEditActions::refresh);
    connect(a.moreFonts, &QAction::changed, this, [this]() {
        if (m_fontBtn)
            m_fontBtn->setEnabled(
                m_acts->actions().moreFonts->isEnabled());
    });
    g->addWidget(m_fontBtn);
    updateFontButton();
    m_fontBtn->setEnabled(a.moreFonts->isEnabled());
    connect(acts->editor(), &QTextEdit::currentCharFormatChanged, this,
            [this](const QTextCharFormat &) { updateFontButton(); });
    m_fontSizeGroup = new FontSizeGroup(acts, this);
    g->addWidget(m_fontSizeGroup);
    m_tcBtn = new QPushButton(this);
    m_tcBtn->setObjectName(QStringLiteral("notesTextColorButton"));
    m_tcBtn->setFixedSize(26, 26);
    m_tcBtn->setIconSize(QSize(18, 18));
    auto syncTc = [this]() {
        if (!m_tcBtn)
            return;
        const QAction *tc = m_acts->actions().textColor;
        if (!tc)
            return;
        m_tcBtn->setIcon(tc->icon());
        m_tcBtn->setToolTip(tc->toolTip());
        m_tcBtn->setEnabled(tc->isEnabled());
    };
    syncTc();
    connect(a.textColor, &QAction::changed, m_tcBtn, syncTc);
    connect(m_tcBtn, &QPushButton::clicked, this, [this]() {
        m_acts->showTextColorMenu(
            m_tcBtn->mapToGlobal(QPoint(0, m_tcBtn->height())));
    });
    g->addWidget(m_tcBtn);

    auto *hlMenu = new QMenu(this);
    hlMenu->addAction(a.highlightNone);
    hlMenu->addSeparator();
    for (QAction *ha : a.highlightColors)
        hlMenu->addAction(ha);
    m_hlBtn = new QPushButton(this);
    m_hlBtn->setObjectName(QStringLiteral("notesHighlightButton"));
    m_hlBtn->setToolTip(T("NotesBackgroundColor"));
    m_hlBtn->setFixedSize(26, 26);
    m_hlBtn->setIconSize(QSize(18, 18));
    connect(m_hlBtn, &QPushButton::clicked, this, [this, hlMenu]() {
        hlMenu->popup(
            m_hlBtn->mapToGlobal(QPoint(0, m_hlBtn->height())));
    });
    g->addWidget(m_hlBtn);
    updateHighlightIcon();
    connect(acts->editor(), &QTextEdit::currentCharFormatChanged, this,
            [this](const QTextCharFormat &) { updateHighlightIcon(); });
    addSep();

    g = newGroup();
    addBtn(g, a.styleRegular, 18);
    addBtn(g, a.bold, 18);
    addBtn(g, a.italic, 18);
    addBtn(g, a.underline, 18);
    addBtn(g, a.strike, 18);
    auto *caseMenu = new QMenu(this);
    caseMenu->addAction(a.caseUpper);
    caseMenu->addAction(a.caseLower);
    caseMenu->addAction(a.caseSwap);
    m_caseBtn = addMenuBtn(g, "notesCaseButton", T("NotesCase"),
                           fluentIcon("text-change-case-16-regular",
                                      palette().color(QPalette::Text)),
                           caseMenu);
    auto syncCase = [this]() {
        if (!m_caseBtn)
            return;
        const NoteActions &aa = m_acts->actions();
        m_caseBtn->setEnabled(aa.caseUpper && aa.caseUpper->isEnabled());
    };
    connect(a.caseUpper, &QAction::changed, this, syncCase);
    syncCase();
    addSep();

    g = newGroup();
    auto *alignMenu = new QMenu(this);
    alignMenu->addAction(a.alignLeft);
    alignMenu->addAction(a.alignCenter);
    alignMenu->addAction(a.alignRight);
    m_alignBtn = addMenuBtn(g, "notesAlignButton", T("NotesAlign"),
                            fluentIcon("text-align-left-16-regular",
                                       palette().color(QPalette::Text)),
                            alignMenu);

    addBtn(g, a.indentIncrease, 18);
    addBtn(g, a.indentDecrease, 18);

    m_listBtn = new QPushButton(this);
    m_listBtn->setObjectName(QStringLiteral("notesListButton"));
    m_listBtn->setToolTip(T("NotesList"));
    m_listBtn->setFixedSize(26, 26);
    m_listBtn->setIconSize(QSize(18, 18));
    auto *listMenu = new QMenu(m_listBtn);
    listMenu->addAction(a.listNone);
    listMenu->addSeparator();
    for (QAction *la : a.list)
        listMenu->addAction(la);
    connect(m_listBtn, &QPushButton::clicked, this, [this, listMenu]() {
        listMenu->popup(
            m_listBtn->mapToGlobal(QPoint(0, m_listBtn->height())));
    });
    g->addWidget(m_listBtn);
    const QIcon listIc = fluentIcon("apps-list-20-regular",
                                    palette().color(QPalette::Text));
    m_listBtn->setIcon(listIc);

    auto *spacingMenu = new QMenu(this);
    spacingMenu->addAction(a.spacing1);
    spacingMenu->addAction(a.spacing15);
    spacingMenu->addAction(a.spacing2);
    m_spacingBtn = addMenuBtn(g, "notesSpacingButton", T("NotesLineSpacing"),
                              fluentIcon("text-line-spacing-16-regular",
                                         palette().color(QPalette::Text)),
                              spacingMenu);
    addSep();

    g = newGroup();
    addBtn(g, a.specialChars, 18);
    auto *insertMenu = new QMenu(this);
    insertMenu->addAction(a.insertDate);
    insertMenu->addAction(a.insertTime);
    insertMenu->addAction(a.insertDateTime);
    m_insertBtn = addMenuBtn(g, "notesInsertButton", T("NotesInsert"),
                             fluentIcon("calendar-clock-16-regular",
                                        palette().color(QPalette::Text)),
                             insertMenu);

    auto *scInsert = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_D),
                                   acts->editor());
    scInsert->setContext(Qt::WidgetShortcut);
    connect(scInsert, &QShortcut::activated, this, [this, insertMenu]() {
        if (!isEnabled())
            return;
        QTextEdit *ed = m_acts->editor();
        insertMenu->popup(
            ed->viewport()->mapToGlobal(ed->cursorRect().center()));
    });

    {
        QVector<QLayoutItem *> items;
        while (lay->count() > 0)
            items.append(lay->takeAt(0));
        const int seq[] = {0, 1, 6, 7, 8, 5, 2, 3, 4};
        for (int idx : seq) {
            if (idx >= 0 && idx < items.size())
                lay->addItem(items[idx]);
        }
        lay->invalidate();
    }

}

void EditNoteBar::updateFontButton()
{
    syncFontBtn(m_fontBtn, m_acts, font());
}

void EditNoteBar::updateHighlightIcon()
{
    syncHlIcon(m_hlBtn, m_acts, palette());
}

void EditNoteBar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    switch (event->type()) {
    case QEvent::StyleChange:
    case QEvent::PaletteChange:
    case QEvent::ThemeChange: {
        m_acts->setThemeTint(palette().color(QPalette::Text), false);
        m_acts->applyThemeIcons();
        m_acts->updateColorIcons();
        updateHighlightIcon();
        updateFontButton();
        const QColor c = palette().color(QPalette::Text);
        const QIcon icList = fluentIcon("apps-list-20-regular", c);
        const QIcon icCase = fluentIcon("text-change-case-16-regular", c);
        const QIcon icAlign = fluentIcon("text-align-left-16-regular", c);
        const QIcon icSpace = fluentIcon("text-line-spacing-16-regular", c);
        const QIcon icInsert = fluentIcon("calendar-clock-16-regular", c);
        if (m_listBtn)
            m_listBtn->setIcon(icList);
        if (m_caseBtn)
            m_caseBtn->setIcon(icCase);
        if (m_alignBtn)
            m_alignBtn->setIcon(icAlign);
        if (m_spacingBtn)
            m_spacingBtn->setIcon(icSpace);
        if (m_insertBtn)
            m_insertBtn->setIcon(icInsert);
        break;
    }
    default:
        break;
    }
}

void EditNoteBar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    const int want = heightForWidth(width());
    if (want > 0 && maximumHeight() != want)
        setMaximumHeight(want);
}

NotesMenuStrip::NotesMenuStrip(NoteEditActions *acts, QWidget *parent)
    : QWidget(parent)
    , m_acts(acts)
{
    const NoteActions &a = acts->actions();

    setObjectName(QStringLiteral("notesMenuStrip"));
    setStyleSheet(QStringLiteral("#notesMenuStrip { padding-right: 0px; }"));

    QMetaObject::invokeMethod(this, [this]() {
        auto *m = qobject_cast<QMenu *>(parentWidget());
        if (!m)
            return;
        const QRect cr = contentsRect();
        blog(LOG_INFO,
             "[Workflow+][menu-ancho] menuW=%d stripW=%d hintW=%d "
             "contentW=%d padR=%d",
             m->width(), width(), sizeHint().width(), cr.width(),
             width() - cr.x() - cr.width());
    },
                              Qt::QueuedConnection);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(6, 4, 6, 6);
    root->setSpacing(4);

    auto addBtn = [this](QHBoxLayout *row, QAction *act, int iconPx) {
        auto *b = new QPushButton(this);
        b->setFixedSize(26, 26);
        b->setIconSize(QSize(iconPx, iconPx));
        auto sync = [b, act]() {
            b->setIcon(act->icon());
            b->setEnabled(act->isEnabled());
            b->setToolTip(act->toolTip());
        };
        sync();
        connect(act, &QAction::changed, b, sync);
        connect(b, &QPushButton::clicked, act, &QAction::trigger);
        row->addWidget(b);
    };

    auto addMenuBtn = [this](QHBoxLayout *row, const char *objName,
                             const QString &tip, const QIcon &icon,
                             QMenu *menu) -> QPushButton * {
        auto *b = new QPushButton(this);
        b->setObjectName(QString::fromUtf8(objName));
        b->setToolTip(tip);
        b->setFixedSize(26, 26);
        b->setIconSize(QSize(18, 18));
        b->setIcon(icon);
        connect(b, &QPushButton::clicked, b, [b, menu]() {
            menu->popup(b->mapToGlobal(QPoint(0, b->height())));
        });
        row->addWidget(b);
        return b;
    };

    auto addLabel = [this](QHBoxLayout *row, const char *key) {
        auto *lbl = new QLabel(T(key), this);
        row->addWidget(lbl, 0, Qt::AlignVCenter);
        row->addStretch(1);
    };

    auto *row1 = new QHBoxLayout;
    row1->setSpacing(0);
    root->addLayout(row1);

    row1->addStretch(1);

    m_fontBtn = new FontBtn(this);
    m_fontBtn->setObjectName(QStringLiteral("notesFontButton"));
    m_fontBtn->setFixedHeight(26);
    m_fontBtn->setStyleSheet(QStringLiteral(
        "#notesFontButton { height: 24px; max-height: 24px;"
        " min-height: 24px; margin: 0px; padding: 0px; }"));
    auto *fontMenu = new FontMenu(this);
    for (QAction *fa : a.fonts)
        fontMenu->addAction(fa);
    fontMenu->addSeparator();
    fontMenu->addAction(a.moreFonts);
    connect(m_fontBtn, &QPushButton::clicked, this,
            [this, fontMenu]() {
                fontMenu->popup(m_fontBtn->mapToGlobal(
                    QPoint(0, m_fontBtn->height())));
            });
    connect(fontMenu, &QMenu::aboutToShow, m_acts,
            &NoteEditActions::refresh);
    connect(a.moreFonts, &QAction::changed, this, [this]() {
        if (m_fontBtn)
            m_fontBtn->setEnabled(
                m_acts->actions().moreFonts->isEnabled());
    });
    row1->addWidget(m_fontBtn);
    updateFontButton();
    m_fontBtn->setEnabled(a.moreFonts->isEnabled());

    row1->addWidget(new FontSizeGroup(acts, this));

    m_tcBtn = new QPushButton(this);
    m_tcBtn->setObjectName(QStringLiteral("notesTextColorButton"));
    m_tcBtn->setFixedSize(26, 26);
    m_tcBtn->setIconSize(QSize(18, 18));
    auto syncTc = [this]() {
        if (!m_tcBtn)
            return;
        const QAction *tc = m_acts->actions().textColor;
        if (!tc)
            return;
        m_tcBtn->setIcon(tc->icon());
        m_tcBtn->setToolTip(tc->toolTip());
        m_tcBtn->setEnabled(tc->isEnabled());
    };
    syncTc();
    connect(a.textColor, &QAction::changed, m_tcBtn, syncTc);
    connect(m_tcBtn, &QPushButton::clicked, this, [this]() {
        m_acts->showTextColorMenu(
            m_tcBtn->mapToGlobal(QPoint(0, m_tcBtn->height())));
    });
    row1->addWidget(m_tcBtn);

    auto *hlMenu = new QMenu(this);
    hlMenu->addAction(a.highlightNone);
    hlMenu->addSeparator();
    for (QAction *ha : a.highlightColors)
        hlMenu->addAction(ha);
    m_hlBtn = new QPushButton(this);
    m_hlBtn->setObjectName(QStringLiteral("notesHighlightButton"));
    m_hlBtn->setToolTip(T("NotesBackgroundColor"));
    m_hlBtn->setFixedSize(26, 26);
    m_hlBtn->setIconSize(QSize(18, 18));
    connect(m_hlBtn, &QPushButton::clicked, this, [this, hlMenu]() {
        hlMenu->popup(
            m_hlBtn->mapToGlobal(QPoint(0, m_hlBtn->height())));
    });
    row1->addWidget(m_hlBtn);
    updateHighlightIcon();

    connect(m_acts->editor(), &QTextEdit::currentCharFormatChanged,
            this, [this](const QTextCharFormat &) {
                updateFontButton();
                updateHighlightIcon();
            });

    auto *row2 = new QHBoxLayout;
    row2->setSpacing(0);
    addLabel(row2, "NotesStyle");
    addBtn(row2, a.styleRegular, 18);
    addBtn(row2, a.bold, 18);
    addBtn(row2, a.italic, 18);
    addBtn(row2, a.underline, 18);
    addBtn(row2, a.strike, 18);
    auto *caseMenu = new QMenu(this);
    caseMenu->addAction(a.caseUpper);
    caseMenu->addAction(a.caseLower);
    caseMenu->addAction(a.caseSwap);
    QPushButton *caseBtn =
        addMenuBtn(row2, "notesCaseButton", T("NotesCase"),
                   fluentIcon("text-change-case-16-regular",
                              palette().color(QPalette::Text)),
                   caseMenu);
    auto syncCase = [caseBtn, acts]() {
        const NoteActions &aa = acts->actions();
        if (caseBtn)
            caseBtn->setEnabled(
                aa.caseUpper && aa.caseUpper->isEnabled());
    };
    connect(a.caseUpper, &QAction::changed, this, syncCase);
    syncCase();
    root->addLayout(row2);

    auto *row3 = new QHBoxLayout;
    row3->setSpacing(0);
    addLabel(row3, "NotesParagraph");
    auto *alignMenu = new QMenu(this);
    alignMenu->addAction(a.alignLeft);
    alignMenu->addAction(a.alignCenter);
    alignMenu->addAction(a.alignRight);
    addMenuBtn(row3, "notesAlignButton", T("NotesAlign"),
               fluentIcon("text-align-left-16-regular",
                          palette().color(QPalette::Text)),
               alignMenu);
    addBtn(row3, a.indentIncrease, 18);
    addBtn(row3, a.indentDecrease, 18);
    auto *listMenu = new QMenu(this);
    listMenu->addAction(a.listNone);
    listMenu->addSeparator();
    for (QAction *la : a.list)
        listMenu->addAction(la);
    addMenuBtn(row3, "notesListButton", T("NotesList"),
               fluentIcon("apps-list-20-regular",
                          palette().color(QPalette::Text)),
               listMenu);
    auto *spacingMenu = new QMenu(this);
    spacingMenu->addAction(a.spacing1);
    spacingMenu->addAction(a.spacing15);
    spacingMenu->addAction(a.spacing2);
    addMenuBtn(row3, "notesSpacingButton", T("NotesLineSpacing"),
               fluentIcon("text-line-spacing-16-regular",
                          palette().color(QPalette::Text)),
               spacingMenu);
    root->addLayout(row3);

    auto *row4 = new QHBoxLayout;
    row4->setSpacing(0);
    addLabel(row4, "NotesInsert");
    addBtn(row4, a.specialChars, 18);
    auto *insertMenu = new QMenu(this);
    insertMenu->addAction(a.insertDate);
    insertMenu->addAction(a.insertTime);
    insertMenu->addAction(a.insertDateTime);
    addMenuBtn(row4, "notesInsertButton", T("NotesInsert"),
               fluentIcon("calendar-clock-16-regular",
                          palette().color(QPalette::Text)),
               insertMenu);
    root->addLayout(row4);

}

void NotesMenuStrip::updateFontButton()
{
    syncFontBtn(m_fontBtn, m_acts, font());
}

void NotesMenuStrip::updateHighlightIcon()
{
    syncHlIcon(m_hlBtn, m_acts, palette());
}
