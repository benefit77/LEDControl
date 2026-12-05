#ifndef LEDPROTOCOL_H
#define LEDPROTOCOL_H

#include <QByteArray>
#include <QString>

namespace LedProtocol {

constexpr int MinChannel = 1;
constexpr int MaxChannel = 4;

enum Opcode : quint8 {
    TurnOn = '1',
    TurnOff = '2',
    SetLuminance = '3',
    GetLuminance = '4',
    TriggerFlash = '7',
    SetMode = '8',
    SetFlashDuration = '9'
};

QByteArray encode(Opcode opcode, quint8 channel, quint8 argument);
int replyLength(Opcode opcode);
quint8 decodeLuminance(const QByteArray &reply);
bool decodeAccepted(const QByteArray &reply);
QString opcodeName(Opcode opcode);
QString frameText(const QByteArray &frame);
QString hexDump(const QByteArray &bytes);

} // namespace LedProtocol

#endif // LEDPROTOCOL_H
