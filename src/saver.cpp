#include <QGuiApplication>
#include <QQuickView>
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
    view.setSource(QUrl::fromLocalFile(QCoreApplication::applicationDirPath()
        + "/../share/plasma/wallpapers/com.sysvoid.northernwatch/contents/ui/NorthernWatch.qml"));
    if (view.status() != QQuickView::Ready) return 1;
    view.resize(view.screen()->size());
    view.showFullScreen();
    return app.exec();
}
