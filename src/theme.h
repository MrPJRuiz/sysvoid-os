#pragma once
#include <QtWidgets>
#include "preferences.h"

namespace lake {
constexpr int automatic = -1, night = 0, sunrise = 1, day = 2, sunset = 3;
constexpr int scene(int hour) {
    if (hour < 5 || hour >= 19) return night;
    if (hour < 7) return sunrise;
    return hour < 17 ? day : sunset;
}
inline QString wallpaper(int mode) {
    switch (mode) {
    case sunrise: return "dawn.png";
    case day: return "day.png";
    case sunset: return "sunset.png";
    default: return "night.png";
    }
}
inline int choice() {
    const int value = QSettings("sysvoid-os","sysvoid-os").value("scene",automatic).toInt();
    return value >= night && value <= sunset ? value : automatic;
}
inline int currentScene() {
    int mode = choice();
    if(mode!=automatic)return mode;
    auto t=QSettings("sysvoid-os","sysvoid-os").value("sunSchedule",false).toBool()?solar::today(solar::saved()):QList<int>{};
    if(!preferences::ordered(t))t=preferences::times();
    const int minute=QTime::currentTime().msecsSinceStartOfDay()/60000;
    return minute<t[0]||minute>=t[3]?night:minute<t[1]?sunrise:minute<t[2]?day:sunset;
}
constexpr bool darkScene(int mode) { return mode == night || mode == sunrise; }
inline bool dark() { return darkScene(currentScene()); }
inline void select(int mode) {
    QSettings prefs("sysvoid-os","sysvoid-os");
    prefs.setValue("scene",mode);
    prefs.sync();
}
inline QString name() { return dark() ? "SysVoidNight" : "SysVoidDay"; }
inline QString accent() { return dark() ? "#7dc5ea" : "#00777a"; }
inline QIcon icon(const QString &id) {
    auto path = "/usr/share/icons/"+name()+"/scalable/apps/sysvoid-app-"+id+".svg";
    return QFile::exists(path) ? QIcon(path) : QIcon::fromTheme(id);
}
// Resolve the SVG at paint time, including after a window crosses displays.
class IconLabel final : public QLabel {
    QIcon artwork;
public:
    IconLabel(QIcon icon,int edge):artwork(std::move(icon)) {
        setFixedSize(edge,edge);
    }
    void setIcon(QIcon icon) { artwork=std::move(icon); update(); }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        artwork.paint(&painter,rect(),Qt::AlignCenter);
    }
};
inline QIcon symbol(const QString &id, int size=18) {
    auto pixmap = QIcon::fromTheme(id+"-symbolic",QIcon::fromTheme(id)).pixmap(QSize(size,size), 3.0);
    if (pixmap.isNull()) return {};
    // Keep details inside full-color icons which have an opaque background.
    auto image = pixmap.toImage();
    for (int y=0; y<image.height(); ++y)
        for (int x=0; x<image.width(); ++x) {
            const QColor pixel=image.pixelColor(x,y);
            if (pixel.alpha()>128 && pixel.hslSaturation()>75) return QIcon(pixmap);
        }
    QPainter painter(&pixmap);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pixmap.rect(),QColor(dark()?"#cfe9fc":"#285767"));
    painter.end();
    return QIcon(pixmap);
}
inline void style(QWidget &window) {
    const bool d = dark();
    window.setStyleSheet(QString(R"(
        QWidget {color:%1;font:14px "Noto Sans";selection-background-color:%5;selection-color:%7}
        QWidget#base,QDialog,QMessageBox {background:%2}
        QTabWidget::pane {background:%2;border:1px solid %4;border-radius:10px}
        QTabBar::tab {background:%3;color:%1;padding:9px 14px;border-top-left-radius:8px;border-top-right-radius:8px;margin-right:3px}
        QTabBar::tab:selected {background:%5;color:%7}
        QTableWidget,QComboBox QAbstractItemView {background:%3;color:%1;border:1px solid %4}
        QHeaderView::section {background:%2;color:%1;border:none;padding:7px}
        #card {background:%6;border:1px solid %4;border-radius:20px}
        #foot {border-top:1px solid %4}
        QLabel {background:transparent}
        QLabel#rail {background:%3;color:%5;padding:26px;font-weight:600}
        QLabel#card {background:%3;border-radius:12px;padding:14px}
        QLabel#code {background:#fff3d9;color:#302716;border-radius:8px;padding:15px}
        QLineEdit,QComboBox,QSpinBox {background:%3;border:1px solid %4;border-radius:12px;padding:8px}
        QLineEdit:focus,QPushButton:focus {border:2px solid %5}
        QListWidget,QScrollArea,QWidget#content {background:transparent;border:none;outline:none}
        QScrollBar:vertical {background:%2;width:8px;margin:0}
        QScrollBar::handle:vertical {background:%4;border-radius:4px;min-height:24px}
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0}
        QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical {background:%2}
        QListWidget::item {padding:5px 8px;border:2px solid transparent;border-radius:9px}
        QListWidget::item:hover,QPushButton:hover {background:%8}
        QListWidget::item:selected {background:%8;color:%1;border-color:%5}
        QPushButton {background:%3;border:1px solid %4;border-radius:10px;padding:7px}
        #card QPushButton {background:transparent;border:none}
        #card QPushButton:hover,#card QPushButton:focus {background:%8}
        #card QPushButton#automatic {background:%3;border:1px solid %4;border-radius:16px}
        QPushButton#go,#card QPushButton#automatic:checked {background:%5;color:%7}
        QPushButton:disabled {background:%4;color:%2}
    )").arg(d?"#f1f7fc":"#152a38",d?"#2c3a49":"#e7f1f8",d?"#394a5b":"#f8fcff",
            d?"#738699":"#c0d5e1",accent(),d?"rgba(46,62,79,232)":"rgba(231,242,250,230)",
            d?"#0f2232":"white",d?"#486079":"#cce8ee"));
}
}
