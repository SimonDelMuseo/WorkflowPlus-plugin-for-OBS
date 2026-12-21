#include "control-media.hpp"

#include <obs-module.h>

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QSizePolicy>
#include <QSlider>
#include <QStyle>

#include <cstring>

namespace {
void SetButtonClass(QPushButton *btn, const char *cls)
{
    btn->setProperty("class", cls);
    btn->style()->unpolish(btn);
    btn->style()->polish(btn);
}
}

void ControlMedia::MediaPlayCb(void *data, calldata_t *)
{
    auto *self = static_cast<ControlMedia *>(data);
    QMetaObject::invokeMethod(self, &ControlMedia::SetPlayingState);
}

void ControlMedia::MediaPauseCb(void *data, calldata_t *)
{
    auto *self = static_cast<ControlMedia *>(data);
    QMetaObject::invokeMethod(self, &ControlMedia::SetPausedState);
}

void ControlMedia::MediaRestartCb(void *data, calldata_t *)
{
    auto *self = static_cast<ControlMedia *>(data);
    QMetaObject::invokeMethod(self, &ControlMedia::SetPlayingState);
}

void ControlMedia::MediaStoppedCb(void *data, calldata_t *)
{
    auto *self = static_cast<ControlMedia *>(data);
    QMetaObject::invokeMethod(self, &ControlMedia::SetRestartState);
}

void ControlMedia::MediaStartedCb(void *data, calldata_t *)
{
    auto *self = static_cast<ControlMedia *>(data);
    QMetaObject::invokeMethod(self, &ControlMedia::SetPlayingState);
}

void ControlMedia::MediaNextCb(void *data, calldata_t *)
{
    auto *self = static_cast<ControlMedia *>(data);
    QMetaObject::invokeMethod(self, &ControlMedia::UpdateSlideCounter);
}

void ControlMedia::MediaPreviousCb(void *data, calldata_t *)
{
    auto *self = static_cast<ControlMedia *>(data);
    QMetaObject::invokeMethod(self, &ControlMedia::UpdateSlideCounter);
}

