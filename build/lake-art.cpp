// Generate a small boot mark and non-musical UI feedback sounds.
#include <QGuiApplication>
#include <QSvgRenderer>
#include <QPainter>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <cmath>

void sound(QString name,double duration,double hz,double end) {
    QFile f("usr/share/sounds/sysvoid/stereo/"+name+".wav");
    if (!f.open(QIODevice::WriteOnly)) qFatal("sound file");
    QDataStream out(&f);
    out.setByteOrder(QDataStream::LittleEndian);
    const quint32 n=48000*duration;
    out.writeRawData("RIFF",4);out<<quint32(36+n*2);
    out.writeRawData("WAVEfmt ",8);
    out<<quint32(16)<<quint16(1)<<quint16(1)<<quint32(48000)<<quint32(96000)<<quint16(2)<<quint16(16);
    out.writeRawData("data",4);out<<quint32(2*n);
    double phase=0;
    for(unsigned i=0;i<n;i++) {
        double a=double(i)/n;
        phase+=6.283185*(end+(hz-end)*std::exp(-8*a))/48000;
        auto fade=(1-std::exp(-60*a))*std::exp(-6*a)*(1-a);
        out<<qint16(5100*fade*(std::sin(phase)+.18*std::sin(2.71*phase)));
    }
}
int main(int argc,char **argv) {
    QGuiApplication app(argc,argv);
    QSvgRenderer wolf(QStringLiteral("usr/share/icons/SysVoidNight/scalable/apps/sysvoid-start.svg"));
    if(!wolf.isValid())return 1;
    QImage badge(296,296,QImage::Format_ARGB32);badge.fill(Qt::transparent);
    QPainter p(&badge);
    wolf.render(&p,QRectF(4,4,288,288));p.end();
    if (!badge.save("usr/share/plymouth/themes/sysvoid/wolf.png")) return 1;
    sound("desktop-login",.52,290,735);
    sound("message-new-instant",.22,970,595);
    sound("dialog-information",.26,425,717);
    sound("audio-volume-change",.09,685,310);
}
