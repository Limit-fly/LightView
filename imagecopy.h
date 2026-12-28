#pragma once
#include "design.h"

namespace ui {
struct CopyFormat {
    QByteArray codec;
    QStringList extensions;

    bool accepts(const QString &suffix)const{
        return extensions.contains(suffix,Qt::CaseInsensitive);
    }
    bool whiteBackground()const{return codec=="jpeg"||codec=="bmp";}
    QString filter()const{
        QStringList patterns;
        for(const auto &extension:extensions)patterns<<"*."+extension;
        const auto label=codec=="jpeg"?QStringLiteral("JPG / JPEG"):
                         codec=="webp"?QStringLiteral("WebP"):QString::fromLatin1(codec.toUpper());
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

class CopyPicker final : public FilePicker {
    QList<CopyFormat> choices;
    QComboBox *types;
    QLineEdit *entry;
    QLabel *note;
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
        note->setText(fmt.whiteBackground()?uiText("透明区域将填充白色","Transparent areas will be white"):
            fallback&&fmt.codec=="png"?uiText("原格式不支持保存，已选用 PNG","Source format is read-only. Using PNG."):QString());
    }
public:
    CopyPicker(QWidget *owner,const QDir &dir,const QFileInfo &source,const QString &format)
        :FilePicker(owner,SaveCopy,uiText("图片另存为","Save image as"),dir.absolutePath()){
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
        selectFile(source.completeBaseName()+uiText("-副本.","-copy.")+ext);
        formatChanged();
        connect(types,&QComboBox::currentIndexChanged,this,[this]{formatChanged();});
    }
    CopyFormat outputFormat()const{return choices.at(types->currentIndex());}
    void accept()override{
        // Resolve the extension before Qt asks about replacing an existing file.
        syncName();
        QFileDialog::accept();
    }
};
}
