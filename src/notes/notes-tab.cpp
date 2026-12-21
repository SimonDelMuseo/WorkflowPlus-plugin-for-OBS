#include "notes-tab.hpp"
#include "editor-model.hpp"
#include "editor-ui-helpers.hpp"
#include "edit-note-bar.hpp"
#include "menu-context.hpp"

#include <obs-module.h>

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLineEdit>
#include <QMenu>
#include <QPaintEvent>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QShortcut>
#include <QSignalBlocker>
#include <QTabBar>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QTimer>
#include <QVariant>
#include <QWidgetAction>
#include <QVBoxLayout>

static void loadNoteText(QTextEdit *ed, const QString &text)
{
    const QString t = text.trimmed();
    if (t.startsWith(QLatin1String("<!DOCTYPE")) ||
        t.startsWith(QLatin1String("<html")) ||
        t.contains(QLatin1String("<meta name=\"qrichtext\"")))
        ed->setHtml(text);
    else
        ed->setPlainText(text);

    QTextCursor c = ed->textCursor();
    c.clearSelection();
    c.movePosition(QTextCursor::Start);
    ed->setTextCursor(c);
    ed->setCurrentCharFormat(QTextCharFormat());
}


static QIcon swatchIcon(const QColor &fill, const QColor &border)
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


static const char *const kNoteDefaultColor = "#fff475";
static const char *const kNoteColors[14] = {
    "#f28b82", "#fbbc04", "#fff475", "#ffff99",
    "#ccff90", "#a7ffeb", "#cbf0f8",
    "#aecbfa", "#d7aefb", "#fdcfe8", "#e6c9a8",
    "#c0c1c2", "#e7e7e7", "#191a1b",
};

static QColor noteColorOf(const QString &hex)
{
    const QColor c(hex);
    return c.isValid() ? c : QColor(QLatin1String(kNoteDefaultColor));
}

static const QPixmap &noteTexture()
{
    static const QPixmap pm(
        QStringLiteral(":/icons/textura-papel-nota.png"));
    return pm;
}

