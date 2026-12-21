#pragma once
#include "pin.h"

namespace ui {
// The session lives in the current user's settings directory, outside the
// portable folder. Save the editable crop only, never the captured desktop.
inline QString sessionPath(const QSettings &prefs,const QString &stage){
    return QFileInfo(prefs.fileName()).absolutePath()+"/"+QFileInfo(stage).fileName()+".session";
}
inline bool saveSession(QSettings &prefs,const QString &stage,const QString &image){
    prefs.sync();
    if(prefs.status()!=QSettings::NoError)return false;
    QList<DesktopPin*> pins;
    for(auto w:QApplication::topLevelWidgets())
        if(auto pin=dynamic_cast<DesktopPin*>(w);pin&&pin->isVisible())pins<<pin;
    if(pins.isEmpty()&&image.isEmpty())return true;
    const auto path=sessionPath(prefs,stage);
    if(!QDir().mkpath(QFileInfo(path).absolutePath()))return false;
    QSaveFile file(path);
    if(!file.open(QIODevice::WriteOnly))return false;
    QDataStream out(&file);out.setVersion(QDataStream::Qt_6_5);
    out<<quint32(1)<<image<<quint32(pins.size());
    for(auto pin:pins){
        out<<pin->geometry()<<pin->savedPath<<pin->source<<pin->image<<quint32(pin->marks.size());
        for(const auto &m:pin->marks)
            out<<int(m.type)<<int(m.arrow)<<m.color<<m.size<<m.points<<m.text<<m.replaces<<m.crop<<m.tiles;
    }
    return out.status()==QDataStream::Ok&&file.commit();
}
inline bool restoreSession(QSettings &prefs,const QString &stage,QString &image){
    QFile file(sessionPath(prefs,stage));
    if(!file.exists())return true;
    if(!file.open(QIODevice::ReadOnly))return false;
    QDataStream in(&file);in.setVersion(QDataStream::Qt_6_5);
    quint32 version=0,count=0;
    in>>version>>image>>count;
    if(version!=1||count>10000)return false;
    QList<DesktopPin*> pins;
    for(quint32 i=0;i<count;++i){
        QRect bounds;QString saved;
        QImage source,pixels;
        quint32 marks=0;
        in>>bounds>>saved>>source>>pixels>>marks;
        if(!bounds.isValid()||pixels.isNull()||source.isNull()||marks>100000||in.status()!=QDataStream::Ok){
            qDeleteAll(pins);return false;
        }
        auto screen=QGuiApplication::screenAt(bounds.center());
        auto pin=new DesktopPin(pixels,bounds,screen?screen:QGuiApplication::primaryScreen(),&prefs);
        pins<<pin;
        pin->savedPath=saved;pin->source=std::move(source);
        for(quint32 j=0;j<marks;++j){
            Mark m;int type=0,arrow=0;
            in>>type>>arrow>>m.color>>m.size>>m.points>>m.text>>m.replaces>>m.crop>>m.tiles;
            if(in.status()!=QDataStream::Ok){qDeleteAll(pins);return false;}
            m.type=Glyph(type);m.arrow=ArrowKind(arrow);pin->marks<<m;
        }
    }
    if(in.status()!=QDataStream::Ok||!in.atEnd()){qDeleteAll(pins);return false;}
    for(auto pin:pins)pin->show();
    file.close();file.remove();
    return true;
}
}
