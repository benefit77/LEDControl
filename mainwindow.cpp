#include "mainwindow.h"

#include "channelwidget.h"
#include "modedialog.h"
#include "serialcontroller.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSerialPortInfo>
#include <QSettings>
#include <QSpinBox>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_connectionBusy(false), m_connected(false)
{
    setWindowTitle(QStringLiteral("LED 光源控制器"));
    setMinimumSize(900, 540);
    resize(1000, 580);

    m_controller = new SerialController(this);
    buildUi();
    applyStyle();
    restoreSettings();

    connect(m_controller, &SerialController::opening, this, &MainWindow::onOpening);
    connect(m_controller, &SerialController::connected, this, &MainWindow::onConnected);
    connect(m_controller, &SerialController::connectionFailed, this, &MainWindow::onConnectionFailed);
    connect(m_controller, &SerialController::disconnected, this, &MainWindow::onDisconnected);
    connect(m_controller, &SerialController::requestSent, this, &MainWindow::onRequestSent);
    connect(m_controller, &SerialController::responseReceived, this, &MainWindow::onResponseReceived);
    connect(m_controller, &SerialController::luminanceRead, this, &MainWindow::onLuminanceRead);
    connect(m_controller, &SerialController::commandFinished, this, &MainWindow::onCommandFinished);

    appendLog(QStringLiteral("I"), QStringLiteral("LED 光源控制台就绪，协议 9600-8-N-1"),
              QStringLiteral("#000000"));
    appendLog(QStringLiteral("I"), QStringLiteral("请先搜索串口并连接控制器"), QStringLiteral("#000000"));
    QTimer::singleShot(0, this, &MainWindow::refreshPorts);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QHBoxLayout *root = new QHBoxLayout(central);
    root->setContentsMargins(6, 5, 6, 6);
    root->setSpacing(8);

    QWidget *leftPanel = new QWidget(central);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(5);

    QHBoxLayout *serialRow = new QHBoxLayout();
    serialRow->setSpacing(3);
    QLabel *serialCaption = new QLabel(QStringLiteral("串口号:"), leftPanel);
    serialCaption->setObjectName(QStringLiteral("plainLabel"));
    m_portCombo = new QComboBox(leftPanel);
    m_portCombo->setEditable(true);
    m_portCombo->setMinimumWidth(250);
    m_portCombo->lineEdit()->setPlaceholderText(QStringLiteral("/dev/ttyUSB0 或 COM3"));
    m_searchButton = new QPushButton(QStringLiteral("搜索控制器"), leftPanel);
    m_searchButton->setMinimumWidth(100);
    serialRow->addWidget(serialCaption);
    serialRow->addWidget(m_portCombo, 1);
    serialRow->addWidget(m_searchButton);
    leftLayout->addLayout(serialRow);

    QHBoxLayout *connectRow = new QHBoxLayout();
    connectRow->setSpacing(3);
    m_connectButton = new QPushButton(QStringLiteral("连接控制器"), leftPanel);
    m_disconnectButton = new QPushButton(QStringLiteral("关闭控制器"), leftPanel);
    m_connectButton->setMinimumWidth(100);
    m_disconnectButton->setMinimumWidth(100);
    m_statusLabel = new QLabel(QStringLiteral("未连接"), leftPanel);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    connectRow->addWidget(m_connectButton);
    connectRow->addWidget(m_disconnectButton);
    connectRow->addSpacing(10);
    connectRow->addWidget(m_statusLabel);
    connectRow->addStretch(1);
    connectRow->addWidget(new QLabel(QStringLiteral("超时:"), leftPanel));
    m_timeoutSpin = new QSpinBox(leftPanel);
    m_timeoutSpin->setRange(100, 5000);
    m_timeoutSpin->setSingleStep(100);
    m_timeoutSpin->setValue(500);
    m_timeoutSpin->setSuffix(QStringLiteral(" ms"));
    m_timeoutSpin->setFixedWidth(90);
    connectRow->addWidget(m_timeoutSpin);
    leftLayout->addLayout(connectRow);

    QFrame *channelStrip = new QFrame(leftPanel);
    channelStrip->setObjectName(QStringLiteral("channelStrip"));
    QHBoxLayout *channelLayout = new QHBoxLayout(channelStrip);
    channelLayout->setContentsMargins(4, 4, 4, 4);
    channelLayout->setSpacing(2);

    for (int channel = 1; channel <= UiChannelCount; ++channel) {
        ChannelWidget *widget = new ChannelWidget(channel, channelStrip);
        m_channels[channel - 1] = widget;
        widget->setMuted(channel > LedProtocol::MaxChannel);
        channelLayout->addWidget(widget, 1);

        if (channel <= LedProtocol::MaxChannel) {
            connect(widget, &ChannelWidget::luminanceChangeRequested,
                    this, [this](int ch, int value) {
                send(LedProtocol::SetLuminance, ch, value,
                     QStringLiteral("CH%1 设置亮度 %2").arg(ch).arg(value),
                     QStringLiteral("luminance:%1").arg(ch));
            });
            connect(widget, &ChannelWidget::powerChangeRequested, this, &MainWindow::requestPower);
            connect(widget, &ChannelWidget::readRequested, this, &MainWindow::requestRead);
            connect(widget, &ChannelWidget::triggerRequested, this, &MainWindow::requestTrigger);
            connect(widget, &ChannelWidget::modeRequested, this, &MainWindow::openModeDialog);
        }
    }

    leftLayout->addWidget(channelStrip, 1);
    root->addWidget(leftPanel, 1);

    QWidget *rightPanel = new QWidget(central);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(4);

    m_lastFrameLabel = new QLabel(QStringLiteral("—"), rightPanel);
    m_lastFrameLabel->setObjectName(QStringLiteral("lastFrame"));
    m_lastFrameLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    rightLayout->addWidget(m_lastFrameLabel);

    m_logView = new QTextEdit(rightPanel);
    m_logView->setObjectName(QStringLiteral("logView"));
    m_logView->setReadOnly(true);
    m_logView->setAcceptRichText(true);
    m_logView->setLineWrapMode(QTextEdit::WidgetWidth);
    rightLayout->addWidget(m_logView, 1);

    QPushButton *clearButton = new QPushButton(QStringLiteral("清空日志"), rightPanel);
    clearButton->setMaximumWidth(90);
    rightLayout->addWidget(clearButton, 0, Qt::AlignRight);

    root->addWidget(rightPanel, 1);

    connect(m_searchButton, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::connectController);
    connect(m_disconnectButton, &QPushButton::clicked, this, &MainWindow::disconnectController);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearLog);

    connect(m_timeoutSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value) {
        m_controller->setTransactionTimeout(value);
    });

    setConnectedState(false);
}

