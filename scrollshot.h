#pragma once
#include "design.h"
#include <qt_windows.h>

namespace ui {

// Keep the last full viewport for matching. Replace the overlap at an interior
// seam, so a stationary title bar and footer appear only once in the output.
class VerticalJoin {
    static constexpr int samples=112;
    struct Row {
        quint32 hash=2166136261u;
        bool textured=false;
        QRgb pixels[samples];
    };
    QVector<Row> previous;
    QImage page;
    int used=0,viewHeight=0;
    static QVector<Row> describe(const QImage &frame){
        QVector<Row> rows(frame.height());
        const int margin=qMin(frame.width()/10,qMax(3,frame.width()/32));
        for(int y=0;y<frame.height();++y){
            const auto line=reinterpret_cast<const QRgb*>(frame.constScanLine(y));
            auto &r=rows[y];int lo=255,hi=0;
            for(int i=0;i<samples;++i){
                const auto c=line[margin+(frame.width()-2*margin-1)*i/(samples-1)];
                r.pixels[i]=c;
                const int gray=qGray(c);lo=qMin(lo,gray);hi=qMax(hi,gray);
                r.hash=(r.hash^(c&0x00f8f8f8u))*16777619u;
            }
            r.textured=hi-lo>=15;
        }
        return rows;
    }
    static bool same(const Row &a,const Row &b){
        if(a.hash==b.hash)return true;
        int misses=0;
        for(int i=0;i<samples;++i){
            const QRgb x=a.pixels[i],y=b.pixels[i];
            if(qAbs(qRed(x)-qRed(y))+qAbs(qGreen(x)-qGreen(y))+qAbs(qBlue(x)-qBlue(y))>33&&++misses>2)return false;
        }
        return true;
    }
    bool reserve(int rows){
        if(rows<=page.height())return true;
        const int capacity=qMin(limit(),qMax(rows,page.height()+qMax(128,page.height()/2)));
        QImage larger(page.width(),capacity,QImage::Format_RGB32);
        if(larger.isNull())return false;
        memcpy(larger.bits(),page.constBits(),qsizetype(used)*page.bytesPerLine());
        page=std::move(larger);return true;
    }
public:
    enum Result { Still, Appended, Backwards, Lost, Full };
    explicit VerticalJoin(QImage first){
        page=std::move(first).convertToFormat(QImage::Format_RGB32);
        page.setDevicePixelRatio(1);
        used=viewHeight=page.height();
        if(!page.isNull())previous=describe(page);
    }
    int height()const{return used;}
    int width()const{return page.width();}
    int limit()const{return qMin(30000,192*1024*1024/qMax(1,page.bytesPerLine()));}
    QImage result()const{return page.height()==used?page:page.copy(0,0,width(),used);}
    QImage thumbnail(QSize target)const{
        if(page.isNull())return {};
        QImage active(page.constBits(),width(),used,page.bytesPerLine(),QImage::Format_RGB32);
        return active.scaled(target,Qt::KeepAspectRatio,Qt::FastTransformation).copy();
    }
    Result append(QImage frame){
        if(frame.size()!=QSize(width(),viewHeight)||frame.isNull())return Lost;
        frame=std::move(frame).convertToFormat(QImage::Format_RGB32);
        if(frame.isNull())return Full;
        const auto rows=describe(frame);
        const int h=viewHeight;
        QVector<uchar> changed(h);
        int first=h,last=-1,count=0;
        for(int y=0;y<h;++y)if(!same(previous[y],rows[y])){
            changed[y]=1;first=qMin(first,y);last=y;++count;
        }
        if(count<5)return Still;
        // Vote only with distinctive rows. Flat margins and periodic rules
        // cannot establish how far the document actually moved.
        QHash<quint32,QList<int>> index;
        for(int y=first;y<=last;++y)if(previous[y].textured)index[previous[y].hash].append(y);
        QVector<int> votes(2*h+1);
        const int maxStep=last-first+1-qMax(20,(last-first+1)/7);
        for(int y=first;y<=last;++y){
            if(!rows[y].textured)continue;
            auto it=index.constFind(rows[y].hash);
            if(it==index.constEnd()||it->size()>24)continue;
            for(auto old:*it){
                int d=old-y;
                if(d&&qAbs(d)<=maxStep&&(changed[y]||changed[old]))++votes[h+d];
            }
        }
        // Text antialiasing and hover highlights may change exact row hashes.
        // Recover candidates with a bounded sample of changed, detailed rows.
        if(*std::max_element(votes.cbegin(),votes.cend())<8){
            const int stride=qMax(1,count/65);
            int n=0;
            for(int y=first;y<=last;++y)if(changed[y]&&rows[y].textured&&n++%stride==0){
                for(int old=qMax(first,y-maxStep);old<=qMin(last,y+maxStep);++old)
                    if(old!=y&&previous[old].textured&&same(previous[old],rows[y]))++votes[h+old-y];
            }
        }
        int best=0,bestScore=0,seam=0;
        for(int attempt=0;attempt<12;++attempt){
            auto it=std::max_element(votes.begin(),votes.end());
            if(*it<3)break;
            const int delta=int(it-votes.begin())-h;
            *it=0;
            const int a=first+qMax(0,-delta),b=last-qMax(0,delta);
            int matched=0,compared=0,detail=0,score=0,split=-1,nearest=h;
            for(int y=a;y<=b;++y){
                const int old=y+delta;
                if(!changed[y]&&!changed[old])continue;
                ++compared;
                if(!same(previous[old],rows[y]))continue;
                ++matched;
                if(rows[y].textured)++detail;
                if(qAbs(y-(a+b)/2)<nearest){split=y;nearest=qAbs(y-(a+b)/2);}
            }
            if(detail<5||matched<8||matched*100<compared*80||compared<count/10)continue;
            score=detail*3+matched-2*(compared-matched);
            if(score>bestScore){bestScore=score;best=delta;seam=split;}
        }
        if(!best)return Lost;
        if(best<0)return Backwards;
        if(used+best>limit()||!reserve(used+best))return Full;
        const int dst=used-h+best+seam;
        memcpy(page.scanLine(dst),frame.constScanLine(seam),qsizetype(h-seam)*page.bytesPerLine());
        used+=best;previous=rows;
        return Appended;
    }
};
} // namespace ui

