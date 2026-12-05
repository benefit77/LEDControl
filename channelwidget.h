#ifndef CHANNELWIDGET_H
#define CHANNELWIDGET_H

#include <QWidget>

class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class QTimer;

class ChannelWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ChannelWidget(int channel, QWidget *parent = nullptr);

    int channel() const;
    int luminance() const;
    int mode() const;
    int flashDuration() const;

    void setLuminance(int value);
    void setMode(int mode);
    void setFlashDuration(int milliseconds);
    void setPowerState(bool on);
    void setOperational(bool operational);
    void setMuted(bool muted);

signals:
    void luminanceChangeRequested(int channel, int value);
    void powerChangeRequested(int channel, bool on);
    void readRequested(int channel);
    void triggerRequested(int channel);
    void modeRequested(int channel);

private slots:
    void emitLuminanceChange();

private:
    void updateEnabledState();

    int m_channel;
    QLabel *m_caption;
    QSlider *m_slider;
    QSpinBox *m_levelSpin;
    QPushButton *m_onButton;
    QPushButton *m_offButton;
    QPushButton *m_readButton;
    QPushButton *m_triggerButton;
    QPushButton *m_modeButton;
    QTimer *m_levelDebounce;
    bool m_operational;
    bool m_muted;
    bool m_powerOn;
    int m_mode;
    int m_flashDuration;
};

#endif // CHANNELWIDGET_H
