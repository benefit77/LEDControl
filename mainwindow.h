#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "protocol.h"

#include <QMainWindow>

class ChannelWidget;
class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;
class QTextEdit;
class SerialController;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    bool connectToPort(const QString &portName);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void refreshPorts();
    void connectController();
    void disconnectController();
    void onOpening(const QString &portName);
    void onConnected(const QString &portName, int luminance);
    void onConnectionFailed(const QString &reason);
    void onDisconnected(const QString &reason);

    void onRequestSent(const QString &context, const QByteArray &frame);
    void onResponseReceived(const QString &context, const QByteArray &reply);
    void onLuminanceRead(int channel, int value);
    void onCommandFinished(const QString &context, bool success, int opcode, int channel,
                           int argument, const QString &error);

    void requestPower(int channel, bool on);
    void requestRead(int channel);
    void requestTrigger(int channel);
    void openModeDialog(int channel);
    void clearLog();

private:
    static constexpr int UiChannelCount = 8;

    void buildUi();
    void applyStyle();
    void restoreSettings();
    void saveSettings();
    void setConnectionBusy(bool busy);
    void setConnectedState(bool connected);
    void setStatus(const QString &text, const QString &color);
    void appendLog(const QString &tag, const QString &text, const QString &color);
    void send(LedProtocol::Opcode opcode, int channel, int argument, const QString &context,
              const QString &coalesceKey = QString());
    ChannelWidget *channelWidget(int channel) const;
    bool isConnected() const;

    SerialController *m_controller;
    QComboBox *m_portCombo;
    QPushButton *m_searchButton;
    QPushButton *m_connectButton;
    QPushButton *m_disconnectButton;
    QSpinBox *m_timeoutSpin;
    QLabel *m_statusLabel;
    QLabel *m_lastFrameLabel;
    QTextEdit *m_logView;
    ChannelWidget *m_channels[UiChannelCount];
    bool m_connectionBusy;
    bool m_connected;
};

#endif // MAINWINDOW_H
