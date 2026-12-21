#pragma once

#include <QWidget>
#include <QTimer>

#include <obs.h>

class QLabel;
class QPushButton;
class QSlider;

class ControlMedia : public QWidget
{
    Q_OBJECT

public:
    explicit ControlMedia(QWidget *parent = nullptr);
    ~ControlMedia() override;

    static bool IsControllableMedia(obs_source_t *source);

    void SetSource(obs_source_t *source);

private slots:
    void SetPlayingState();
    void SetPausedState();
    void SetRestartState();
    void UpdateSlideCounter();

private:
    bool eventFilter(QObject *obj, QEvent *event) override;

    static void MediaPlayCb(void *data, calldata_t *cd);
    static void MediaPauseCb(void *data, calldata_t *cd);
    static void MediaRestartCb(void *data, calldata_t *cd);
    static void MediaStoppedCb(void *data, calldata_t *cd);
    static void MediaStartedCb(void *data, calldata_t *cd);
    static void MediaNextCb(void *data, calldata_t *cd);
    static void MediaPreviousCb(void *data, calldata_t *cd);
    void ConnectSignals();
    void DisconnectSignals();

    void RefreshControls();
    void StartMediaTimer();
    void StopMediaTimer();
    void SetSliderPosition();
    void UpdateLabels(int val);
    int64_t GetSliderTime(int val) const;
    static QString FormatSeconds(int totalSeconds);

    void OnPlayPause();
    void OnStop();
    void OnNext();
    void OnPrevious();

    QPushButton *playPauseButton = nullptr;
    QPushButton *previousButton = nullptr;
    QPushButton *stopButton     = nullptr;
    QPushButton *nextButton     = nullptr;
    QSlider     *slider         = nullptr;
    QWidget     *slackSpace     = nullptr;
    QLabel      *counterLabel   = nullptr;

    QTimer mediaTimer;
    QTimer seekTimer;

    obs_source_t     *source        = nullptr;
    signal_handler_t *signalHandler = nullptr;

    bool prevPaused  = false;
    bool countDown   = false;
    bool isSlideshow = false;
    int  seek        = -1;
    int  lastSeek    = -1;
};
