#include "protocol.h"

#include <QCoreApplication>
#include <QDebug>

namespace {

int failures = 0;

void expectEqual(const QString &name, const QByteArray &actual, const QByteArray &expected)
{
    if (actual == expected)
        return;
    qCritical().noquote() << "FAIL" << name << "actual=" << LedProtocol::hexDump(actual)
                          << "expected=" << LedProtocol::hexDump(expected);
    ++failures;
}

void expectEqual(const QString &name, int actual, int expected)
{
    if (actual == expected)
        return;
    qCritical().noquote() << "FAIL" << name << "actual=" << actual << "expected=" << expected;
    ++failures;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app)

    expectEqual(QStringLiteral("set luminance 56 on CH1"),
                LedProtocol::encode(LedProtocol::SetLuminance, 1, 56), "$310381D");
    expectEqual(QStringLiteral("turn on CH1"),
                LedProtocol::encode(LedProtocol::TurnOn, 1, 0), "$1100014");
    expectEqual(QStringLiteral("read CH1"),
                LedProtocol::encode(LedProtocol::GetLuminance, 1, 0), "$4100011");
    expectEqual(QStringLiteral("flash CH1"),
                LedProtocol::encode(LedProtocol::TriggerFlash, 1, 0), "$7100012");
    expectEqual(QStringLiteral("mode 2 on CH4"),
                LedProtocol::encode(LedProtocol::SetMode, 4, 2), "$840021A");
    expectEqual(QStringLiteral("flash 255 on CH2"),
                LedProtocol::encode(LedProtocol::SetFlashDuration, 2, 255), "$920FF1F");

    expectEqual(QStringLiteral("decode luminance AB"), LedProtocol::decodeLuminance("$000AB00"), 0xAB);
    expectEqual(QStringLiteral("decode lowercase luminance"), LedProtocol::decodeLuminance("$000ab00"), 0xAB);
    expectEqual(QStringLiteral("reply length read"), LedProtocol::replyLength(LedProtocol::GetLuminance), 8);
    expectEqual(QStringLiteral("reply length command"), LedProtocol::replyLength(LedProtocol::TurnOn), 1);
    expectEqual(QStringLiteral("accepted retcode"), LedProtocol::decodeAccepted("$") ? 1 : 0, 1);
    expectEqual(QStringLiteral("rejected retcode"), LedProtocol::decodeAccepted("&") ? 1 : 0, 0);

    if (failures == 0) {
        qInfo().noquote() << "protocol tests passed";
        return 0;
    }
    return 1;
}