ControlMedia::ControlMedia(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 2, 6, 2);
    layout->setSpacing(6);

    auto makeBtn = [this](const char *name, const char *cls,
                          const char *tipKey) {
        auto *b = new QPushButton(this);
        b->setObjectName(QString::fromUtf8(name));
        b->setFlat(true);
        b->setFixedSize(26, 26);
        b->setIconSize(QSize(18, 18));
        b->setFocusPolicy(Qt::NoFocus);
        b->setProperty("class", cls);
        b->setToolTip(obs_module_text(tipKey));
        b->setStyleSheet(QStringLiteral(
            "#%1 { height: 26px; min-height: 26px; max-height: 26px;"
            " margin: 0px; padding: 0px; }").arg(QString::fromUtf8(name)));
        return b;
    };

    playPauseButton = makeBtn("mediaPlayButton", "icon-media-restart",
                              "MediaRestart");
    previousButton  = makeBtn("mediaPrevButton", "icon-media-prev",
                              "MediaPrevious");
    stopButton      = makeBtn("mediaStopButton", "icon-media-stop",
                              "MediaStop");
    nextButton      = makeBtn("mediaNextButton", "icon-media-next",
                              "MediaNext");

    layout->addWidget(playPauseButton);
    layout->addWidget(previousButton);
    layout->addWidget(stopButton);
    layout->addWidget(nextButton);

    slider = new QSlider(this);
    slider->setObjectName("mediaSlider");
    slider->setOrientation(Qt::Horizontal);
    slider->setRange(0, 1024);
    slider->setTracking(false);
    slider->setFocusPolicy(Qt::NoFocus);
    slider->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    slider->setFixedHeight(22);
    layout->addWidget(slider);

    slackSpace = new QWidget(this);
    slackSpace->setSizePolicy(QSizePolicy::Expanding,
                              QSizePolicy::Preferred);
    slackSpace->hide();
    layout->addWidget(slackSpace);

    counterLabel = new QLabel(QStringLiteral("--:--:--"), this);
    counterLabel->setObjectName("mediaTimeLabel");
    counterLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    counterLabel->setFixedWidth(
        counterLabel->fontMetrics().horizontalAdvance(
            QStringLiteral("-00:00:00")) + 8);
    counterLabel->setCursor(Qt::PointingHandCursor);
    counterLabel->setToolTip(obs_module_text("MediaElapsed"));
    counterLabel->installEventFilter(this);
    layout->addWidget(counterLabel);

    connect(playPauseButton, &QPushButton::clicked,
            this, &ControlMedia::OnPlayPause);
    connect(previousButton, &QPushButton::clicked,
            this, &ControlMedia::OnPrevious);
    connect(stopButton, &QPushButton::clicked,
            this, &ControlMedia::OnStop);
    connect(nextButton, &QPushButton::clicked,
            this, &ControlMedia::OnNext);

    connect(slider, &QSlider::sliderPressed, this, [this]() {
        if (!source)
            return;
        const obs_media_state state = obs_source_media_get_state(source);
        if (state == OBS_MEDIA_STATE_PAUSED) {
            prevPaused = true;
        } else if (state == OBS_MEDIA_STATE_PLAYING) {
            prevPaused = false;
            obs_source_media_play_pause(source, true);
            StopMediaTimer();
        }
        seek = slider->value();
        lastSeek = -1;
        seekTimer.start(100);
    });

    connect(slider, &QSlider::sliderMoved, this, [this](int val) {
        if (seekTimer.isActive()) {
            seek = val;
            UpdateLabels(val);
        }
    });

    connect(&seekTimer, &QTimer::timeout, this, [this]() {
        if (!source || seek < 0 || seek == lastSeek)
            return;
        obs_source_media_set_time(source, GetSliderTime(seek));
        lastSeek = seek;
    });

    connect(slider, &QSlider::sliderReleased, this, [this]() {
        if (!source)
            return;
        if (seekTimer.isActive()) {
            seekTimer.stop();
            if (lastSeek != seek)
                obs_source_media_set_time(source, GetSliderTime(seek));
            if (seek >= 0)
                UpdateLabels(seek);
            seek = lastSeek = -1;
        }
        if (!prevPaused) {
            obs_source_media_play_pause(source, false);
            StartMediaTimer();
        }
    });

    mediaTimer.setInterval(16);
    connect(&mediaTimer, &QTimer::timeout,
            this, &ControlMedia::SetSliderPosition);
}

ControlMedia::~ControlMedia()
{
    mediaTimer.stop();
    seekTimer.stop();
    DisconnectSignals();
    if (source) {
        obs_source_release(source);
        source = nullptr;
    }
}

bool ControlMedia::IsControllableMedia(obs_source_t *source)
{
    if (!source)
        return false;

    const uint32_t flags = obs_source_get_output_flags(source);
    if (!(flags & OBS_SOURCE_CONTROLLABLE_MEDIA))
        return false;

    const char *id = obs_source_get_unversioned_id(source);
    if (id && strcmp(id, "ffmpeg_source") == 0) {
        obs_data_t *settings = obs_source_get_settings(source);
        const bool isLocal = obs_data_get_bool(settings, "is_local_file");
        obs_data_release(settings);
        if (!isLocal)
            return false;
    }
    return true;
}

void ControlMedia::SetSource(obs_source_t *newSource)
{
    if (newSource == source)
        return;

    DisconnectSignals();
    if (source) {
        obs_source_release(source);
        source = nullptr;
    }

    seek = lastSeek = -1;
    prevPaused = false;

    if (newSource) {
        source = obs_source_get_ref(newSource);
        ConnectSignals();
    }

    RefreshControls();
}

