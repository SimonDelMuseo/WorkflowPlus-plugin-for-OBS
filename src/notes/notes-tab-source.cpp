#include "notes-tab-source.hpp"
#include "workflow-model.hpp"

#include <obs-module.h>

#include <QDir>
#include <QPropertyAnimation>
#include <QTextEdit>
#include <QVBoxLayout>

SourceNotesTab::SourceNotesTab(WorkflowModel *model, QWidget *parent)
    : NotesTab(QStringLiteral("notes-sources.json"), model, parent)
{
    content->hide();
    contentShown = false;
    refresh();
}

QString SourceNotesTab::uuidForCurrent() const
{
    obs_source_t *src = model ? model->currentSourcePtr() : nullptr;
    if (!src)
        return QString();
    const char *uuid = obs_source_get_uuid(src);
    return uuid ? QString::fromUtf8(uuid) : QString();
}

QString SourceNotesTab::jsonFileForCurrent() const
{
    obs_source_t *src = model ? model->currentSourcePtr() : nullptr;
    if (src && obs_scene_from_source(src))
        return QStringLiteral("notes-scenes.json");
    return QStringLiteral("notes-sources.json");
}

void SourceNotesTab::onNoEntity()
{
    setContentVisible(false);
}

void SourceNotesTab::onEntityPresent()
{
    setContentVisible(true);
}

void SourceNotesTab::setContentVisible(bool wantVisible)
{
    if (!content || wantVisible == contentShown)
        return;
    contentShown = wantVisible;

    if (contentAnim) {
        contentAnim->disconnect(this);
        contentAnim->stop();
        contentAnim->deleteLater();
        contentAnim = nullptr;
    }

    auto *lay = layout();
    const QMargins m = lay ? lay->contentsMargins() : QMargins(6, 6, 6, 6);
    const QRect slot(QPoint(m.left(), m.top()),
                     QSize(width() - m.left() - m.right(),
                           height() - m.top() - m.bottom()));

    if (slot.width() <= 0 || slot.height() <= 0 || !isVisible()) {
        if (wantVisible) {
            if (lay && lay->indexOf(content) < 0) {
                lay->addWidget(content);
                lay->activate();
            }
            content->show();
        } else {
            content->hide();
            clearContent();
        }
        return;
    }
    const QRect g = content->geometry();
    if (lay && lay->indexOf(content) >= 0)
        lay->removeWidget(content);

    if (wantVisible) {
        QRect from = slot;
        from.setHeight(0);
        content->setGeometry(from);
        content->show();
        startContentAnim(from, slot, false);
    } else {
        startContentAnim(g, QRect(g.topLeft(), QSize(g.width(), 0)), true);
    }
}

void SourceNotesTab::startContentAnim(const QRect &from, const QRect &to,
                                      bool hideAtEnd)
{
    auto *anim = new QPropertyAnimation(content, "geometry", content);
    anim->setDuration(250);
    anim->setStartValue(from);
    anim->setEndValue(to);
    anim->setEasingCurve(QEasingCurve::OutSine);

    connect(anim, &QPropertyAnimation::finished, this,
            [this, anim, hideAtEnd]() {
                if (contentAnim == anim)
                    contentAnim = nullptr;
                if (hideAtEnd) {
                    content->hide();
                    clearContent();
                } else if (auto *lay = layout()) {
                    if (lay->indexOf(content) < 0) {
                        lay->addWidget(content);
                        lay->activate();
                    }
                }
                anim->deleteLater();
            });
    contentAnim = anim;
    anim->start();
}

void SourceNotesTab::clearContent()
{
    if (!currentUuid.isEmpty())
        return;
    tabs.clear();
    clearBar();
    editor->clear();
}