static QPixmap scaledNoteTexture(const QSize &need)
{
    static QHash<QSize, QPixmap> cache;
    const QPixmap &tex = noteTexture();
    if (tex.isNull() || need.isEmpty())
        return QPixmap();
    if (cache.contains(need))
        return cache.value(need);
    if (cache.size() > 8)
        cache.clear();
    const qreal s = qMax(qreal(need.width()) / tex.width(),
                         qreal(need.height()) / tex.height());
    const QPixmap cov = tex.scaled(
        QSize(int(tex.width() * s + 0.999), int(tex.height() * s + 0.999)),
        Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    cache.insert(need, cov);
    return cov;
}

static const qreal kNoteTextureOpacity = 0.9;

static void paintNoteBackground(QPainter &p, const QRect &rect,
                                const QColor &tint)
{
    p.save();
    p.setClipRect(rect);
    p.fillRect(rect, tint);
    const QPixmap cov = scaledNoteTexture(rect.size());
    if (!cov.isNull()) {
        p.setOpacity(kNoteTextureOpacity);
        p.drawPixmap(rect.x(), rect.y(), cov);
    }
    p.restore();
}

class NotesTabBar : public QTabBar
{
public:
    using QTabBar::QTabBar;

protected:
    void paintEvent(QPaintEvent *ev) override
    {
        QTabBar::paintEvent(ev);

        QPainter p(this);
        for (int i = 0; i < count(); ++i) {
            const QColor c = tabData(i).value<QColor>();
            if (!c.isValid())
                continue;
            const QRect r = tabRect(i);
            paintNoteBackground(p, r, c);

            const int lum = int(0.299 * c.red() +
                                0.587 * c.green() +
                                0.114 * c.blue());
            QColor fg = lum > 140 ? QColor(Qt::black) : QColor(Qt::white);
            if (i != currentIndex()) {
                fg = QColor(
                    (fg.red()   * 140 + c.red()   * 115) / 255,
                    (fg.green() * 140 + c.green() * 115) / 255,
                    (fg.blue()  * 140 + c.blue()  * 115) / 255);
            }
            p.setPen(fg);
            p.setFont(font());
            p.drawText(r, Qt::AlignCenter, tabText(i));
        }
    }
};

static QHash<QString, QJsonObject *> &notesMaps()
{
    static QHash<QString, QJsonObject *> maps;
    return maps;
}

static QSet<QString> &notesLoadedPaths()
{
    static QSet<QString> loaded;
    return loaded;
}

static QJsonObject *notesMap(const QString &path)
{
    QJsonObject *&m = notesMaps()[path];
    if (!m)
        m = new QJsonObject;
    return m;
}

static QString notesDataDir()
{
    const QString base = qEnvironmentVariable("APPDATA");
    return base.isEmpty()
        ? QDir::homePath() + QStringLiteral("/Workflow+")
        : base + QStringLiteral("/Workflow+");
}

NotesTab::NotesTab(const QString &jsonFile, EditorModel *model,
                   QWidget *parent)
    : QWidget(parent)
    , model(model)
{
    m_jsonFile = jsonFile;
    m_jsonPath = notesDataDir() + QStringLiteral("/") + jsonFile;
    data = notesMap(m_jsonPath);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(4);

    content = new QWidget(this);
    content->setObjectName("notesContent");
    auto *contentLay = new QVBoxLayout(content);
    contentLay->setContentsMargins(0, 0, 0, 0);
    contentLay->setSpacing(4);

    auto *topRow = new QHBoxLayout();
    topRow->setContentsMargins(0, 0, 0, 0);
    topRow->setSpacing(4);

    bar = new NotesTabBar(content);
    bar->setObjectName("notesTabBar");
    bar->setTabsClosable(false);
    bar->setExpanding(false);
    topRow->addWidget(bar);

    addBtn = new QPushButton(content);
    addBtn->setObjectName("notesAddTabButton");
    addBtn->setProperty("class", "icon-plus");
    addBtn->setIconSize(QSize(14, 14));
    addBtn->setFixedSize(18, 18);
    addBtn->setStyleSheet(QStringLiteral(
        "#notesAddTabButton { height: 18px; max-height: 18px;"
        " min-height: 18px; margin: 0px; padding: 0px; }"));
    topRow->addWidget(addBtn);

    dupBtn = new QPushButton(content);
    dupBtn->setObjectName("notesDuplicateTabButton");
    dupBtn->setIconSize(QSize(14, 14));
    dupBtn->setFixedSize(18, 18);
    dupBtn->setStyleSheet(QStringLiteral(
        "#notesDuplicateTabButton { height: 18px; max-height: 18px;"
        " min-height: 18px; margin: 0px; padding: 0px; }"));
    editorui::SetButtonIcon(
        dupBtn, editorui::GetIconPath("Duplicate.svg").c_str());
    dupBtn->setToolTip(
        QString::fromUtf8(obs_module_text("NotesDuplicate")) +
        QStringLiteral("\tAlt+D"));
    topRow->addWidget(dupBtn);

    colorBtn = new QPushButton(content);
    colorBtn->setObjectName("notesColorTabButton");
    colorBtn->setIconSize(QSize(14, 14));
    colorBtn->setFixedSize(18, 18);
    colorBtn->setStyleSheet(QStringLiteral(
        "#notesColorTabButton { height: 18px; max-height: 18px;"
        " min-height: 18px; margin: 0px; padding: 0px; }"));
    colorBtn->setIcon(swatchIcon(QColor(QLatin1String(kNoteDefaultColor)),
                                 palette().color(QPalette::Text)));
    colorBtn->setToolTip(
        QString::fromUtf8(obs_module_text("NotesNoteColor")));
    topRow->addWidget(colorBtn);

    delBtn = new QPushButton(content);
    delBtn->setObjectName("notesDeleteTabButton");
    delBtn->setProperty("class", "icon-trash");
    delBtn->setIconSize(QSize(14, 14));
    delBtn->setFixedSize(18, 18);
    delBtn->setStyleSheet(QStringLiteral(
        "#notesDeleteTabButton { height: 18px; max-height: 18px;"
        " min-height: 18px; margin: 0px; padding: 0px; }"));
    topRow->addWidget(delBtn);

    lockBtn = new QCheckBox(content);
    lockBtn->setObjectName("notesLockTabButton");
    lockBtn->setProperty("class", "indicator-lock");
    lockBtn->setCheckable(true);
    lockBtn->setChecked(false);
    lockBtn->setFixedSize(18, 18);
    lockBtn->setStyleSheet(QStringLiteral(
        "#notesLockTabButton { height: 18px; max-height: 18px;"
        " min-height: 18px; margin: 0px; padding: 0px; }"));
    lockBtn->setToolTip(
        QString::fromUtf8(obs_module_text("NotesLock")) +
        QStringLiteral("\tAlt+L"));
    topRow->addWidget(lockBtn);
    topRow->addStretch();

    contentLay->addLayout(topRow);

    editor = new QTextEdit(content);
    editor->setObjectName("notesEditor");
    editor->setAcceptRichText(true);
    editor->setPlaceholderText(obs_module_text("NotesPlaceholder"));
    editorFocusPolicy = editor->focusPolicy();
    editor->setSizePolicy(editor->sizePolicy().horizontalPolicy(),
                          QSizePolicy::Expanding);
    contentLay->addWidget(editor);

    editor->viewport()->installEventFilter(this);

    editActions = new NoteEditActions(editor, this);
    editBar = new EditNoteBar(editActions, this);
    contentLay->insertWidget(0, editBar);

    layout->addWidget(content);

    editor->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(editor, &QWidget::customContextMenuRequested, this,
            [this](const QPoint &pos) {
                MenuContext menu(editActions, this);
                menu.exec(editor->mapToGlobal(pos));
            });

    load();

    saveTimer = new QTimer(this);
    saveTimer->setSingleShot(true);
    saveTimer->setInterval(400);
    connect(saveTimer, &QTimer::timeout, this, [this]() { flush(); });

    connect(editor, &QTextEdit::textChanged, this, [this]() {
        if (loading || currentUuid.isEmpty())
            return;
        const int i = bar->currentIndex();
        if (i < 0 || i >= int(tabs.size()))
            return;
        tabs[i].text = editor->toHtml();
        uiDirty = fileDirty = true;
        scheduleSave();
    });

    connect(bar, &QTabBar::currentChanged,
            this, &NotesTab::onBarCurrentChanged);
    connect(bar, &QTabBar::tabCloseRequested,
            this, &NotesTab::onTabCloseRequested);
    connect(bar, &QTabBar::tabBarDoubleClicked,
            this, &NotesTab::startRename);
    connect(addBtn, &QPushButton::clicked,
            this, &NotesTab::onAddTab);
    connect(delBtn, &QPushButton::clicked, this, [this]() {
        const int idx = bar->currentIndex();
        if (idx >= 0)
            onTabCloseRequested(idx);
    });
    connect(dupBtn, &QPushButton::clicked,
            this, &NotesTab::duplicateTab);
    connect(lockBtn, &QCheckBox::toggled,
            this, &NotesTab::setNoteLocked);

    connect(colorBtn, &QPushButton::clicked,
            this, &NotesTab::showNoteColorMenu);

    auto *scDup = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_D), this);
    scDup->setContext(Qt::WidgetWithChildrenShortcut);
    connect(scDup, &QShortcut::activated, this, &NotesTab::duplicateTab);
    auto *scLock = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_L), this);
    scLock->setContext(Qt::WidgetWithChildrenShortcut);
    connect(scLock, &QShortcut::activated, this, [this]() {
        const int i = bar->currentIndex();
        if (!currentUuid.isEmpty() && i >= 0 && i < int(tabs.size()))
            setNoteLocked(!tabs[i].locked);
    });

    connect(model, &EditorModel::sceneChanged,
            this, &NotesTab::refresh);
    connect(model, &EditorModel::modelUpdated,
            this, &NotesTab::refresh);

}

