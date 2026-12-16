#pragma once
#include "design.h"
namespace ui {
class ResizeGrip:public Button {
    QPoint origin;
    QSize start;
public:
    bool moving=false;
    std::function<void(QSize,bool)> resizeImage;
    ResizeGrip(QWidget *w):Button(w,Grip,"拖动调整图片大小",OnImage,{}){setCursor(Qt::SizeFDiagCursor);}
    void mousePressEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton)return;
        moving=true;origin=e->globalPosition().toPoint();start=parentWidget()->size();setDown(true);
    }
    void drag(QMouseEvent *e,bool finished){
        if(!moving)return;
        const auto diff=e->globalPosition().toPoint()-origin;
        if(finished){moving=false;setDown(false);}
        resizeImage(start+QSize(diff.x(),diff.y()),finished);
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
        setWindowTitle("关于图片");setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(590,597);
        QFileInfo f(path);name=f.fileName();
        scaleText=QString("当前缩放   %1%").arg(QLocale().toString(zoom*100,'f',zoom<.1?1:0));
        auto field=[&](int y,QString value){
            auto e=new QLineEdit(this);e->setGeometry(51,y,484,26);e->setReadOnly(true);
            e->setText(value);e->setCursorPosition(0);e->setFont(lvFont(y==93?15:13,y==93?600:400));
            e->setStyleSheet("QLineEdit{border:0;background:transparent;color:"+QString(y==93?"#25243b":"#68677e")+";selection-background-color:#6353c5;selection-color:white}");
        };
        field(93,name);field(120,QDir::toNativeSeparators(f.absolutePath()));
        button(this,Close,"关闭",Round,{522,30,36,36},[this]{accept();})->setFocus();
        auto time=[](QDateTime dt){return dt.isValid()?dt.toLocalTime().toString("yyyy-MM-dd HH:mm:ss"):QString("—");};
        auto res=[](int d){return qRound(d*.0254);};
        rows={{"像素尺寸",QString("%1 × %2").arg(img.width()).arg(img.height())},
              {"文件格式",type+"   ·   "+f.suffix().toLower()},
              {"文件大小",QLocale::c().formattedDataSize(f.size(),2,QLocale::DataSizeTraditionalFormat)},
              {"文件顺序",QString("%1 / %2").arg(pos+1).arg(count)},
              {"像素深度",QString("%1 位   ·   %2").arg(img.depth()).arg(img.hasAlphaChannel()?"含透明通道":"无透明通道")},
              {"解码 DPI",QString("%1 × %2").arg(res(img.dotsPerMeterX())).arg(res(img.dotsPerMeterY()))},
              {"创建时间",time(f.birthTime())},{"修改时间",time(f.lastModified())}};
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),26);
        box(p,{36,28,40,40},14,lilac);lvIcon(p,Info,{56,48},22,purple);
        label(p,{89,27,340,42},"关于图片",21,ink,600);
        box(p,{354,32,154,32},14,lilac);label(p,{354,32,154,32},scaleText,13,purple,500,Qt::AlignCenter);
        box(p,{35,82,520,212},18,pale);
        p.setPen(QColor("#e2dfef"));p.drawLine(54,154,536,154);
        for(int i=0;i<rows.size();++i){
            int x=54+251*(i%2),y=161+31*(i/2);
            label(p,{x,y,72,29},rows[i].first,13,muted);
            label(p,{x+74,y,166,29},rows[i].second,13,ink,500);
        }
        label(p,{40,305,230,32},"快捷键与操作",16,ink,600);
        const QVector<QPair<QString,QString>> actions={
          {"Ctrl + O","打开图片"},{"←  /  →","上一张 / 下一张"},
          {"滚轮","缩放图片"},{"双击","放大 / 适应窗口"},
          {"0  /  1","适应窗口 / 原始大小"},{"Shift + 拖动","移动已放大的窗口"},
          {"右键图片","关于图片"},{"Ctrl + ,","设置"},
          {"Ctrl + E","编辑图片"},{"Ctrl + Z / Y","撤销 / 重做"},
          {"Ctrl + C / S","复制 / 另存编辑结果"},{"F1  /  Esc","关于软件 / 关闭弹窗"},
          {"Ctrl + P","编辑时钉在桌面"},{"双击选区","复制并结束截图"},
          {"拖动四边","调整看图区域"},{"右下角手柄","等比缩放窗口"}};
        for(int i=0;i<actions.size();++i){
            int x=38+(i%2)*263,y=345+(i/2)*28;
            box(p,{qreal(x),qreal(y),98,25},9,lilac);
            label(p,{x,y,98,25},actions[i].first,12,purple,600,Qt::AlignCenter);
            label(p,{x+109,y,146,25},actions[i].second,13,ink);
        }
    }
};
}