void MainWindow::applyStyle()
{
    setStyleSheet(QString::fromUtf8(R"(
        QWidget {
            background: #f0f0f0;
            color: #111111;
            font-family: "WenQuanYi Micro Hei", "Microsoft YaHei", "Noto Sans CJK SC", sans-serif;
            font-size: 12px;
        }
        QLabel#plainLabel, QLabel#statusLabel {
            background: transparent;
            color: #111111;
        }
        QLabel#statusLabel { color: #666666; }
        QLabel#channelCaption {
            color: #111111;
            font-size: 13px;
            background: transparent;
        }
        QLabel#channelCaption[muted="true"] { color: #b6b6b6; }
        QLabel#lastFrame {
            color: #111111;
            background: transparent;
            padding: 2px 3px;
            font-family: "WenQuanYi Micro Hei Mono", "WenQuanYi Micro Hei", monospace;
            font-size: 13px;
        }
        QFrame#channelStrip {
            background: #f6f6f6;
            border: 1px solid #c7c7c7;
        }
        QComboBox, QSpinBox {
            color: #111111;
            background: #ffffff;
            border: 1px solid #a6a6a6;
            border-radius: 0;
            padding: 2px 5px;
            min-height: 22px;
            selection-background-color: #0078d7;
        }
        QComboBox:hover, QComboBox:focus, QSpinBox:focus {
            border-color: #0078d7;
        }
        QComboBox:disabled, QSpinBox:disabled {
            color: #a6a6a6;
            background: #f0f0f0;
            border-color: #d4d4d4;
        }
        QComboBox::drop-down { border: 0; width: 20px; }
        QComboBox QAbstractItemView {
            color: #111111;
            background: #ffffff;
            border: 1px solid #a6a6a6;
            selection-background-color: #cce8ff;
            selection-color: #111111;
            outline: 0;
        }
        QPushButton {
            color: #111111;
            background: #f0f0f0;
            border: 1px solid #a6a6a6;
            border-radius: 0;
            padding: 3px 8px;
            min-height: 18px;
        }
        QPushButton:hover {
            background: #e5f1fb;
            border-color: #0078d7;
        }
        QPushButton:pressed {
            background: #cce8ff;
            border-color: #005499;
        }
        QPushButton:disabled {
            color: #aaaaaa;
            background: #f0f0f0;
            border-color: #d0d0d0;
        }
        QSlider::groove:vertical {
            width: 4px;
            background: #d8d8d8;
            border: 0;
        }
        QSlider::sub-page:vertical {
            background: #2b8fd8;
        }
        QSlider::add-page:vertical {
            background: #d8d8d8;
        }
        QSlider::handle:vertical {
            width: 16px;
            height: 10px;
            margin: 0 -7px;
            background: #ffffff;
            border: 1px solid #707070;
        }
        QSlider::groove:vertical:disabled { background: #e5e5e5; }
        QSlider::sub-page:vertical:disabled { background: #e5e5e5; }
        QSlider::add-page:vertical:disabled { background: #e5e5e5; }
        QSlider::handle:vertical:disabled { background: #f5f5f5; border-color: #c8c8c8; }
        QTextEdit#logView {
            color: #111111;
            background: #f0f0f0;
            border: 0;
            padding: 2px;
            font-family: "WenQuanYi Micro Hei Mono", "WenQuanYi Micro Hei", monospace;
            font-size: 12px;
            selection-background-color: #cce8ff;
        }
        QScrollBar:vertical {
            background: #f0f0f0;
            width: 15px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #c9c9c9;
            min-height: 24px;
            border: 1px solid #f0f0f0;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )"));
}

void MainWindow::restoreSettings()
{
    QSettings settings;
    const QString port = settings.value(QStringLiteral("serial/port")).toString();
    if (!port.isEmpty()) {
        m_portCombo->addItem(port);
        m_portCombo->setCurrentText(port);
    }
    const int timeout = settings.value(QStringLiteral("serial/timeout"), 500).toInt();
    m_timeoutSpin->setValue(timeout);
    m_controller->setTransactionTimeout(timeout);

    for (int channel = LedProtocol::MinChannel; channel <= LedProtocol::MaxChannel; ++channel) {
        ChannelWidget *widget = channelWidget(channel);
        const QString prefix = QStringLiteral("channel%1/").arg(channel);
        widget->setLuminance(settings.value(prefix + QStringLiteral("luminance"),
                                            channel == 1 ? 120 : 10).toInt());
        widget->setFlashDuration(settings.value(prefix + QStringLiteral("flashMs"), 10).toInt());
        widget->setMode(settings.value(prefix + QStringLiteral("mode"), 0).toInt());
    }
    for (int channel = 5; channel <= UiChannelCount; ++channel)
        channelWidget(channel)->setLuminance(10);

    const QByteArray geometry = settings.value(QStringLiteral("window/geometry")).toByteArray();
    if (!geometry.isEmpty())
        restoreGeometry(geometry);
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue(QStringLiteral("serial/port"), m_portCombo->currentText().trimmed());
    settings.setValue(QStringLiteral("serial/timeout"), m_timeoutSpin->value());
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    for (int channel = LedProtocol::MinChannel; channel <= LedProtocol::MaxChannel; ++channel) {
        ChannelWidget *widget = channelWidget(channel);
        const QString prefix = QStringLiteral("channel%1/").arg(channel);
        settings.setValue(prefix + QStringLiteral("luminance"), widget->luminance());
        settings.setValue(prefix + QStringLiteral("flashMs"), widget->flashDuration());
        settings.setValue(prefix + QStringLiteral("mode"), widget->mode());
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    if (m_controller->isOpen())
        m_controller->closePort();
    QMainWindow::closeEvent(event);
}

void MainWindow::refreshPorts()
{
    const QString previous = m_portCombo->currentText().trimmed();
    m_portCombo->clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports) {
        m_portCombo->addItem(port.portName());
        const QString detail = port.description().isEmpty() ? port.systemLocation()
                                                            : port.description();
        m_portCombo->setItemData(m_portCombo->count() - 1, detail, Qt::ToolTipRole);
    }
    if (!previous.isEmpty() && m_portCombo->findText(previous) < 0)
        m_portCombo->addItem(previous);
    if (!previous.isEmpty())
        m_portCombo->setCurrentText(previous);
    else if (!ports.isEmpty())
        m_portCombo->setCurrentIndex(0);

    appendLog(QStringLiteral("I"), QStringLiteral("搜索控制器: 找到 %1 个串口").arg(ports.size()),
              QStringLiteral("#111111"));
}

void MainWindow::connectController()
{
    if (m_connectionBusy || m_controller->isOpen())
        return;
    const QString port = m_portCombo->currentText().trimmed();
    if (port.isEmpty()) {
        appendLog(QStringLiteral("E"), QStringLiteral("请选择或输入串口名称"),
                  QStringLiteral("#b00020"));
        return;
    }
    m_controller->setTransactionTimeout(m_timeoutSpin->value());
    m_controller->openPort(port);
}

void MainWindow::disconnectController()
{
    if (m_controller->isOpen())
        m_controller->closePort();
}

bool MainWindow::connectToPort(const QString &portName)
{
    if (portName.trimmed().isEmpty())
        return false;
    if (m_portCombo->findText(portName) < 0)
        m_portCombo->addItem(portName);
    m_portCombo->setCurrentText(portName);
    if (!m_controller->isOpen() && !m_connectionBusy)
        m_controller->openPort(portName);
    return true;
}

void MainWindow::onOpening(const QString &portName)
{
    setConnectionBusy(true);
    setStatus(QStringLiteral("正在连接"), QStringLiteral("#b36b00"));
    appendLog(QStringLiteral("I"), QStringLiteral("opening %1").arg(portName),
              QStringLiteral("#111111"));
    appendLog(QStringLiteral("I"), QStringLiteral("checking for the controller firmware"),
              QStringLiteral("#111111"));
}

void MainWindow::onConnected(const QString &portName, int luminance)
{
    m_connected = true;
    setConnectionBusy(false);
    setConnectedState(true);
    setStatus(QStringLiteral("已连接"), QStringLiteral("#187a3c"));
    channelWidget(1)->setLuminance(luminance);
    appendLog(QStringLiteral("I"), QStringLiteral("连接控制器: %1").arg(portName),
              QStringLiteral("#111111"));

    for (int channel = 2; channel <= LedProtocol::MaxChannel; ++channel)
        requestRead(channel);
}

void MainWindow::onConnectionFailed(const QString &reason)
{
    m_connected = false;
    setConnectionBusy(false);
    setConnectedState(false);
    setStatus(QStringLiteral("连接失败"), QStringLiteral("#b00020"));
    appendLog(QStringLiteral("E"), reason, QStringLiteral("#b00020"));
}

void MainWindow::onDisconnected(const QString &reason)
{
    m_connected = false;
    setConnectionBusy(false);
    setConnectedState(false);
    setStatus(QStringLiteral("未连接"), QStringLiteral("#666666"));
    appendLog(QStringLiteral("I"), reason, QStringLiteral("#111111"));
}

void MainWindow::onRequestSent(const QString &context, const QByteArray &frame)
{
    Q_UNUSED(context)
    m_lastFrameLabel->setText(LedProtocol::frameText(frame));
    appendLog(QStringLiteral("D"), QStringLiteral("request: %1  [%2]")
                                      .arg(LedProtocol::frameText(frame),
                                           LedProtocol::hexDump(frame)),
              QStringLiteral("#555555"));
}

void MainWindow::onResponseReceived(const QString &context, const QByteArray &reply)
{
    Q_UNUSED(context)
    appendLog(QStringLiteral("R"), QStringLiteral("reply: %1  [%2]")
                                      .arg(LedProtocol::frameText(reply),
                                           LedProtocol::hexDump(reply)),
              QStringLiteral("#2d6d9e"));
}

void MainWindow::onLuminanceRead(int channel, int value)
{
    ChannelWidget *widget = channelWidget(channel);
    if (!widget)
        return;
    widget->setLuminance(value);
    appendLog(QStringLiteral("I"), QStringLiteral("CH%1 亮度 = %2").arg(channel).arg(value),
              QStringLiteral("#111111"));
}

void MainWindow::onCommandFinished(const QString &context, bool success, int opcode, int channel,
                                   int argument, const QString &error)
{
    Q_UNUSED(context)
    if (!success) {
        appendLog(QStringLiteral("E"), QStringLiteral("CH%1: %2").arg(channel).arg(error),
                  QStringLiteral("#b00020"));
        return;
    }

    if (opcode == LedProtocol::TurnOn || opcode == LedProtocol::TurnOff)
        channelWidget(channel)->setPowerState(opcode == LedProtocol::TurnOn);
    if (opcode == LedProtocol::SetMode)
        channelWidget(channel)->setMode(argument);

    if (opcode == LedProtocol::GetLuminance)
        return;
    appendLog(QStringLiteral("I"), QStringLiteral("CH%1 %2完成")
                                      .arg(channel)
                                      .arg(LedProtocol::opcodeName(
                                          static_cast<LedProtocol::Opcode>(opcode))),
              QStringLiteral("#187a3c"));
}

void MainWindow::requestPower(int channel, bool on)
{
    send(on ? LedProtocol::TurnOn : LedProtocol::TurnOff, channel, 0,
         QStringLiteral("CH%1 %2").arg(channel).arg(on ? QStringLiteral("开") : QStringLiteral("关")));
}

void MainWindow::requestRead(int channel)
{
    send(LedProtocol::GetLuminance, channel, 0, QStringLiteral("CH%1 Read").arg(channel));
}

void MainWindow::requestTrigger(int channel)
{
    send(LedProtocol::TriggerFlash, channel, 0, QStringLiteral("CH%1 触发").arg(channel));
}

void MainWindow::openModeDialog(int channel)
{
    ChannelWidget *widget = channelWidget(channel);
    if (!widget)
        return;

    ModeDialog dialog(channel, widget->mode(), widget->flashDuration(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const int mode = dialog.selectedMode();
    const int flashMs = dialog.flashDurationMs();
    widget->setMode(mode);
    widget->setFlashDuration(flashMs);
    send(LedProtocol::SetMode, channel, mode,
         QStringLiteral("CH%1 设置模式 %2").arg(channel).arg(mode));
    if (mode == 2) {
        send(LedProtocol::SetFlashDuration, channel, flashMs,
             QStringLiteral("CH%1 设置频闪 %2 ms").arg(channel).arg(flashMs),
             QStringLiteral("flash:%1").arg(channel));
    }
}

void MainWindow::clearLog()
{
    m_logView->clear();
}

void MainWindow::setConnectionBusy(bool busy)
{
    m_connectionBusy = busy;
    m_connectButton->setEnabled(!busy && !m_controller->isOpen());
    m_disconnectButton->setEnabled(busy || m_controller->isOpen());
    m_searchButton->setEnabled(!busy);
    m_portCombo->setEnabled(!busy && !m_controller->isOpen());
    m_timeoutSpin->setEnabled(!busy && !m_controller->isOpen());
    m_connectButton->setText(busy ? QStringLiteral("连接中…") : QStringLiteral("连接控制器"));
}

void MainWindow::setConnectedState(bool connected)
{
    m_connectButton->setEnabled(!connected && !m_connectionBusy);
    m_disconnectButton->setEnabled(connected);
    m_searchButton->setEnabled(!connected && !m_connectionBusy);
    m_portCombo->setEnabled(!connected && !m_connectionBusy);
    m_timeoutSpin->setEnabled(!connected && !m_connectionBusy);
    for (int channel = 1; channel <= UiChannelCount; ++channel) {
        ChannelWidget *widget = channelWidget(channel);
        widget->setOperational(connected && channel <= LedProtocol::MaxChannel);
        if (!connected)
            widget->setPowerState(false);
    }
}

void MainWindow::setStatus(const QString &text, const QString &color)
{
    m_statusLabel->setText(text);
    m_statusLabel->setStyleSheet(QStringLiteral("color: %1;").arg(color));
}

void MainWindow::appendLog(const QString &tag, const QString &text, const QString &color)
{
    const QString html = QStringLiteral(
                             "<span style=\"color:%1; font-weight:600;\">%2&gt;</span> "
                             "<span style=\"color:%3;\">%4</span>")
                             .arg(color, tag.toHtmlEscaped(), color, text.toHtmlEscaped());
    m_logView->moveCursor(QTextCursor::End);
    m_logView->insertHtml(html);
    m_logView->insertPlainText(QStringLiteral("\n"));
    m_logView->moveCursor(QTextCursor::End);

    if (m_logView->document()->blockCount() > 600) {
        QTextCursor trim(m_logView->document());
        trim.movePosition(QTextCursor::Start);
        trim.movePosition(QTextCursor::Down, QTextCursor::KeepAnchor, 100);
        trim.removeSelectedText();
    }
    m_logView->verticalScrollBar()->setValue(m_logView->verticalScrollBar()->maximum());
}

void MainWindow::send(LedProtocol::Opcode opcode, int channel, int argument,
                      const QString &context, const QString &coalesceKey)
{
    if (!isConnected())
        return;
    m_controller->sendCommand(opcode, static_cast<quint8>(channel),
                              static_cast<quint8>(qBound(0, argument, 255)), context,
                              coalesceKey);
}

ChannelWidget *MainWindow::channelWidget(int channel) const
{
    if (channel < 1 || channel > UiChannelCount)
        return nullptr;
    return m_channels[channel - 1];
}

bool MainWindow::isConnected() const
{
    return m_connected && m_controller->isOpen();
}
