#pragma once
#include "design.h"
namespace ui {
class ResizeGrip:public Button {
    QPoint origin;
    QSize start;
public:
    bool moving=false;
    std::function<void(QSize,QSize,bool)> resizeImage;
    ResizeGrip(QWidget *w):Button(w,Grip,Caption("拖动调整图片大小","Drag to resize"),OnImage,{}){setCursor(Qt::SizeFDiagCursor);}
    void mousePressEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton)return;
        moving=true;origin=e->globalPosition().toPoint();start=parentWidget()->size();setDown(true);
    }
    void drag(QMouseEvent *e,bool finished){
        if(!moving)return;
        const auto diff=e->globalPosition().toPoint()-origin;
        if(finished){moving=false;setDown(false);}
        resizeImage(start,start+QSize(diff.x(),diff.y()),finished);
    }
    void mouseMoveEvent(QMouseEvent *e)override{drag(e,false);}
    void mouseReleaseEvent(QMouseEvent *e)override{if(e->button()==Qt::LeftButton)drag(e,true);}
    void hideEvent(QHideEvent*)override{moving=false;setDown(false);}
};

class ImageInfo:public QDialog {
public:
    QVector<QPair<QString,QString>> rows;
    QString name,scaleText;
    ImageInfo(QWidget *parent,const QString &path,const QImage &img,const QString &type,int pos,int count,double zoom):
        QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint){
        setWindowTitle(uiText("关于图片","Image info"));setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(590,597);
        QFileInfo f(path);name=f.fileName();
        scaleText=QString(uiText("当前缩放   %1%","Zoom   %1%")).arg(QLocale().toString(zoom*100,'f',zoom<.1?1:0));
        auto field=[&](int y,QString value){
            auto e=new QLineEdit(this);e->setGeometry(51,y,484,26);e->setReadOnly(true);
            e->setText(value);e->setCursorPosition(0);e->setFont(lvFont(y==93?15:13,y==93?600:400));
            e->setStyleSheet("QLineEdit{border:0;background:transparent;color:"+QString(y==93?"#25243b":"#68677e")+";selection-background-color:#6353c5;selection-color:white}");
        };
        field(93,name);field(120,QDir::toNativeSeparators(f.absolutePath()));
        button(this,Close,uiText("关闭","Close"),Round,{522,30,36,36},[this]{accept();})->setFocus();
        auto time=[](QDateTime dt){return dt.isValid()?dt.toLocalTime().toString("yyyy-MM-dd HH:mm:ss"):QString("—");};
        auto res=[](int d){return qRound(d*.0254);};
        rows={{uiText("像素尺寸","Pixels"),QString("%1 × %2").arg(img.width()).arg(img.height())},
              {uiText("文件格式","Format"),type+"   ·   "+f.suffix().toLower()},
              {uiText("文件大小","File size"),QLocale::c().formattedDataSize(f.size(),2,QLocale::DataSizeTraditionalFormat)},
              {uiText("文件顺序","Position"),QString("%1 / %2").arg(pos+1).arg(count)},
              {uiText("像素深度","Bit depth"),QString(uiText("%1 位   ·   %2","%1-bit   ·   %2")).arg(img.depth()).arg(img.hasAlphaChannel()?uiText("含透明通道","Alpha"):uiText("无透明通道","Opaque"))},
              {uiText("解码 DPI","DPI"),QString("%1 × %2").arg(res(img.dotsPerMeterX())).arg(res(img.dotsPerMeterY()))},
              {uiText("创建时间","Created"),time(f.birthTime())},{uiText("修改时间","Modified"),time(f.lastModified())}};
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),26);
        box(p,{36,28,40,40},14,lilac);lvIcon(p,Info,{56,48},22,purple);
        label(p,{89,27,340,42},uiText("关于图片","Image info"),21,ink,600);
        box(p,{354,32,154,32},14,lilac);label(p,{354,32,154,32},scaleText,13,purple,500,Qt::AlignCenter);
        box(p,{35,82,520,212},18,pale);
        p.setPen(QColor("#e2dfef"));p.drawLine(54,154,536,154);
        for(int i=0;i<rows.size();++i){
            int x=54+251*(i%2),y=161+31*(i/2);
            label(p,{x,y,72,29},rows[i].first,13,muted);
            label(p,{x+74,y,166,29},rows[i].second,13,ink,500);
        }
        label(p,{40,305,230,32},uiText("快捷键与操作","Shortcuts"),16,ink,600);
        const QVector<QPair<QString,QString>> actions={
          {"Ctrl + O",uiText("打开图片","Open image")},{"←  /  →",uiText("上一张 / 下一张","Previous / next")},
          {uiText("滚轮","Wheel"),uiText("缩放图片","Zoom")},{uiText("双击","Double-click"),uiText("放大 / 适应窗口","Zoom / fit")},
          {"0  /  1",uiText("适应窗口 / 原始大小","Fit / actual size")},{uiText("Shift + 拖动","Shift + drag"),uiText("移动已放大的窗口","Move window")},
          {uiText("右键图片","Right-click"),uiText("关于图片","Image info")},{"Ctrl + ,",uiText("设置","Settings")},
          {"Ctrl + E",uiText("编辑图片","Edit image")},{"Ctrl + Z / Y",uiText("撤销 / 重做","Undo / redo")},
          {"Ctrl + C / S",uiText("复制 / 另存编辑结果","Copy / save as")},{"F1  /  Esc",uiText("关于软件 / 关闭弹窗","About / close dialog")},
          {"Ctrl + P",uiText("编辑时钉在桌面","Pin from editor")},{uiText("双击选区","Double-click"),uiText("复制并结束截图","Copy and finish")},
          {uiText("拖动四边","Drag edges"),uiText("调整看图区域","Resize view")},{uiText("右下角手柄","Corner grip"),uiText("等比缩放窗口","Resize to scale")}};
        for(int i=0;i<actions.size();++i){
            int x=38+(i%2)*263,y=345+(i/2)*28;
            box(p,{qreal(x),qreal(y),98,25},9,lilac);
            label(p,{x,y,98,25},actions[i].first,12,purple,600,Qt::AlignCenter);
            label(p,{x+109,y,146,25},actions[i].second,13,ink);
        }
    }
};
}