namespace ui {
class ScrollCapture final: public QDialog {
    QTimer timer;
    QPointer<QScreen> display;
    QRect pixels;
    QRect badge,preview;
    QImage miniature;
    bool finishing=false;
    int misses=0;
    QString message=uiText("在框内向下滚动","Scroll in area");
    bool warning=false;
public:
    VerticalJoin join;
    const QRect opening;
#ifdef LIGHTVIEW_CHECKS
    std::function<QImage()> sampleForTest;
#endif
    ScrollCapture(QScreen *s,QRect selection,QRect logical,QImage initial)
        :QDialog(nullptr,Qt::Dialog|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint|Qt::NoDropShadowWindowHint),
         display(s),pixels(selection),join(std::move(initial)),opening(logical){
        setWindowTitle(uiText("滚动截长图","Scrolling capture"));
        setAttribute(Qt::WA_TranslucentBackground);
        setScreen(s);setFixedSize(s->geometry().size());move(s->geometry().topLeft());
        setWindowState(Qt::WindowFullScreen);
        // Leave the real page exposed. Windows routes wheel input through the
        // clear region and neither the border nor the preview enters the crop.
        const auto hole=opening.adjusted(-1,-1,1,1);
        auto outside=QRegion(rect()).subtracted(QRegion(hole));
        if(!outside.isEmpty())setMask(outside);
        int right=width()-opening.right()-1,left=opening.left();
        if(qMax(right,left)>=208){
            int x=right>=left?opening.right()+11:opening.left()-197;
            int h=qMin(380,height()-112);
            int y=qBound(12,opening.top(),height()-h-98);
            badge=QRect(x,y,186,80);
            preview=QRect(x+8,y+87,170,h);
        }else if(qMax(opening.top(),height()-opening.bottom()-1)>=58){
            int y=opening.top()>=58?opening.top()-54:opening.bottom()+9;
            badge=QRect(qBound(6,opening.center().x()-185,width()-376),y,370,44);
        }else if(qMax(left,right)>=105){
            badge=QRect(right>=left?opening.right()+5:opening.left()-101,32,96,82);
        }
        updatePreview();
        timer.setInterval(85);
        connect(&timer,&QTimer::timeout,this,[this]{sample();});
        connect(s,&QObject::destroyed,this,[this]{stop(false);});
        connect(s,&QScreen::geometryChanged,this,[this]{stop(false);});
    }
    void updatePreview(){
        if(!preview.isEmpty()){
            miniature=join.thumbnail(preview.size());
        }
    }
    QImage grabRegion(){
#ifdef LIGHTVIEW_CHECKS
        return sampleForTest?sampleForTest():QImage();
#else
        if(!display)return {};
        // The selection is in native screen pixels. Use the monitor origin
        // directly so fractional DPI never shifts a seam by a pixel.
        MONITORINFO info{};info.cbSize=sizeof(info);
        auto monitor=MonitorFromWindow(reinterpret_cast<HWND>(winId()),MONITOR_DEFAULTTONULL);
        if(!monitor||!GetMonitorInfoW(monitor,&info))return {};
        const auto &r=info.rcMonitor;
        if(!QRect(0,0,r.right-r.left,r.bottom-r.top).contains(pixels))return {};
        HDC desktop=GetDC(nullptr);
        if(!desktop)return {};
        auto target=CreateCompatibleDC(desktop);
        BITMAPINFO spec{};
        auto &b=spec.bmiHeader;b.biSize=sizeof(BITMAPINFOHEADER);
        b.biWidth=pixels.width();b.biHeight=-pixels.height();b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
        void *data=nullptr;
        HBITMAP bmp=CreateDIBSection(desktop,&spec,DIB_RGB_COLORS,&data,nullptr,0);
        QImage result;
        if(target&&bmp&&data){
            auto old=SelectObject(target,bmp);
            if(old&&BitBlt(target,0,0,pixels.width(),pixels.height(),desktop,
                           r.left+pixels.x(),r.top+pixels.y(),SRCCOPY|CAPTUREBLT)){
                GdiFlush();
                result=QImage(static_cast<uchar*>(data),pixels.width(),pixels.height(),QImage::Format_RGB32).copy();
                // Some GDI sources return zero in the unused high byte.
                if(!result.isNull()){
                    auto p=reinterpret_cast<QRgb*>(result.bits());
                    for(qsizetype i=0;i<result.sizeInBytes()/4;++i)p[i]|=0xff000000u;
                }
            }
            if(old)SelectObject(target,old);
        }
        if(bmp)DeleteObject(bmp);
        if(target)DeleteDC(target);
        ReleaseDC(nullptr,desktop);
        return result;
#endif
    }
    void sample(){
        if(!display||finishing)return;
        const auto result=join.append(grabRegion());
        if(result==VerticalJoin::Full){
            message=uiText("已达长度上限","At limit");warning=true;timer.stop();
        }else if(result==VerticalJoin::Appended){
            misses=0;message=uiText("继续向下滚动","Scroll down");warning=false;updatePreview();
        }else if(result==VerticalJoin::Lost||result==VerticalJoin::Backwards){
            if(++misses<3)return;
            message=result==VerticalJoin::Backwards?uiText("请向下滚回接缝","Scroll down"):uiText("未接上，请回滚","Scroll back");warning=true;
        }else{
            misses=0;
            if(!warning)return;
            message=uiText("继续向下滚动","Scroll down");warning=false;
        }
        update();
    }
    void stop(bool last=true){
        if(finishing)return;
        if(last&&timer.isActive())sample();
        finishing=true;timer.stop();accept();
    }
    void reject()override{stop();}
    void showEvent(QShowEvent *e)override{
        QDialog::showEvent(e);
        QTimer::singleShot(0,this,[this]{raise();activateWindow();setFocus();});
        timer.start();
    }
    void keyPressEvent(QKeyEvent *e)override{
        if(e->key()==Qt::Key_Escape||e->key()==Qt::Key_Return||e->key()==Qt::Key_Enter)stop();
        else e->accept();
    }
    bool event(QEvent *ev)override{
        if(ev->type()==QEvent::WindowDeactivate&&isVisible()&&timer.isActive()){
            // Do not continue taking frames after switching to another app.
            stop(false);return true;
        }
        return QDialog::event(ev);
    }
    void mousePressEvent(QMouseEvent *e)override{
        if(badge.contains(e->pos())||e->button()==Qt::RightButton)stop();
    }
    void wheelEvent(QWheelEvent *e)override{
        e->accept();
#ifndef LIGHTVIEW_CHECKS
        // On Windows with inactive-window scrolling disabled the foreground
        // dialog can receive the wheel instead. Route only that wheel message.
        if(!opening.contains(e->position().toPoint())||!e->angleDelta().y())return;
        POINT pt{};
        if(!GetCursorPos(&pt))return;
        const auto dest=WindowFromPoint(pt);
        DWORD process=0;
        if(dest&&GetWindowThreadProcessId(dest,&process)&&process!=GetCurrentProcessId())
            PostMessageW(dest,WM_MOUSEWHEEL,MAKEWPARAM(0,e->angleDelta().y()),MAKELPARAM(pt.x,pt.y));
#endif
    }
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        p.fillRect(rect(),QColor(15,15,30,135));
        p.setCompositionMode(QPainter::CompositionMode_Clear);
        p.fillRect(opening.adjusted(-1,-1,1,1),Qt::transparent);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        p.setPen(QPen(QColor("#ac9bff"),2));
        p.drawRect(opening.adjusted(-2,-2,3,3));
        p.setRenderHint(QPainter::Antialiasing);
        if(badge.isEmpty())return;
        if(!preview.isEmpty()){
            box(p,preview.adjusted(-8,-6,8,8),14,QColor(37,35,55,246));
            p.drawImage(QPoint(preview.center().x()-miniature.width()/2,preview.top()),miniature);
        }
        box(p,badge,14,paper);
        auto size=QString("%1 × %2").arg(join.width()).arg(join.height());
        const auto color=warning?danger:purple;
        if(badge.width()>260){
            label(p,badge.adjusted(14,0,-230,0),message,13,color,600);
            label(p,badge.adjusted(145,0,-97,0),size,13,muted,500,Qt::AlignCenter);
            box(p,badge.adjusted(277,7,-7,-7),10,purple);
            label(p,badge.adjusted(277,7,-7,-7),uiText("Esc  完成","Esc  Done"),13,Qt::white,600,Qt::AlignCenter);
        }else{
            auto line=[&](int y,QString text,QColor c,int px){
                label(p,QRect(badge.x(),badge.y()+y,badge.width(),23),text,px,c,600,Qt::AlignCenter);
            };
            line(5,message,color,badge.width()<120?11:14);
            line(28,badge.width()<120?QString("%1 px").arg(join.height()):size,muted,12);
            box(p,badge.adjusted(9,52,-9,-5),9,purple);
            line(52,uiText("Esc  完成","Esc  Done"),Qt::white,12);
        }
    }
};
} // namespace ui
