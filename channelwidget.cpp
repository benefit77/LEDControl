#include "channelwidget.h"

#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

ChannelWidget::ChannelWidget(int channel, QWidget *parent)
    : QWidget(parent), m_channel(channel), m_operational(false), m_muted(false),
      m_powerOn(false), m_mode(0), m_flashDuration(10)
{
    setMinimumWidth(50);
    setMaximumWidth(64);

    m_caption = new QLabel(QStringLiteral("CH%1").arg(channel), this);
    m_caption->setAlignment(Qt::AlignCenter);
    m_caption->setObjectName(QStringLiteral("channelCaption"));

    m_slider = new QSlider(Qt::Vertical, this);
    m_slider->setRange(0, 255);
    m_slider->setValue(10);
    m_slider->setTickPosition(QSlider::NoTicks);
    m_slider->setMinimumHeight(150);

    m_levelSpin = new QSpinBox(this);
    m_levelSpin->setRange(0, 255);
    m_levelSpin->setValue(10);
    m_levelSpin->setAlignment(Qt::AlignCenter);
    m_levelSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_levelSpin->setFixedWidth(52);
    m_levelSpin->setFixedHeight(24);

    m_onButton = new QPushButton(QStringLiteral("开"), this);
    m_offButton = new QPushButton(QStringLiteral("关"), this);
    m_readButton = new QPushButton(QStringLiteral("Read"), this);
    m_triggerButton = new QPushButton(QStringLiteral("触发"), this);
    m_modeButton = new QPushButton(QStringLiteral("模式"), this);

    const QList<QPushButton *> buttons = {
        m_onButton, m_offButton, m_readButton, m_triggerButton, m_modeButton
    };
    for (QPushButton *button : buttons) {
        button->setFixedSize(52, 24);
        button->setFocusPolicy(Qt::StrongFocus);
    }

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(2, 5, 2, 5);
    layout->setSpacing(4);
    layout->addWidget(m_caption);
    layout->addWidget(m_slider, 1, Qt::AlignHCenter);
    layout->addWidget(m_levelSpin, 0, Qt::AlignHCenter);
    layout->addWidget(m_onButton, 0, Qt::AlignHCenter);
    layout->addWidget(m_offButton, 0, Qt::AlignHCenter);
    layout->addWidget(m_readButton, 0, Qt::AlignHCenter);
    layout->addWidget(m_triggerButton, 0, Qt::AlignHCenter);
    layout->addWidget(m_modeButton, 0, Qt::AlignHCenter);

    m_levelDebounce = new QTimer(this);
    m_levelDebounce->setSingleShot(true);
    m_levelDebounce->setInterval(40);

    connect(m_slider, &QSlider::valueChanged, this, [this](int value) {
        if (m_levelSpin->value() != value)
            m_levelSpin->blockSignals(true), m_levelSpin->setValue(value), m_levelSpin->blockSignals(false);
        m_levelDebounce->start();
    });
    connect(m_levelSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        if (m_slider->value() != value)
            m_slider->blockSignals(true), m_slider->setValue(value), m_slider->blockSignals(false);
        m_levelDebounce->start();
    });
    connect(m_levelDebounce, &QTimer::timeout, this, &ChannelWidget::emitLuminanceChange);
    connect(m_onButton, &QPushButton::clicked, this,
            [this]() { emit powerChangeRequested(m_channel, true); });
    connect(m_offButton, &QPushButton::clicked, this,
            [this]() { emit powerChangeRequested(m_channel, false); });
    connect(m_readButton, &QPushButton::clicked, this,
            [this]() { emit readRequested(m_channel); });
    connect(m_triggerButton, &QPushButton::clicked, this,
            [this]() { emit triggerRequested(m_channel); });
    connect(m_modeButton, &QPushButton::clicked, this,
            [this]() { emit modeRequested(m_channel); });

    updateEnabledState();
}

int ChannelWidget::channel() const
{
    return m_channel;
}

int ChannelWidget::luminance() const
{
    return m_levelSpin->value();
}

int ChannelWidget::mode() const
{
    return m_mode;
}

int ChannelWidget::flashDuration() const
{
    return m_flashDuration;
}

void ChannelWidget::setLuminance(int value)
{
    const int level = qBound(0, value, 255);
    m_slider->blockSignals(true);
    m_levelSpin->blockSignals(true);
    m_slider->setValue(level);
    m_levelSpin->setValue(level);
    m_slider->blockSignals(false);
    m_levelSpin->blockSignals(false);
}

void ChannelWidget::setMode(int mode)
{
    m_mode = qBound(0, mode, 2);
    m_modeButton->setToolTip(QStringLiteral("当前模式：%1")
                                 .arg(m_mode == 0 ? QStringLiteral("常亮")
                                                  : (m_mode == 1 ? QStringLiteral("外部触发")
                                                                 : QStringLiteral("频闪"))));
}

void ChannelWidget::setFlashDuration(int milliseconds)
{
    m_flashDuration = qBound(0, milliseconds, 255);
}

void ChannelWidget::setPowerState(bool on)
{
    m_powerOn = on;
    m_caption->setToolTip(on ? QStringLiteral("当前状态：已开启")
                             : QStringLiteral("当前状态：已关闭"));
}

void ChannelWidget::setOperational(bool operational)
{
    m_operational = operational;
    updateEnabledState();
}

void ChannelWidget::setMuted(bool muted)
{
    m_muted = muted;
    m_caption->setProperty("muted", muted);
    style()->unpolish(m_caption);
    style()->polish(m_caption);
    updateEnabledState();
}

void ChannelWidget::emitLuminanceChange()
{
    if (m_operational && !m_muted)
        emit luminanceChangeRequested(m_channel, luminance());
}

void ChannelWidget::updateEnabledState()
{
    const bool enabled = m_operational && !m_muted;
    m_slider->setEnabled(enabled);
    m_levelSpin->setEnabled(enabled);
    m_onButton->setEnabled(enabled);
    m_offButton->setEnabled(enabled);
    m_readButton->setEnabled(enabled);
    m_triggerButton->setEnabled(enabled);
    m_modeButton->setEnabled(enabled);
}
