#ifndef SERIALCONTROLLER_H
#define SERIALCONTROLLER_H

#include "protocol.h"

#include <QByteArray>
#include <QObject>
#include <QQueue>
#include <QSerialPort>
#include <QTimer>

class SerialController : public QObject
{
    Q_OBJECT

public:
    explicit SerialController(QObject *parent = nullptr);

    bool isOpen() const;
    QString portName() const;
    int transactionTimeout() const;
    void setTransactionTimeout(int milliseconds);

    void openPort(const QString &portName);
    void closePort();
    void sendCommand(LedProtocol::Opcode opcode, quint8 channel, quint8 argument,
                     const QString &context, const QString &coalesceKey = QString());

signals:
    void opening(const QString &portName);
    void connected(const QString &portName, int luminance);
    void connectionFailed(const QString &reason);
    void disconnected(const QString &reason);

    void requestSent(const QString &context, const QByteArray &frame);
    void responseReceived(const QString &context, const QByteArray &reply);
    void luminanceRead(int channel, int value);
    void commandFinished(const QString &context, bool success, int opcode, int channel,
                         int argument, const QString &error);

private slots:
    void onReadyRead();
    void onSerialError(QSerialPort::SerialPortError error);
    void onResponseTimeout();

private:
    struct Request {
        LedProtocol::Opcode opcode;
        quint8 channel;
        quint8 argument;
        QString context;
        QString coalesceKey;
        bool probe;
    };

    void startNext();
    void finishCurrent(bool success, const QString &error);
    void failAll(const QString &reason);
    QString serialErrorText(QSerialPort::SerialPortError error) const;

    QSerialPort m_port;
    QTimer m_responseTimer;
    QQueue<Request> m_queue;
    QByteArray m_receiveBuffer;
    QByteArray m_lastReply;
    Request m_current;
    bool m_hasCurrent;
    int m_expectedReplyBytes;
    int m_timeoutMs;
};

#endif // SERIALCONTROLLER_H
