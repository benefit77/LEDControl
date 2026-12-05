#include "serialcontroller.h"

SerialController::SerialController(QObject *parent)
    : QObject(parent), m_hasCurrent(false), m_expectedReplyBytes(0), m_timeoutMs(500)
{
    m_responseTimer.setSingleShot(true);

    connect(&m_port, &QSerialPort::readyRead, this, &SerialController::onReadyRead);
    connect(&m_port, &QSerialPort::errorOccurred, this, &SerialController::onSerialError);
    connect(&m_responseTimer, &QTimer::timeout, this, &SerialController::onResponseTimeout);
}

bool SerialController::isOpen() const
{
    return m_port.isOpen();
}

QString SerialController::portName() const
{
    return m_port.portName();
}

int SerialController::transactionTimeout() const
{
    return m_timeoutMs;
}

void SerialController::setTransactionTimeout(int milliseconds)
{
    m_timeoutMs = qBound(100, milliseconds, 10000);
}

void SerialController::openPort(const QString &portName)
{
    if (m_port.isOpen())
        closePort();

    m_queue.clear();
    m_receiveBuffer.clear();
    m_lastReply.clear();
    m_port.setPortName(portName);
    m_port.setBaudRate(9600);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setFlowControl(QSerialPort::NoFlowControl);

    emit opening(portName);
    if (!m_port.open(QIODevice::ReadWrite)) {
        emit connectionFailed(QStringLiteral("无法打开 %1：%2").arg(portName, m_port.errorString()));
        return;
    }

    m_port.clear(QSerialPort::AllDirections);
    m_queue.enqueue(Request{LedProtocol::GetLuminance, 1, 0,
                            QStringLiteral("控制器握手"), QString(), true});
    startNext();
}

void SerialController::closePort()
{
    const bool wasOpen = m_port.isOpen();
    const QString previousPort = m_port.portName();
    m_responseTimer.stop();
    m_queue.clear();
    m_receiveBuffer.clear();
    m_lastReply.clear();
    m_hasCurrent = false;
    m_expectedReplyBytes = 0;
    if (m_port.isOpen())
        m_port.close();

    if (wasOpen)
        emit disconnected(QStringLiteral("%1 已断开").arg(previousPort));
}

void SerialController::sendCommand(LedProtocol::Opcode opcode, quint8 channel, quint8 argument,
                                   const QString &context, const QString &coalesceKey)
{
    if (!m_port.isOpen()) {
        emit commandFinished(context, false, static_cast<int>(opcode), channel, argument,
                             QStringLiteral("串口尚未连接"));
        return;
    }

    if (!coalesceKey.isEmpty()) {
        for (int index = m_queue.size() - 1; index >= 0; --index) {
            if (m_queue.at(index).coalesceKey == coalesceKey)
                m_queue.removeAt(index);
        }
    }

    m_queue.enqueue(Request{opcode, channel, argument, context, coalesceKey, false});
    if (!m_hasCurrent)
        startNext();
}

void SerialController::startNext()
{
    if (m_hasCurrent)
        return;
    if (!m_port.isOpen()) {
        failAll(QStringLiteral("串口尚未连接"));
        return;
    }
    if (m_queue.isEmpty())
        return;

    m_current = m_queue.dequeue();
    m_hasCurrent = true;
    m_receiveBuffer.clear();
    m_lastReply.clear();
    m_expectedReplyBytes = LedProtocol::replyLength(m_current.opcode);

    m_port.clear(QSerialPort::Input);
    const QByteArray frame = LedProtocol::encode(m_current.opcode, m_current.channel, m_current.argument);
    const qint64 written = m_port.write(frame);
    if (written != frame.size()) {
        finishCurrent(false, QStringLiteral("请求发送失败：%1").arg(m_port.errorString()));
        return;
    }

    emit requestSent(m_current.context, frame);
    m_responseTimer.start(m_timeoutMs);
}

void SerialController::onReadyRead()
{
    if (!m_hasCurrent)
        return;

    m_receiveBuffer.append(m_port.readAll());
    if (m_receiveBuffer.size() < m_expectedReplyBytes)
        return;

    const QByteArray reply = m_receiveBuffer.left(m_expectedReplyBytes);
    m_receiveBuffer.clear();
    m_lastReply = reply;
    emit responseReceived(m_current.context, reply);

    if (m_current.opcode == LedProtocol::GetLuminance) {
        finishCurrent(reply.size() == 8, reply.size() == 8 ? QString()
                                                           : QStringLiteral("亮度应答长度不正确"));
        return;
    }

    if (!LedProtocol::decodeAccepted(reply)) {
        finishCurrent(false, reply.isEmpty() ? QStringLiteral("控制器没有返回应答")
                                             : QStringLiteral("控制器拒绝了该指令"));
        return;
    }

    finishCurrent(true, QString());
}

void SerialController::onResponseTimeout()
{
    if (!m_hasCurrent)
        return;
    finishCurrent(false, QStringLiteral("等待控制器响应超时（%1 ms）").arg(m_timeoutMs));
}

void SerialController::onSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError)
        return;

    if (error == QSerialPort::ResourceError || error == QSerialPort::DeviceNotFoundError
        || error == QSerialPort::PermissionError) {
        const QString reason = serialErrorText(error);
        if (m_hasCurrent) {
            m_responseTimer.stop();
            const Request current = m_current;
            m_hasCurrent = false;
            emit commandFinished(current.context, false, static_cast<int>(current.opcode),
                                 current.channel, current.argument, reason);
        }
        const bool wasOpen = m_port.isOpen();
        m_queue.clear();
        m_receiveBuffer.clear();
        m_expectedReplyBytes = 0;
        if (m_port.isOpen())
            m_port.close();
        if (wasOpen)
            emit disconnected(reason);
    }
}

void SerialController::finishCurrent(bool success, const QString &error)
{
    if (!m_hasCurrent)
        return;

    m_responseTimer.stop();
    const Request current = m_current;
    m_hasCurrent = false;
    m_expectedReplyBytes = 0;

    if (current.probe) {
        if (success) {
            const int luminance = LedProtocol::decodeLuminance(m_lastReply);
            emit connected(m_port.portName(), luminance);
            startNext();
        } else {
            const QString port = m_port.portName();
            m_queue.clear();
            if (m_port.isOpen())
                m_port.close();
            emit connectionFailed(QStringLiteral("%1 未识别到光源控制器：%2").arg(port, error));
        }
        return;
    }

    if (success && current.opcode == LedProtocol::GetLuminance)
        emit luminanceRead(current.channel, LedProtocol::decodeLuminance(m_lastReply));
    emit commandFinished(current.context, success, static_cast<int>(current.opcode),
                         current.channel, current.argument, error);
    startNext();
}

void SerialController::failAll(const QString &reason)
{
    while (!m_queue.isEmpty()) {
        const Request request = m_queue.dequeue();
        emit commandFinished(request.context, false, static_cast<int>(request.opcode),
                             request.channel, request.argument, reason);
    }
}

QString SerialController::serialErrorText(QSerialPort::SerialPortError error) const
{
    if (error == QSerialPort::PermissionError) {
        return QStringLiteral("没有串口访问权限，请将当前用户加入 dialout 组后重新登录");
    }
    if (error == QSerialPort::ResourceError)
        return QStringLiteral("串口设备已断开：%1").arg(m_port.errorString());
    if (error == QSerialPort::DeviceNotFoundError)
        return QStringLiteral("串口设备不存在");
    return QStringLiteral("串口错误：%1").arg(m_port.errorString());
}
