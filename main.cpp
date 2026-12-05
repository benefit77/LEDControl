#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFont>
#include <QFontDatabase>
#include <QPixmap>
#include <QTimer>

int main(int argc, char *argv[])
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("LEDControl"));
    QApplication::setApplicationName(QStringLiteral("LEDControl"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    // Keep the interface readable on systems that do not ship a Chinese font.
    const int fontId = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/wqy-microhei.ttc"));
    const QStringList fontFamilies = QFontDatabase::applicationFontFamilies(fontId);
    if (!fontFamilies.isEmpty())
        QApplication::setFont(QFont(fontFamilies.first(), 9));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("LED 光源串口控制台"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption portOption(
        QStringList() << QStringLiteral("p") << QStringLiteral("port"),
        QStringLiteral("启动后连接指定串口，例如 /dev/ttyUSB0 或 COM3。"),
        QStringLiteral("port"));
    parser.addOption(portOption);

    QCommandLineOption screenshotOption(
        QStringLiteral("screenshot"),
        QStringLiteral("把主窗口渲染到 PNG 后退出（布局检查用）。"),
        QStringLiteral("file"));
    parser.addOption(screenshotOption);
    parser.process(app);

    MainWindow window;
    window.show();

    if (parser.isSet(portOption))
        window.connectToPort(parser.value(portOption));

    if (parser.isSet(screenshotOption)) {
        const QString path = parser.value(screenshotOption);
        QTimer::singleShot(500, &app, [&window, path]() {
            const bool saved = window.grab().save(path);
            return saved ? 0 : 1;
        });
        QTimer::singleShot(550, &app, &QApplication::quit);
    }

    return app.exec();
}
