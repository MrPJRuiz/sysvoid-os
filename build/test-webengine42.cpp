#include <QGuiApplication>
#include <QWebEnginePage>
#include <QTimer>
#include <QDebug>
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    QWebEnginePage page;
    QObject::connect(&page, &QWebEnginePage::loadFinished, &app, [&](bool ok) {
        if (!ok) return app.exit(2);
        page.runJavaScript(R"JS(
            /ß/i.test("ß") && !/ß/i.test("SS") &&
            !/[ß]/i.test("\u{1df95}") && !/ß/i.test("\u{1df95}") &&
            /ß/iu.test("ẞ") && !/ß/i.test("ẞ") &&
            /[a-z]/iu.test("ſ") && !/[a-z]/i.test("ſ") &&
            /𐐀/iu.test("𐐨") && !/𐐀/i.test("𐐨") &&
            new Intl.Collator("en").compare("a", "z") < 0
        )JS", [&](const QVariant &value) {
            qInfo() << "WebEngine Unicode and legacy case folding" << value;
            app.exit(value.toBool() ? 0 : 1);
        });
    });
    QTimer::singleShot(30000, &app, [&] { app.exit(3); });
    page.setHtml("<p>sysVoid</p>");
    return app.exec();
}