NotesTab::~NotesTab()
{
    flush();
}

void NotesTab::load()
{
    if (notesLoadedPaths().contains(m_jsonPath))
        return;

    QFile f(m_jsonPath);
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        *data = doc.isObject() ? doc.object() : QJsonObject();
        notesLoadedPaths().insert(m_jsonPath);
    } else if (!f.exists()) {
        notesLoadedPaths().insert(m_jsonPath);
    }
}

QString NotesTab::jsonFileForCurrent() const
{
    return m_jsonFile;
}

void NotesTab::scheduleSave()
{
    saveTimer->start();
}

void NotesTab::loadEntity(const QString &uuid)
{
    tabs.clear();
    int active = 0;
    const QJsonValue v = data->value(uuid);

    if (v.isString()) {
        NoteTab nt;
        nt.name = defaultTabName();
        nt.text = v.toString();
        tabs.append(nt);

        QJsonArray arr;
        QJsonObject o;
        o.insert(QStringLiteral("name"), nt.name);
        o.insert(QStringLiteral("text"), nt.text);
        arr.append(o);
        QJsonObject obj;
        obj.insert(QStringLiteral("tabs"), arr);
        obj.insert(QStringLiteral("active"), 0);
        data->insert(uuid, obj);
        fileDirty = true;
    } else if (v.isObject()) {
        const QJsonObject o = v.toObject();
        const QJsonArray arr = o.value(QStringLiteral("tabs")).toArray();
        for (const QJsonValue &e : arr) {
            const QJsonObject eo = e.toObject();
            NoteTab nt;
            nt.name = eo.value(QStringLiteral("name")).toString();
            nt.text = eo.value(QStringLiteral("text")).toString();
            nt.color = eo.value(QStringLiteral("color")).toString();
            nt.locked = eo.value(QStringLiteral("locked")).toBool(false);
            if (nt.name.isEmpty())
                nt.name = defaultTabName();
            tabs.append(nt);
        }
        active = o.value(QStringLiteral("active")).toInt(0);
    }

    if (tabs.isEmpty())
        tabs.append({defaultTabName(), QString()});
    if (active < 0 || active >= int(tabs.size()))
        active = 0;

    clearBar();
    for (const NoteTab &nt : tabs)
        bar->addTab(nt.name);
    bar->setCurrentIndex(active);

    loadNoteText(editor, tabs[active].text);
}

