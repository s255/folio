// Folio — a day's booklet on one sheet.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

#include "backend.h"
#include "cli.h"
#include "sheetitem.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QStringList arguments;
    for (int i = 1; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);
    if (!arguments.isEmpty())
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("folio"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setDesktopFileName(QStringLiteral("folio"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("folio")));
    QQuickStyle::setStyle(QStringLiteral("Material"));

    const QString language = qEnvironmentVariable("FOLIO_LANGUAGE");
    Translator translator(language);
    app.installTranslator(&translator);

    const QString themeDir = qEnvironmentVariable("FOLIO_THEME");
    Theme theme(themeDir.isNull() ? QString() : themeDir);
    Backend backend;

    if (!arguments.isEmpty())
        return runCli(arguments, backend);

    qmlRegisterType<SheetItem>("Folio", 1, 0, "Sheet");

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    QObject::connect(&translator, &Translator::changed, &backend, &Backend::retranslate);
    engine.rootContext()->setContextProperty(QStringLiteral("translator"), &translator);
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.rootContext()->setContextProperty(QStringLiteral("startHelp"), qEnvironmentVariable("FOLIO_HELP") == QLatin1String("1"));
    engine.rootContext()->setContextProperty(QStringLiteral("startOnSheet"), qEnvironmentVariable("FOLIO_SHEET") == QLatin1String("1"));
    engine.rootContext()->setContextProperty(QStringLiteral("folioSize"), qEnvironmentVariable("FOLIO_SIZE"));
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    const QString grab = qEnvironmentVariable("FOLIO_GRAB");
    if (!grab.isEmpty()) {
        QTimer::singleShot(500, &app, [&engine, grab, &app] {
            auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
            if (window)
                window->grabWindow().save(grab);
            app.quit();
        });
    }

    return app.exec();
}
