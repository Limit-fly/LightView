#pragma once
#include "design.h"

namespace ui {
// Paint the hint in place so it never moves the controls or intercepts clicks.
inline void previewCaption(QPainter &p,const QString &text,QRect area,bool alignRight=false){
    const QFontMetrics metrics(lvFont(13,500));
    const auto shown=metrics.elidedText(text,Qt::ElideMiddle,area.width()-18);
    const int w=qMin(area.width(),metrics.horizontalAdvance(shown)+18);
    const int space=area.width()-w;
    const QRect r(area.left()+(alignRight?space:space/2),area.top(),w,area.height());
    p.save();p.setRenderHint(QPainter::Antialiasing);
    box(p,r,r.height()/2.,QColor(28,27,44,236),QColor(255,255,255,70));
    label(p,r,shown,13,Qt::white,500,Qt::AlignCenter);
    p.restore();
}
// A non-activating companion window keeps the image canvas and its zoom independent.
class Previews final : public QWidget {
    QFutureWatcher<QImage> reader;
    QCache<int,QImage> cache{64};
    QString folder;
    QStringList files;
    int generation=0,readingGeneration=0,reading=-1;
    int hovered=-1,pressed=-1;
    qreal remainder=0;
    static QImage decode(const QString &path){
        QImageReader input(path);
        input.setAutoTransform(true);
        const QSize original=input.size(),limit(256,256);
        if(original.isValid()&&original.width()>256&&original.height()>256)
            input.setScaledSize(original.scaled(limit,Qt::KeepAspectRatio).expandedTo({1,1}));
        auto image=input.read();
        if(image.width()>256||image.height()>256)
            image=image.scaled(image.size().scaled(limit,Qt::KeepAspectRatio).expandedTo({1,1}),
                               Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        image.setDevicePixelRatio(1);
        return image;
    }
    void request(){
        if(!isVisible()||reading>=0||files.isEmpty())return;
        // Re-evaluate the visible range after every decode instead of queuing
        // hundreds of stale requests when the wheel moves quickly.
        const int first=offset/rowHeight(),last=(offset+height()-1)/rowHeight();
        auto start=[this](int index){
            if(index<0||index>=files.size()||cache.contains(index))return false;
            reading=index;readingGeneration=generation;
            const auto path=QDir(folder).filePath(files[index]);
            QPromise<QImage> result;
            result.start();reader.setFuture(result.future());
            QThreadPool::globalInstance()->start([path,result=std::move(result)]()mutable{
                result.addResult(decode(path));result.finish();
            });
            return true;
        };
        if(selected>=first&&selected<=last&&start(selected))return;
        for(int i=first;i<=last+1;++i)if(start(i))return;
        start(first-1);
    }
    int hit(QPoint pt)const{
        if(!rect().contains(pt))return -1;
        const int i=(offset+pt.y())/rowHeight();
        return imageRect(i).contains(pt)?i:-1;
    }
    void hover(int index){
        if(hovered==index)return;
        hovered=index;setCursor(index<0?Qt::ArrowCursor:Qt::PointingHandCursor);update();
    }
    void scrollTo(int y){
        offset=qBound(0,y,maximum());
        hover(underMouse()?hit(mapFromGlobal(QCursor::pos())):-1);
        request();update();
    }
public:
    static constexpr int panelWidth=132,gap=6;
    int offset=0,selected=-1;
    std::function<void(int)> open;
    explicit Previews(QWidget *owner):QWidget(owner,Qt::Tool|Qt::FramelessWindowHint|
            Qt::NoDropShadowWindowHint|Qt::WindowDoesNotAcceptFocus){
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setFocusPolicy(Qt::NoFocus);setMouseTracking(true);
        onLanguageChanged(this,[this]{
            setWindowTitle(uiText("文件夹预览","Folder previews"));setAccessibleName(windowTitle());
        });
        connect(&reader,&QFutureWatcher<QImage>::finished,this,[this]{
            const int i=std::exchange(reading,-1);
            if(readingGeneration==generation){
                cache.insert(i,new QImage(reader.result()));
                hover(underMouse()?hit(mapFromGlobal(QCursor::pos())):-1);update();
            }
            request();
        });
    }
    int rowHeight()const{return qBound(72,height()/2,96);}
    int maximum()const{return qMax(0,int(files.size())*rowHeight()-height());}
    QRect imageRect(int i)const{
        auto thumb=cache.object(i);
        if(!thumb||thumb->isNull())return {};
        const int h=rowHeight();
        const auto sz=thumb->size().scaled(width()-14,h-14,Qt::KeepAspectRatio).expandedTo({1,1});
        return {(width()-sz.width())/2,i*h-offset+(h-sz.height())/2,sz.width(),sz.height()};
    }
    void populate(const QString &dir,const QStringList &names,int index){
        const bool switched=folder!=dir;
        ++generation;cache.clear();pressed=-1;remainder=0;
        folder=dir;files=names;selected=index;
        if(switched)offset=0;
        reveal();
    }
    void reveal(){
        const int top=selected*rowHeight();
        if(selected>=0&&top<offset)scrollTo(top);
        else if(selected>=0&&top+rowHeight()>offset+height())scrollTo(top+rowHeight()-height());
        else scrollTo(offset);
    }
    void showEvent(QShowEvent*)override{reveal();}
    void hideEvent(QHideEvent*)override{pressed=-1;hover(-1);}
    void resizeEvent(QResizeEvent*)override{reveal();}
    void wheelEvent(QWheelEvent *e)override{
        e->accept();
        const qreal delta=e->pixelDelta().y()?e->pixelDelta().y():e->angleDelta().y()*rowHeight()/120.;
        remainder+=delta;
        const int step=qRound(remainder);
        remainder-=step;pressed=-1;
        scrollTo(offset-step);
    }
    void enterEvent(QEnterEvent *e)override{hover(hit(e->position().toPoint()));}
    void mouseMoveEvent(QMouseEvent *e)override{hover(hit(e->pos()));}
    void leaveEvent(QEvent*)override{hover(-1);}
    void mousePressEvent(QMouseEvent *e)override{
        if(e->button()==Qt::LeftButton)pressed=hit(e->pos());
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton)return;
        int i=std::exchange(pressed,-1);
        if(i>=0&&i!=selected&&i==hit(e->pos())&&open)open(i);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);
        // Alpha 1 keeps wheel input over the gaps on Windows layered windows.
        p.fillRect(rect(),QColor(0,0,0,1));
        p.setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
        for(int i=offset/rowHeight();i<files.size()&&i*rowHeight()<offset+height();++i){
            const QRect r=imageRect(i);
            if(r.isEmpty())continue;
            QPainterPath shape;shape.addRoundedRect(r,7,7);
            p.save();p.setClipPath(shape);p.drawImage(r,*cache.object(i));p.restore();
            if(selected==i||hovered==i){
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(QColor(255,255,255,218),4));
                const QRectF ring=QRectF(r).adjusted(-2,-2,2,2);
                p.drawRoundedRect(ring,9,9);
                p.setPen(QPen(selected==i?purple:QColor("#a798ff"),2));
                p.drawRoundedRect(ring,9,9);
            }
        }
        if(hovered>=0&&hovered<files.size()){
            const int top=qBound(3,imageRect(hovered).bottom()-28,height()-29);
            previewCaption(p,files.at(hovered),QRect(3,top,width()-6,26));
        }
    }
};
}