QJsonObject NotesTab::serializeEntity() const
{
    QJsonArray arr;
    for (const NoteTab &nt : tabs) {
        QJsonObject o;
        o.insert(QStringLiteral("name"), nt.name);
        o.insert(QStringLiteral("text"), nt.text);
        if (!nt.color.isEmpty())
            o.insert(QStringLiteral("color"), nt.color);
        if (nt.locked)
            o.insert(QStringLiteral("locked"), true);
        arr.append(o);
    }
    QJsonObject obj;
    obj.insert(QStringLiteral("tabs"), arr);
    obj.insert(QStringLiteral("active"), bar->currentIndex());
    return obj;
}

QString NotesTab::defaultTabName() const
{
    return QString(obs_module_text("NotesTabNew")).arg(1);
}

void NotesTab::flush()
{
    if (uiDirty && !currentUuid.isEmpty()) {
        data->insert(currentUuid, serializeEntity());
        uiDirty = false;
        fileDirty = true;
    }

    QSet<QString> pending = m_failedPaths;
    if (fileDirty)
        pending.insert(m_jsonPath);
    if (pending.isEmpty())
        return;

    for (const QString &path : pending) {
        if (!notesLoadedPaths().contains(path))
            continue;

        QDir().mkpath(QFileInfo(path).absolutePath());

        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly))
            continue;

        f.write(QJsonDocument(*notesMap(path))
                    .toJson(QJsonDocument::Indented));
        if (f.commit()) {
            m_failedPaths.remove(path);
            if (path == m_jsonPath)
                fileDirty = false;
        }
    }
}

void NotesTab::refresh()
{
    const QString uuid = uuidForCurrent();
    if (refreshed && uuid == currentUuid)
        return;
    refreshed = true;
    cancelRename();

    if (!currentUuid.isEmpty() && uiDirty) {
        data->insert(currentUuid, serializeEntity());
        uiDirty = false;
        fileDirty = true;
    }
    flush();

    const QString want = notesDataDir() + QStringLiteral("/") +
                         jsonFileForCurrent();
    if (want != m_jsonPath) {
        if (fileDirty) {
            m_failedPaths.insert(m_jsonPath);
            fileDirty = false;
        }
        m_jsonPath = want;
        data = notesMap(m_jsonPath);
    }
    load();

    currentUuid = uuid;

    loading = true;
    const QSignalBlocker barBlock(bar);
    const QSignalBlocker edBlock(editor);

    if (uuid.isEmpty()) {
        onNoEntity();
    } else {
        loadEntity(uuid);
        editor->setEnabled(true);
        editBar->setEnabled(true);
        addBtn->setEnabled(true);
        delBtn->setEnabled(true);
        dupBtn->setEnabled(true);
        lockBtn->setEnabled(true);
        colorBtn->setEnabled(true);
        editor->setPlaceholderText(obs_module_text("NotesPlaceholder"));
        onEntityPresent();
    }

    loading = false;
    applyNoteAppearance();

    if (fileDirty || !m_failedPaths.isEmpty())
        scheduleSave();
}

void NotesTab::onNoEntity()
{
    tabs.clear();
    clearBar();
    editor->clear();
    editor->setEnabled(false);
    editBar->setEnabled(false);
    addBtn->setEnabled(false);
    delBtn->setEnabled(false);
    dupBtn->setEnabled(false);
    lockBtn->setEnabled(false);
    colorBtn->setEnabled(false);
    editor->setPlaceholderText(obs_module_text("NoSourceSelected"));
}