void ControlMedia::ConnectSignals()
{
    if (!source)
        return;

    signalHandler = obs_source_get_signal_handler(source);
    if (!signalHandler)
        return;

    signal_handler_connect(signalHandler, "media_play",
                           MediaPlayCb, this);
    signal_handler_connect(signalHandler, "media_pause",
                           MediaPauseCb, this);
    signal_handler_connect(signalHandler, "media_restart",
                           MediaRestartCb, this);
    signal_handler_connect(signalHandler, "media_stopped",
                           MediaStoppedCb, this);
    signal_handler_connect(signalHandler, "media_started",
                           MediaStartedCb, this);
    signal_handler_connect(signalHandler, "media_ended",
                           MediaStoppedCb, this);
    signal_handler_connect(signalHandler, "media_next",
                           MediaNextCb, this);
    signal_handler_connect(signalHandler, "media_previous",
                           MediaPreviousCb, this);
}

void ControlMedia::DisconnectSignals()
{
    if (!signalHandler)
        return;

    signal_handler_disconnect(signalHandler, "media_play",
                              MediaPlayCb, this);
    signal_handler_disconnect(signalHandler, "media_pause",
                              MediaPauseCb, this);
    signal_handler_disconnect(signalHandler, "media_restart",
                              MediaRestartCb, this);
    signal_handler_disconnect(signalHandler, "media_stopped",
                              MediaStoppedCb, this);
    signal_handler_disconnect(signalHandler, "media_started",
                              MediaStartedCb, this);
    signal_handler_disconnect(signalHandler, "media_ended",
                              MediaStoppedCb, this);
    signal_handler_disconnect(signalHandler, "media_next",
                              MediaNextCb, this);
    signal_handler_disconnect(signalHandler, "media_previous",
                              MediaPreviousCb, this);
    signalHandler = nullptr;
}

void ControlMedia::SetPlayingState()
{
    slider->setEnabled(true);
    SetButtonClass(playPauseButton, "icon-media-pause");
    playPauseButton->setToolTip(obs_module_text("MediaPause"));

    prevPaused = false;

    UpdateSlideCounter();
    StartMediaTimer();
}

void ControlMedia::SetPausedState()
{
    SetButtonClass(playPauseButton, "icon-media-play");
    playPauseButton->setToolTip(obs_module_text("MediaPlay"));

    StopMediaTimer();
}

void ControlMedia::SetRestartState()
{
    SetButtonClass(playPauseButton, "icon-media-restart");
    playPauseButton->setToolTip(obs_module_text("MediaRestart"));

    slider->setValue(0);

    if (!isSlideshow)
        counterLabel->setText(QStringLiteral("--:--:--"));
    else
        counterLabel->setText(QStringLiteral("-"));

    slider->setEnabled(false);

    StopMediaTimer();
}

void ControlMedia::UpdateSlideCounter()
{
    if (!isSlideshow || !source)
        return;

    proc_handler_t *ph = obs_source_get_proc_handler(source);
    calldata_t cd = {};

    proc_handler_call(ph, "current_index", &cd);
    const int slide = (int)calldata_int(&cd, "current_index");

    proc_handler_call(ph, "total_files", &cd);
    const int total = (int)calldata_int(&cd, "total_files");
    calldata_free(&cd);

    if (total > 0)
        counterLabel->setText(
            QStringLiteral("%1/%2").arg(slide + 1).arg(total));
    else
        counterLabel->setText(QStringLiteral("-"));
}

