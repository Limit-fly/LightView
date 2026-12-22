#pragma once
#include "design.h"

namespace ui {
// Paint captions in place so they never move controls or intercept clicks.
inline QString captionText(const QString &text,int width){
    const QFontMetrics metrics(lvFont(13,500));
    const int available=width-18;
    if(metrics.horizontalAdvance(text)<=available)return text;
    const auto dot=text.lastIndexOf('.');
    if(dot>0){
        const QString suffix=text.mid(dot);
        const int room=available-metrics.horizontalAdvance(suffix);
        if(room>=metrics.horizontalAdvance(QChar(0x2026)))
            return metrics.elidedText(text.left(dot),Qt::ElideMiddle,room)+suffix;
    }
    return metrics.elidedText(text,Qt::ElideMiddle,available);
}
inline void previewCaption(QPainter &p,const QString &text,QRect area,Qt::Alignment align=Qt::AlignHCenter,const QString &suffix={}){
    const QFontMetrics metrics(lvFont(13,500));
    const auto shown=captionText(text,area.width()-metrics.horizontalAdvance(suffix))+suffix;
    const int w=qMin(area.width(),metrics.horizontalAdvance(shown)+18);
    const int space=area.width()-w;
    const QRect r(area.left()+(align==Qt::AlignRight?space:align==Qt::AlignLeft?0:space/2),area.top(),w,area.height());
    p.save();p.setRenderHint(QPainter::Antialiasing);
    box(p,r,r.height()/2.,QColor(28,27,44,236),QColor(255,255,255,70));
    label(p,r,shown,13,Qt::white,500,Qt::AlignCenter);
    p.restore();
}
// A non-activating companion window keeps the image canvas and its zoom independent.
class Previews final : public QWidget {
    QCache<int,QImage> cache{64};
    QString folder;
    QStringList files;
    QTimer warmup;
    QSet<int> pending;
    const int concurrency=qBound(2,QThread::idealThreadCount()/2,4);
    int generation=0,active=0,direction=1;
    bool warming=false;
    int hovered=-1,pressed=-1;
    qreal remainder=0;
    static QImage decode(const QString &path){
        QImageReader input(path);
        input.setAutoTransform(true);
        const QSize original=input.size(),limit(256,256);
        if(original.isValid()&&(original.width()>256||original.height()>256))
            input.setScaledSize(original.scaled(limit,Qt::KeepAspectRatio).expandedTo({1,1}));
        auto image=input.read();
        if(image.width()>256||image.height()>256)
            image=image.scaled(image.size().scaled(limit,Qt::KeepAspectRatio).expandedTo({1,1}),
                               Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        image.setDevicePixelRatio(1);
        return image;
    }
    void start(int index){
        if(index<0||index>=files.size()||cache.contains(index)||pending.contains(index))return;
        if(!isVisible()&&loadingOriginal&&loadingOriginal(index))return;
        pending.insert(index);++active;
        auto reader=new QFutureWatcher<QImage>(this);
        connect(reader,&QFutureWatcher<QImage>::finished,this,[this,reader,index,epoch=generation]{
            --active;
            if(epoch==generation){
                pending.remove(index);
                if(!cache.contains(index))cache.insert(index,new QImage(reader->result()));
                const int y=index*rowHeight()-offset;
                if(isVisible()&&y<height()&&y+rowHeight()>0){
                    hover(underMouse()?hit(mapFromGlobal(QCursor::pos())):-1);
                    update(0,y,width(),rowHeight());
                }
            }
            reader->deleteLater();
            request();
        });
        QPromise<QImage> result;
        result.start();reader->setFuture(result.future());
        const auto path=QDir(folder).filePath(files[index]);
        QThreadPool::globalInstance()->start([path,result=std::move(result)]()mutable{
            result.addResult(decode(path));result.finish();
        });
    }
    void request(){
        if(files.isEmpty()||active>=concurrency)return;
        if(!isVisible()&&(!warming||!parentWidget()->isVisible()||parentWidget()->isMinimized()))return;
        const int first=offset/rowHeight(),last=qMin(int(files.size())-1,(offset+height()-1)/rowHeight());
        cache.setMaxCost(qMax(64,last-first+12));
        // Recompute from the current viewport on every completion. There is no
        // queue of obsolete work to drain after a fast scroll or folder switch.
        const int leading=direction>0?last:first;
        for(int n=0;n<=last-first&&active<concurrency;++n)
            start(direction>0?first+n:last-n);
        if(!isVisible()||active>=concurrency)return;
        // Keep at least one worker available for newly visible rows.
        const int ahead=qBound(3,last-first+1,8);
        for(int n=1;n<=ahead&&active<concurrency-1;++n)start(leading+direction*n);
        if(active<concurrency-1)start(direction>0?first-1:last+1);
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
        const int next=qBound(0,y,maximum());
        if(next!=offset)direction=next>offset?1:-1;
        offset=next;
        hover(underMouse()?hit(mapFromGlobal(QCursor::pos())):-1);
        request();update();
    }
public:
    static constexpr int panelWidth=132,gap=6;
    int offset=0,selected=-1;
    std::function<void(int)> open;
    std::function<bool(int)> loadingOriginal;
    explicit Previews(QWidget *owner):QWidget(owner,Qt::Tool|Qt::FramelessWindowHint|
            Qt::NoDropShadowWindowHint|Qt::WindowDoesNotAcceptFocus){
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setFocusPolicy(Qt::NoFocus);setMouseTracking(true);
        onLanguageChanged(this,[this]{
            setWindowTitle(uiText("文件夹预览","Folder previews"));setAccessibleName(windowTitle());
        });
        warmup.setSingleShot(true);
        connect(&warmup,&QTimer::timeout,this,[this]{
            if(isVisible()||files.isEmpty()||!parentWidget()->isVisible()||parentWidget()->isMinimized())return;
            resize(panelWidth,parentWidget()->height());
            warming=true;reveal();
        });
    }
    int rowHeight()const{return qMin(height(),qBound(72,height()/2,96));}
    int maximum()const{return qMax(0,int(files.size())*rowHeight()-height());}
    QRect imageRect(int i)const{
        auto thumb=cache.object(i);
        if(!thumb||thumb->isNull())return {};
        const int h=rowHeight();
        const auto sz=thumb->size().scaled(width()-14,h-14,Qt::KeepAspectRatio).expandedTo({1,1});
        return {(width()-sz.width())/2,i*h-offset+(h-sz.height())/2,sz.width(),sz.height()};
    }
    void populate(const QString &dir,const QStringList &names){
        ++generation;pending.clear();cache.clear();pressed=-1;remainder=0;hover(-1);
        if(folder!=dir){offset=0;direction=1;}
        folder=dir;files=names;
    }
    void prepare(){
        if(!isVisible()&&!files.isEmpty())warmup.start(65);
    }
    void seed(int index,const QImage &image){
        if(index>=0&&index<files.size()&&!image.isNull()&&!cache.contains(index)){
            // A bounded two-step reduction avoids both a second disk read and
            // a full-resolution smooth resample on the UI thread.
            auto thumb=image;
            for(int limit:{512,256}){
                if(thumb.width()<=limit&&thumb.height()<=limit)continue;
                auto sz=thumb.size().scaled(limit,limit,Qt::KeepAspectRatio).expandedTo({1,1});
                thumb=thumb.scaled(sz,Qt::IgnoreAspectRatio,limit==512?Qt::FastTransformation:Qt::SmoothTransformation);
            }
            cache.insert(index,new QImage(thumb));
            if(isVisible())update(0,index*rowHeight()-offset,width(),rowHeight());
        }
    }
    void selectImage(int index,const QImage &image){
        selected=index;
        seed(index,image);
        if(isVisible())reveal();
        else {warming=false;prepare();}
    }
    void reveal(){
        const int top=selected*rowHeight();
        if(selected>=0&&top<offset)scrollTo(top);
        else if(selected>=0&&top+rowHeight()>offset+height())scrollTo(top+rowHeight()-height());
        else scrollTo(offset);
    }
    void showEvent(QShowEvent*)override{warmup.stop();warming=false;reveal();}
    void hideEvent(QHideEvent*)override{warming=false;pressed=-1;hover(-1);}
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