void NotesTab::onBarCurrentChanged(int index)
{
    if (loading || currentUuid.isEmpty() ||
        index < 0 || index >= int(tabs.size()))
        return;

    loading = true;
    const QSignalBlocker blocker(editor);
    loadNoteText(editor, tabs[index].text);
    loading = false;

    applyNoteAppearance();

    uiDirty = fileDirty = true;
    scheduleSave();
}

void NotesTab::onTabCloseRequested(int index)
{
    if (loading || currentUuid.isEmpty())
        return;
    if (tabs.size() <= 1)
        return;

    tabs.removeAt(index);

    int active = bar->currentIndex();
    if (index < active)
        --active;
    else if (index == active)
        active = qBound(0, active, int(tabs.size()) - 1);

    loading = true;
    {
        const QSignalBlocker blocker(bar);
        bar->removeTab(index);
        bar->setCurrentIndex(active);
    }
    {
        const QSignalBlocker blocker(editor);
        loadNoteText(editor, tabs[active].text);
    }
    loading = false;

    applyNoteAppearance();

    uiDirty = fileDirty = true;
    scheduleSave();
}

void NotesTab::onAddTab()
{
    if (currentUuid.isEmpty())
        return;

    NoteTab nt;
    nt.name = QString(obs_module_text("NotesTabNew"))
                  .arg(int(tabs.size()) + 1);
    tabs.append(nt);

    const int idx = int(tabs.size()) - 1;
    bar->addTab(nt.name);
    bar->setCurrentIndex(idx);

    uiDirty = fileDirty = true;
    scheduleSave();
}

void NotesTab::clearBar()
{
    while (bar->count() > 0)
        bar->removeTab(bar->count() - 1);
}

void NotesTab::cancelRename()
{
    if (!renameEdit)
        return;
    QLineEdit *ed = renameEdit;
    renameEdit = nullptr;
    delete ed;
}

void NotesTab::startRename(int index)
{
    if (loading || currentUuid.isEmpty() || renameEdit)
        return;
    if (index < 0 || index >= bar->count())
        return;

    const QString original = bar->tabText(index);

    renameEdit = new QLineEdit(bar);
    renameEdit->setObjectName("notesRenameEdit");
    renameEdit->setText(original);
    renameEdit->selectAll();
    renameEdit->setFrame(false);
    renameEdit->setGeometry(bar->tabRect(index).adjusted(2, 2, -2, -2));

    connect(renameEdit, &QLineEdit::editingFinished, this,
            [this, index, original]() {
                commitRename(index, original);
            });
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), renameEdit);
    esc->setContext(Qt::WidgetShortcut);
    connect(esc, &QShortcut::activated, this, [this]() {
        cancelRename();
    });

    renameEdit->show();
    renameEdit->setFocus();
}

void NotesTab::commitRename(int index, const QString &original)
{
    if (!renameEdit)
        return;
    const QString text = renameEdit->text();
    cancelRename();

    if (loading || index < 0 || index >= int(tabs.size()))
        return;
    if (bar->tabText(index) != original)
        return;

    const QString name =
        text.trimmed().isEmpty() ? original : text.trimmed();
    if (name == tabs[index].name)
        return;

    tabs[index].name = name;
    bar->setTabText(index, name);
    uiDirty = fileDirty = true;
    scheduleSave();
}

void NotesTab::duplicateTab()
{
    if (currentUuid.isEmpty())
        return;
    const int i = bar->currentIndex();
    if (i < 0 || i >= int(tabs.size()))
        return;

    NoteTab nt = tabs[i];
    nt.name = QString(obs_module_text("NotesTabNew"))
                  .arg(int(tabs.size()) + 1);
    tabs.insert(i + 1, nt);

    bar->insertTab(i + 1, nt.name);
    bar->setCurrentIndex(i + 1);

    uiDirty = fileDirty = true;
    scheduleSave();
}