void ControlMedia::RefreshControls()
{
    uint32_t flags = 0;
    const char *id = nullptr;

    if (source) {
        flags = obs_source_get_output_flags(source);
        id = obs_source_get_unversioned_id(source);
    }

    if (!source || !(flags & OBS_SOURCE_CONTROLLABLE_MEDIA)) {
        SetRestartState();
        setEnabled(false);
        return;
    }
    setEnabled(true);

    isSlideshow = id && strcmp(id, "slideshow") == 0;
    slider->setVisible(!isSlideshow);
    slackSpace->setVisible(isSlideshow);

    counterLabel->setToolTip(isSlideshow
        ? QString()
        : obs_module_text(countDown ? "MediaRemaining" : "MediaElapsed"));

    const obs_media_state state = obs_source_media_get_state(source);
    switch (state) {
    case OBS_MEDIA_STATE_STOPPED:
    case OBS_MEDIA_STATE_ENDED:
    case OBS_MEDIA_STATE_NONE:
        SetRestartState();
        break;
    case OBS_MEDIA_STATE_PLAYING:
        SetPlayingState();
        break;
    case OBS_MEDIA_STATE_PAUSED:
        SetPausedState();
        break;
    default:
        break;
    }

    if (isSlideshow)
        UpdateSlideCounter();
    else
        SetSliderPosition();
}

void ControlMedia::StartMediaTimer()
{
    if (isSlideshow)
        return;
    if (!mediaTimer.isActive())
        mediaTimer.start();
}

void ControlMedia::StopMediaTimer()
{
    if (mediaTimer.isActive())
        mediaTimer.stop();
}

void ControlMedia::SetSliderPosition()
{
    if (!source)
        return;

    const float time = (float)obs_source_media_get_time(source);
    const float duration = (float)obs_source_media_get_duration(source);

    const float pos = duration
        ? (time / duration) * (float)slider->maximum()
        : 0.0f;

    slider->setValue((int)pos);
    UpdateLabels((int)pos);
}

void ControlMedia::UpdateLabels(int val)
{
    if (!source)
        return;

    const float percent = (float)val / (float)slider->maximum();
    const float duration = (float)obs_source_media_get_duration(source);
    const float time = percent * duration;

    if (countDown) {
        const int remaining = (int)((duration - time) / 1000.0f);
        counterLabel->setText(QStringLiteral("-") +
                              FormatSeconds(remaining));
    } else {
        counterLabel->setText(FormatSeconds((int)(time / 1000.0f)));
    }
}

int64_t ControlMedia::GetSliderTime(int val) const
{
    if (!source)
        return 0;

    const float percent = (float)val / (float)slider->maximum();
    const float duration = (float)obs_source_media_get_duration(source);
    return (int64_t)(percent * duration);
}

QString ControlMedia::FormatSeconds(int totalSeconds)
{
    const int seconds = totalSeconds % 60;
    const int totalMinutes = totalSeconds / 60;
    const int minutes = totalMinutes % 60;
    const int hours = totalMinutes / 60;

    return QString::asprintf("%02d:%02d:%02d", hours, minutes, seconds);
}

void ControlMedia::OnPlayPause()
{
    if (!source)
        return;

    switch (obs_source_media_get_state(source)) {
    case OBS_MEDIA_STATE_STOPPED:
    case OBS_MEDIA_STATE_ENDED:
        obs_source_media_restart(source);
        break;
    case OBS_MEDIA_STATE_PLAYING:
        obs_source_media_play_pause(source, true);
        break;
    case OBS_MEDIA_STATE_PAUSED:
        obs_source_media_play_pause(source, false);
        break;
    default:
        break;
    }
}

void ControlMedia::OnStop()
{
    if (source)
        obs_source_media_stop(source);
}

void ControlMedia::OnNext()
{
    if (source)
        obs_source_media_next(source);
}

void ControlMedia::OnPrevious()
{
    if (source)
        obs_source_media_previous(source);
}

bool ControlMedia::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == counterLabel &&
        event->type() == QEvent::MouseButtonRelease) {
        if (isSlideshow)
            return true;

        countDown = !countDown;
        counterLabel->setToolTip(
            obs_module_text(countDown ? "MediaRemaining"
                                      : "MediaElapsed"));

        if (source) {
            const obs_media_state state =
                obs_source_media_get_state(source);
            if (state == OBS_MEDIA_STATE_PLAYING ||
                state == OBS_MEDIA_STATE_PAUSED)
                SetSliderPosition();
        }
        return true;
    }
    return QWidget::eventFilter(obj, event);
}