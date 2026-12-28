#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QEvent>
#include <QScreen>

// Preview only. Authentication and idle handling remain with KScreenLocker.
class Preview final : public QQuickView {
    bool event(QEvent *e) override {
        switch (e->type()) {
        case QEvent::KeyPress:
        case QEvent::MouseButtonPress:
        case QEvent::TouchBegin:
            close();
            return true;
        default:
            return QQuickView::event(e);
        }
    }
};

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    Preview view;
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.setColor(Qt::black);
    view.setCursor(Qt::BlankCursor);
    view.setSource(QUrl::fromLocalFile(QStringLiteral("/usr")
        + "/share/plasma/wallpapers/com.sysvoid.northernwatch/contents/ui/NorthernWatch.qml"));
    if (view.status() != QQuickView::Ready) return 1;
    if(app.arguments().contains("--test-motion")) {
        auto motion=view.rootObject()->property("animateMotion");
        return motion.isValid() && !motion.toBool()?0:2;
    }
    view.resize(view.screen()->size());
    view.showFullScreen();
    return app.exec();
}