void NotesTab::applyNoteAppearance()
{
    const int i = bar->currentIndex();
    const bool hasNote =
        !currentUuid.isEmpty() && i >= 0 && i < int(tabs.size());
    const bool locked = hasNote && tabs[i].locked;
    const QColor noteColor =
        hasNote ? noteColorOf(tabs[i].color) : QColor();

    editor->setReadOnly(locked);
    if (locked) {
        if (lockBtn && QApplication::focusWidget() == editor)
            lockBtn->setFocus();
        editor->setFocusPolicy(Qt::NoFocus);
    } else {
        editor->setFocusPolicy(editorFocusPolicy);
    }

    if (noteColor.isValid()) {
        const int lum = int(0.299 * noteColor.red() +
                            0.587 * noteColor.green() +
                            0.114 * noteColor.blue());
        const QString fg =
            lum > 140 ? QStringLiteral("#000000")
                      : QStringLiteral("#ffffff");
        editor->setStyleSheet(QStringLiteral(
            "#notesEditor, #notesEditor:hover, #notesEditor:focus,"
            " #notesEditor:focus:hover { background-color: %1;"
            " color: %2; padding: 0px; }")
                                  .arg(noteColor.name(), fg));
    } else {
        editor->setStyleSheet(QString());
    }

    if (hasNote) {
        editBar->setEnabled(!locked);
        if (colorBtn)
            colorBtn->setEnabled(!locked);
    }

    if (lockBtn) {
        const QSignalBlocker blocker(lockBtn);
        lockBtn->setChecked(locked);
        lockBtn->setToolTip(
            QString::fromUtf8(obs_module_text(
                locked ? "NotesUnlock" : "NotesLock")) +
            QStringLiteral("\tAlt+L"));
    }
    const QColor tint = palette().color(QPalette::Text);
    if (colorBtn) {
        const QColor fill =
            noteColor.isValid()
                ? noteColor
                : QColor(QLatin1String(kNoteDefaultColor));
        colorBtn->setIcon(swatchIcon(fill, tint));
    }

    if (editActions) {
        editActions->refresh();
        editActions->updateColorIcons();
    }

    if (bar && bar->count() == int(tabs.size())) {
        for (int t = 0; t < int(tabs.size()); ++t)
            bar->setTabData(t,
                            QVariant::fromValue(noteColorOf(tabs[t].color)));
        bar->update();
    }

    if (editor)
        editor->viewport()->update();
}

bool NotesTab::eventFilter(QObject *watched, QEvent *ev)
{
    if (ev && ev->type() == QEvent::Paint && editor && bar &&
        watched == editor->viewport()) {
        const int i = bar->currentIndex();
        if (!currentUuid.isEmpty() && i >= 0 && i < int(tabs.size())) {
            QPainter p(editor->viewport());
            paintNoteBackground(p, editor->viewport()->rect(),
                                noteColorOf(tabs[i].color));
        }
    }
    return QObject::eventFilter(watched, ev);
}

void NotesTab::showNoteColorMenu()
{
    if (currentUuid.isEmpty())
        return;

    QMenu *m = new QMenu(this);
    const QColor border = palette().color(QPalette::Text);

    auto *gridW = new QWidget;
    auto *grid = new QGridLayout(gridW);
    grid->setContentsMargins(6, 6, 6, 6);
    grid->setSpacing(3);

    for (int i = 0; i < 14; ++i) {
        const QColor c = QColor(QLatin1String(kNoteColors[i]));
        auto *b = new QPushButton;
        b->setFixedSize(26, 26);
        b->setIconSize(QSize(18, 18));
        b->setIcon(swatchIcon(c, border));
        b->setCursor(Qt::PointingHandCursor);
        b->setFocusPolicy(Qt::NoFocus);
        grid->addWidget(b, i / 7, i % 7);
        connect(b, &QPushButton::clicked, m, [this, m, c]() {
            setNoteColor(c.name());
            m->hide();
        });
    }

    auto *wa = new QWidgetAction(m);
    wa->setDefaultWidget(gridW);
    m->addAction(wa);
    connect(m, &QMenu::aboutToHide, m, &QObject::deleteLater);
    m->popup(colorBtn->mapToGlobal(QPoint(0, colorBtn->height())));
}

void NotesTab::setNoteColor(const QString &hex)
{
    const int i = bar->currentIndex();
    if (currentUuid.isEmpty() || i < 0 || i >= int(tabs.size()))
        return;
    if (tabs[i].color == hex)
        return;
    tabs[i].color = hex;
    uiDirty = fileDirty = true;
    scheduleSave();
    applyNoteAppearance();
}

void NotesTab::setNoteLocked(bool locked)
{
    const int i = bar->currentIndex();
    if (currentUuid.isEmpty() || i < 0 || i >= int(tabs.size()))
        return;
    if (tabs[i].locked == locked)
        return;
    tabs[i].locked = locked;
    uiDirty = fileDirty = true;
    scheduleSave();
    applyNoteAppearance();
}