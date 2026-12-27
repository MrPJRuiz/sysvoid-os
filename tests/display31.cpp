// Exercise the image loaders and SVG icon engine installed in the live filesystem.
#include <QGuiApplication>
#include <QDir>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QDebug>

int main(int argc, char **argv) {
    QGuiApplication app(argc,argv);
    for (QString scene : {"dawn","day","sunset","night"}) {
        QImage image("/usr/share/sysvoid-os/"+scene+".png");
        if (image.size()!=QSize(3840,2160)) qFatal("Bad scene: %s",qPrintable(scene));
        for (QSize size : {QSize(1920,1080),QSize(2560,1440),QSize(3840,2160),QSize(3440,1440),QSize(1920,1200)}) {
            auto frame=image.scaled(size,Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
            if(frame.width()<size.width() || frame.height()<size.height()) return 1;
            auto crop=frame.copy(QRect(QPoint((frame.width()-size.width())/2,(frame.height()-size.height())/2),size));
            if(crop.size()!=size || crop.pixel(0,0)==crop.pixel(size.width()-1,size.height()-1))
                qFatal("Invalid wallpaper crop: %s",qPrintable(scene));
        }
    }
    for (QString theme : {"SysVoidDay","SysVoidNight"}) {
        QDir dir("/usr/share/icons/"+theme+"/scalable/apps");
        const auto files=dir.entryList({"*.svg"}, QDir::Files);
        if (files.size()<250) return 2;
        for (auto file : files) {
            QIcon icon(dir.filePath(file));
            for(double scale : {1.,1.25,1.5,1.75,2.}) {
                for (int edge : {20,48,96}) {
                    QImage frame(edge*scale,edge*scale,QImage::Format_ARGB32_Premultiplied);
                    frame.setDevicePixelRatio(scale);
                    frame.fill(Qt::transparent);
                    QPainter painter(&frame);
                    icon.paint(&painter,QRect(0,0,edge,edge));
                    painter.end();
                    int visible=0;
                    for (int y=0;y<frame.height();++y) {
                        auto row=reinterpret_cast<const QRgb *>(frame.constScanLine(y));
                        for(int x=0;x<frame.width();++x) visible+=qAlpha(row[x])>32;
                    }
                    if(visible<frame.width()*frame.height()/100)
                        qFatal("Empty or undersized icon: %s at %.2fx",qPrintable(file),scale);
                }
            }
        }
        qInfo()<<theme<<files.size()<<"SVG files passed at 100%, 125%, 150%, 175% and 200%";
    }
}
