#include "protocol.h"

#include <QStringList>

namespace {

QChar hexDigit(quint8 value)
{
    const quint8 nibble = value & 0x0f;
    return QChar(nibble < 10 ? ('0' + nibble) : ('A' + nibble - 10));
}

quint8 hexValue(char value)
{
    if (value >= '0' && value <= '9')
        return static_cast<quint8>(value - '0');
    if (value >= 'A' && value <= 'F')
        return static_cast<quint8>(value - 'A' + 10);
    if (value >= 'a' && value <= 'f')
        return static_cast<quint8>(value - 'a' + 10);
    return 0;
}

} // namespace

namespace LedProtocol {

QByteArray encode(Opcode opcode, quint8 channel, quint8 argument)
{
    QByteArray frame;
    frame.reserve(8);
    frame.append('$');
    frame.append(static_cast<char>(opcode));
    frame.append(channel < 10 ? QChar('0' + channel).toLatin1() : QChar('A' + channel - 10).toLatin1());
    frame.append('0');
    frame.append(hexDigit(argument >> 4).toLatin1());
    frame.append(hexDigit(argument & 0x0f).toLatin1());

    quint8 checksum = 0;
    for (char byte : frame)
        checksum ^= static_cast<quint8>(byte);

    frame.append(hexDigit(checksum >> 4).toLatin1());
    frame.append(hexDigit(checksum & 0x0f).toLatin1());
    return frame;
}

int replyLength(Opcode opcode)
{
    return opcode == GetLuminance ? 8 : 1;
}

quint8 decodeLuminance(const QByteArray &reply)
{
    if (reply.size() != 8)
        return 0;
    return static_cast<quint8>((hexValue(reply.at(4)) << 4) | hexValue(reply.at(5)));
}

bool decodeAccepted(const QByteArray &reply)
{
    return !reply.isEmpty() && reply.at(0) == '$';
}

QString opcodeName(Opcode opcode)
{
    switch (opcode) {
    case TurnOn:
        return QStringLiteral("开启通道");
    case TurnOff:
        return QStringLiteral("关闭通道");
    case SetLuminance:
        return QStringLiteral("设置亮度");
    case GetLuminance:
        return QStringLiteral("读取亮度");
    case TriggerFlash:
        return QStringLiteral("触发频闪");
    case SetMode:
        return QStringLiteral("设置模式");
    case SetFlashDuration:
        return QStringLiteral("设置频闪时间");
    }
    return QStringLiteral("未知指令");
}

QString frameText(const QByteArray &frame)
{
    return QString::fromLatin1(frame);
}

QString hexDump(const QByteArray &bytes)
{
    QStringList fields;
    fields.reserve(bytes.size());
    for (char byte : bytes) {
        fields.append(QStringLiteral("%1")
                          .arg(static_cast<quint8>(byte), 2, 16, QLatin1Char('0'))
                          .toUpper());
    }
    return fields.join(QLatin1Char(' '));
}

} // namespace LedProtocol
