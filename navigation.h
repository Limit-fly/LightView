#pragma once
#include <QtGui>

namespace ui {
// A decoded original is shared with the viewer. The smaller image is only
// for painting at fit zoom and can be regenerated without opening the file.
struct ImageFrame {
    QImage original,fitted;
    QString format;
    qint64 bytes=-1;
    QDateTime modified;
    bool deferred=false;
    static constexpr qint64 maxCachedBytes=256LL*1024*1024;

    bool matches(const QFileInfo &file)const{
        return file.isFile()&&bytes==file.size()&&modified==file.lastModified();
    }
    bool cacheable()const{
        return original.sizeInBytes()+fitted.sizeInBytes()<=maxCachedBytes;
    }
    static QSize scaledSize(QSize size,double scale){
        if(scale>=.99||size.width()*scale*size.height()*scale>=12000000)return {0,0};
        return (QSizeF(size)*scale).toSize().expandedTo({1,1});
    }
    QSize fitSize(QSize canvas,qreal dpr)const{
        if(original.isNull())return {0,0};
        const auto scale=qMin(double(canvas.width())/original.width(),double(canvas.height())/original.height());
        return scaledSize(original.size(),scale*dpr);
    }
    void read(const QFileInfo &file,bool speculative){
        bytes=file.size();modified=file.lastModified();
        if(!file.isFile())return;
        QImageReader reader(file.absoluteFilePath());
        reader.setAutoTransform(true);
        if(speculative){
            const auto size=reader.size();
            if(size.isValid()&&qint64(size.width())*size.height()>maxCachedBytes/4){
                deferred=true;return;
            }
        }
        format=QString::fromLatin1(reader.format().toUpper());
        original=reader.read();
        if(!original.isNull())original.setDevicePixelRatio(1.);
    }
    void prepare(QSize canvas,qreal dpr,bool speculative){
        const auto size=fitSize(canvas,dpr);
        if(size!=fitted.size())
            fitted=size.isEmpty()?QImage():original.scaled(size,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        if(speculative&&!cacheable()){
            original={};fitted={};deferred=true;
        }
    }
};
}
