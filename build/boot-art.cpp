// Generate GRUB's RGBA icon set and nine-slice cards at build time.
#include <QImage>
#include <QGuiApplication>
#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QDir>

static void save(const QImage &im, QString name) {
    if (!im.save(name+".png")) qFatal("Cannot write GRUB artwork");
}
int main(int argc, char **argv) {
    QGuiApplication app(argc,argv);
    if (!QDir().mkpath("icons")) return 1;
    for (bool selected : {false,true}) {
        QImage tile(48,48,QImage::Format_ARGB32);
        tile.fill(Qt::transparent);
        QPainter p(&tile);
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(selected ? QColor(0,92,101,246) : QColor(24,43,62,225));
        p.setPen(QPen(selected ? QColor("#9df4ef") : QColor("#91adbf"),selected?2:1));
        p.drawRoundedRect(QRectF(1,1,46,46),14,14);
        p.end();
        QStringList parts{"nw","n","ne","w","c","e","sw","s","se"};
        for (int i=0;i<9;i++)
            save(tile.copy(i%3*16,i/3*16,16,16),QString(selected?"focus_":"row_")+parts[i]);
    }
    QImage badge(36,36,QImage::Format_ARGB32);
    badge.fill(Qt::transparent);
    QPainter p(&badge);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(QColor("#c6f4ff"));
    p.setPen(Qt::NoPen);
    for (int i=0;i<4;i++) p.drawRect(3+i%2*16,3+i/2*16,14,14);
    p.end();
    save(badge,"icons/windows");
    badge = QImage(96,96,QImage::Format_ARGB32);
    badge.fill(Qt::transparent);
    p.begin(&badge);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(QColor("#dbffff"));
    p.setPen(Qt::NoPen);
    p.scale(2,2);
    QPainterPath wolf;
    wolf.addPolygon(QPolygonF{{3,23},{9,3},{19,12},{29,12},{39,3},{45,23},{35,30},{24,45},{13,30}});
    wolf.addPolygon(QPolygonF{{9,23},{16,18},{24,24},{32,18},{39,23},{32,26},{24,38},{16,26}});
    p.drawPath(wolf);
    p.end();
    // A static title remains legible even when firmware restricts GRUB fonts.
    QImage title(440,120,QImage::Format_ARGB32);
    title.fill(Qt::transparent);
    p.begin(&title);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QRect(190,0,60,60),badge);
    int id = QFontDatabase::addApplicationFont("/build/root/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf");
    if (id < 0) return 1;
    QFont font(QFontDatabase::applicationFontFamilies(id).first());
    font.setPixelSize(32);
    p.setFont(font);
    p.setPen(Qt::white);
    p.drawText(QRect(0,60,440,60),Qt::AlignCenter,"Choose what to start");
    p.end();
    save(title,"wolf");
    badge = badge.scaled(36,36,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    save(badge,"icons/sysvoid");
    save(badge,"icons/gnu-linux");
}
