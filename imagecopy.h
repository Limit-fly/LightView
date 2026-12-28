#pragma once
#include "design.h"

namespace ui {
struct CopyFormat {
    QByteArray codec;
    QStringList extensions;
    int quality=defaultImageQuality;
    bool adjustableQuality()const{return codec=="jpeg"||codec=="webp";}

    bool accepts(const QString &suffix)const{
        return extensions.contains(suffix,Qt::CaseInsensitive);
    }
    bool whiteBackground()const{return codec=="jpeg"||codec=="bmp";}
    QString shortName()const{
        if(codec=="jpeg")return QStringLiteral("JPG");
        if(codec=="webp")return QStringLiteral("WebP");
        return QString::fromLatin1(codec.toUpper());
    }
    QString filter()const{
        QStringList patterns;
        for(const auto &extension:extensions)patterns<<"*."+extension;
        const auto label=codec=="jpeg"?QStringLiteral("JPG / JPEG"):shortName();
        return label+uiText(" 图片 ("," image (")+patterns.join(' ')+")";
    }
    static QByteArray canonical(QByteArray fmt){
        fmt=fmt.toLower();
        if(fmt=="jpg"||fmt=="jfif")return "jpeg";
        if(fmt=="tif")return "tiff";
        return fmt;
    }
    static QList<CopyFormat> available(const QByteArray &source){
        const auto writers=QImageWriter::supportedImageFormats();
        QList<CopyFormat> choices;
        auto add=[&](QByteArray codec,QStringList suffixes){
            if(writers.contains(codec))choices.append(CopyFormat{codec,suffixes});
        };
        add("png",{"png"});add("jpeg",{"jpg","jpeg","jfif"});add("bmp",{"bmp"});
        add("webp",{"webp"});add("tiff",{"tif","tiff"});
        // Keep less common writable originals available without offering
        // specialized encoders (e.g. icon formats) for every photograph.
        for(const auto &f:choices)if(f.codec==source)return choices;
        if(!source.isEmpty())add(source,{QString::fromLatin1(source)});
        return choices;
    }
};

inline constexpr char captureFormatKey[]="capture/saveFormat";
inline constexpr char imageQualityKey[]="capture/saveQuality";
inline int imageQuality(const QSettings *prefs){
    const int value=prefs?prefs->value(imageQualityKey).toInt():0;
    return value>=1&&value<=100?value:defaultImageQuality;
}
inline QString captureFormat(const QSettings *prefs){
    const auto stored=prefs?CopyFormat::canonical(prefs->value(captureFormatKey).toByteArray()):QByteArray();
    // A portable installation may no longer have the original writer plugin.
    for(const auto &fmt:CopyFormat::available({}))
        if(fmt.codec==stored)return QString::fromLatin1(stored);
    return QStringLiteral("png");
}

inline QString writeImageCopy(const QString &name,const QString &source,QImage image,const CopyFormat &fmt){
    if(!fmt.accepts(QFileInfo(name).suffix()))
        return uiText("扩展名和图片格式不一致，请重新选择。","Choose a filename that matches the image format.");
    if(!source.isEmpty()&&QFileInfo(name)==QFileInfo(source))
        return uiText("为保留原图，请选择其他文件名。","Use a different filename to keep the original.");
    if(fmt.whiteBackground()&&image.hasAlphaChannel()){
        QImage flat(image.size(),QImage::Format_RGB32);
        if(!flat.isNull()){
            flat.fill(Qt::white);
            flat.setColorSpace(image.colorSpace());
            QPainter painter(&flat);painter.drawImage(0,0,image);
        }
        image=std::move(flat);
    }
    QSaveFile file(name);
    QImageWriter writer(&file,fmt.codec);
    if(fmt.adjustableQuality())writer.setQuality(fmt.quality);
    if(image.isNull()||!file.open(QIODevice::WriteOnly)||!writer.write(image)||!file.commit())
        return uiText("保存失败，请尝试其他格式或检查磁盘空间和写入权限。","Save failed. Try another format or check disk space and write permissions.");
    return {};
}

class CopyPicker final : public FilePicker {
    QList<CopyFormat> choices;
    QComboBox *types;
    QLineEdit *entry;
    QLabel *note;
    ImageQuality *quality;
    bool fallback=true;

    void syncName(){
        if(types->currentIndex()<0)return;
        const auto fmt=outputFormat();
        setDefaultSuffix(fmt.extensions.first());
        const QString name=entry->text();
        const QFileInfo file(name);
        if(name.isEmpty()||fmt.accepts(file.suffix())||QFileInfo(directory(),name).isDir())return;
        QString base=name;
        for(const auto &other:choices){
            if(other.accepts(file.suffix())){
                base.chop(file.suffix().size()+1);
                break;
            }
        }
        if(!base.endsWith('.'))base+='.';
        entry->setText(base+fmt.extensions.first());
    }
    void formatChanged(){
        if(types->currentIndex()<0)return;
        syncName();
        const auto fmt=outputFormat();
        quality->setVisible(fmt.adjustableQuality());
        layout()->setContentsMargins(34,84,34,fmt.adjustableQuality()?74:34);
        layout()->activate();
        note->setText(fmt.whiteBackground()?uiText("透明区域将填充白色","Transparent areas will be white"):
            fallback&&fmt.codec=="png"?uiText("原格式不支持保存，已选用 PNG","Source format is read-only. Using PNG."):QString());
    }
public:
    CopyPicker(QWidget *owner,const QDir &dir,const QFileInfo &source,const QString &format,
               const QSettings *prefs=nullptr,const QString &stem={},const QString &title={})
        :FilePicker(owner,SaveCopy,title.isEmpty()?uiText("图片另存为","Save image as"):title,dir.absolutePath()),
         quality(new ImageQuality(this)){
        quality->slider->setValue(imageQuality(prefs));
        const auto codec=CopyFormat::canonical(format.isEmpty()?source.suffix().toLatin1():format.toLatin1());
        choices=CopyFormat::available(codec);
        types=findChild<QComboBox*>("fileTypeCombo");
        entry=findChild<QLineEdit*>("fileNameEdit");
        types->setAccessibleName(uiText("图片格式","Image format"));
        note=new QLabel(this);
        note->setStyleSheet("color:#6252c6;background:transparent;");
        note->setFont(lvFont(13));
        note->setGeometry(269,28,width()-345,40);
        note->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        QStringList filters;
        int selected=0;
        for(const auto &fmt:choices){
            if(fmt.codec==codec){selected=filters.size();fallback=false;}
            filters<<fmt.filter();
        }
        setNameFilters(filters);
        selectNameFilter(filters.at(selected));
        const auto fmt=outputFormat();
        const auto ext=fmt.accepts(source.suffix())?source.suffix():fmt.extensions.first();
        selectFile((stem.isEmpty()?source.completeBaseName()+uiText("-副本","-copy"):stem)+"."+ext);
        formatChanged();
        connect(types,&QComboBox::currentIndexChanged,this,[this]{formatChanged();});
    }
    void resizeEvent(QResizeEvent *event)override{
        FilePicker::resizeEvent(event);
        quality->setGeometry(34,height()-68,width()-68,36);
        note->setGeometry(269,28,width()-345,40);
    }
    CopyFormat outputFormat()const{
        auto fmt=choices.at(types->currentIndex());
        fmt.quality=quality->slider->value();
        return fmt;
    }
    void accept()override{
        // Resolve the extension before Qt asks about replacing an existing file.
        syncName();
        QFileDialog::accept();
    }
};
}
