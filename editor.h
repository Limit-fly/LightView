#pragma once
#include "design.h"
#include "pin.h"
#include "scrollshot.h"

namespace ui {
class TextEntry:public QDialog {
public:
    QPlainTextEdit *field;
    TextEntry(QWidget *parent,const QString &value):QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint){
        setWindowTitle(uiText("编辑文字","Edit text"));setAttribute(Qt::WA_TranslucentBackground);setFixedSize(456,276);
        field=new QPlainTextEdit(this);field->setGeometry(35,71,386,106);
        field->setPlainText(value);field->setPlaceholderText(uiText("输入标注文字，可换行","Enter text. Press Enter for a new line."));
        field->setFont(lvFont(16));field->setTabChangesFocus(true);
        field->setStyleSheet("QPlainTextEdit{background:#f4f2fc;color:#242339;padding:8px;border:1px solid #bbb3ed;border-radius:13px;selection-background-color:#6353c5;}");
        button(this,None,uiText("取消","Cancel"),Soft,{177,193,108,44},[this]{reject();});
        button(this,Tick,uiText("确定","OK"),Filled,{294,193,127,44},[this]{accept();});
        new QShortcut(QKeySequence("Ctrl+Return"),this,[this]{accept();});
        field->setFocus();field->selectAll();
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),24);
        label(p,{37,25,250,36},uiText("编辑文字","Edit text"),19,ink,600);
        label(p,{245,25,173,36},uiText("Ctrl + Enter 确认","Ctrl + Enter to confirm"),12,muted,400,Qt::AlignRight|Qt::AlignVCenter);
    }
};
class ArrowChoice:public QAbstractButton{
public:
    ArrowKind style;
    ArrowChoice(QWidget *w,ArrowKind kind,QString name):QAbstractButton(w),style(kind){
        setText(name);setAccessibleName(name);setCheckable(true);setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);setAttribute(Qt::WA_Hover);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        auto c=isChecked()?purple:ink;
        box(p,rect(),9,isChecked()?lilac:underMouse()?pale:QColor(Qt::transparent));
        drawArrow(p,{11,12},{width()-11.,12},2.4,c,style);
        label(p,{0,20,width(),21},text(),12,c,500,Qt::AlignCenter);
    }
};
class EditCanvas:public QWidget {
public:
    QImage original,preview;
    QRect area;
    QRect initialArea,before;
    bool desktop=false,picking=false,stitched=false;
    enum Edge{West=1,East=2,North=4,South=8,Slide=16,Start=32};
    int adjusting=0;
    QPoint down;
    std::function<void()> cancel,completeSelection;
    QTimer textDelay;
    QPointF textPoint,clickPoint;
    int beforeClick=-1;
    bool hasSelection()const{return desktop||area!=original.rect();}
    QVector<Mark> history;
    int used=0,saved=0;
    QColor color=QColor("#ef4444");
    int stroke=3,letter=24;
    int markerWidth=16,blockSize=12,badgeSize=30,selected=-1;
    QColor markerColor=QColor("#ffd232");
    QPointF anchor;
    int &weight(){
        if(tool==TypeTool)return letter;
        if(tool==Highlight)return markerWidth;
        if(tool==Pixelate)return blockSize;
        if(tool==NumberMark)return badgeSize;
        return stroke;
    }
    QColor &inkColor(){return tool==Highlight?markerColor:color;}
    std::function<void()> starting;
    Glyph tool=Pencil;
    ArrowKind arrow=ArrowKind::Single;
    Mark draft;
    bool tracking=false;
    std::function<void()> changed;
    EditCanvas(QWidget *parent,const QImage &img):QWidget(parent),original(img),area(img.rect()),initialArea(img.rect()){
        setCursor(Qt::CrossCursor);setMouseTracking(true);
        textDelay.setSingleShot(true);
        textDelay.setTimerType(Qt::PreciseTimer);
        connect(&textDelay,&QTimer::timeout,this,[this]{
            if(isVisible() && tool==TypeTool && !adjusting && !tracking &&
               QApplication::activeModalWidget()==window())textAt(textPoint);
        });
    }
    double ratio()const{
        if(stitched)return qMin((width()-44)/double(original.width()),(height()-132)/double(original.height()));
        int inset=desktop?0:28;
        return qMin((width()-inset)/double(original.width()),(height()-inset)/double(original.height()));
    }
    QRectF fullRect()const{
        auto sz=QSizeF(original.size())*ratio();
        return QRectF(QPointF((width()-sz.width())/2.,(height()-sz.height())/2.-(stitched?14:0)),sz);
    }
    QRectF target()const{
        return {fullRect().topLeft()+QPointF(area.topLeft())*ratio(),QSizeF(area.size())*ratio()};
    }
    QPoint pixel(QPointF pos)const{
        QPoint q=((pos-fullRect().topLeft())/ratio()).toPoint();
        return {qBound(0,q.x(),original.width()),qBound(0,q.y(),original.height())};
    }
    int edgeAt(QPointF pos)const{
        if(picking||!hasSelection())return 0;
        auto r=target();
        if(!r.adjusted(-6,-6,6,6).contains(pos))return 0;
        const double slop=tool==SelectMark||!r.contains(pos)?6.:4.;
        auto dx=qMin(slop,r.width()*.28),dy=qMin(slop,r.height()*.28);
        int h=qAbs(pos.x()-r.left())<=dx?West:qAbs(pos.x()-r.right())<=dx?East:0;
        int v=qAbs(pos.y()-r.top())<=dy?North:qAbs(pos.y()-r.bottom())<=dy?South:0;
        return h|v;
    }
    void cursorAt(QPointF pos){
        auto edge=adjusting?adjusting:edgeAt(pos);
        if(edge==(West|North)||edge==(East|South))setCursor(Qt::SizeFDiagCursor);
        else if(edge==(East|North)||edge==(West|South))setCursor(Qt::SizeBDiagCursor);
        else if(edge&(East|West))setCursor(Qt::SizeHorCursor);
        else if(edge&(North|South))setCursor(Qt::SizeVerCursor);
        else if(picking||!target().contains(pos))setCursor(Qt::CrossCursor);
        else setCursor(tool==SelectMark?Qt::SizeAllCursor:tool==TypeTool?Qt::IBeamCursor:Qt::CrossCursor);
    }
    void reshape(QPointF pos){
        const auto q=pixel(pos);
        const int W=original.width(),H=original.height();
        if(adjusting==Start){
            int x=qMin(q.x(),down.x()),y=qMin(q.y(),down.y());
            area=QRect(x,y,qAbs(q.x()-down.x()),qAbs(q.y()-down.y()));
        }else if(adjusting==Slide){
            auto to=before.topLeft()+q-down;
            area.moveTo(qBound(0,to.x(),W-before.width()),qBound(0,to.y(),H-before.height()));
        }else{
            int x=before.x(),y=before.y(),r=x+before.width(),b=y+before.height();
            auto delta=q-down;
            if(adjusting&West)x=qBound(0,x+delta.x(),r-2);
            if(adjusting&East)r=qBound(x+2,r+delta.x(),W);
            if(adjusting&North)y=qBound(0,y+delta.y(),b-2);
            if(adjusting&South)b=qBound(y+2,b+delta.y(),H);
            area=QRect(x,y,r-x,b-y);
        }
        update();if(changed)changed();
    }
    void endReshape(bool keep){
        bool initial=picking;
        adjusting=0;
        if(!keep||area.width()<2||area.height()<2)area=before;
        else if(initial){
            initialArea=area;picking=false;
        }else if(area!=before){
            Mark m;m.type=Snip;m.crop=area;commit(m);return;
        }
        update();if(changed)changed();
    }
    QPointF imagePoint(QPointF pt)const{
        QPointF q=(pt-target().topLeft())/ratio();
        return QPointF(area.topLeft())+QPointF(qBound(0.,q.x(),double(area.width())),qBound(0.,q.y(),double(area.height())));
    }
    void prepare(){
        auto sz=(fullRect().size()*devicePixelRatioF()).toSize().expandedTo({1,1});
        if(sz.width()<original.width()){
            preview=original.scaled(sz,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        }else preview={};
    }
    void resizeEvent(QResizeEvent*)override{if(width()>28&&height()>28)prepare();}
    void sync(){
        QRect current=initialArea;
        for(int i=used-1;i>=0;--i)if(history[i].type==Snip){current=history[i].crop;break;}
        area=current;
        tracking=false;selected=-1;update();if(changed)changed();
    }
    void commit(Mark m){
        if(used<history.size()){
            if(saved>used)saved=-1;
            history.resize(used);
        }
        history.append(std::move(m));++used;sync();
    }
    void undo(){if(!adjusting&&!tracking&&used>0){--used;sync();}}
    void redo(){if(!adjusting&&!tracking&&used<history.size()){++used;sync();}}
    void removeSelected(){
        if(selected<0||selected>=used||tracking)return;
        Mark m;m.type=None;m.replaces=selected;commit(m);
    }
    int pick(QPointF at)const{
        auto hidden=replaced();
        for(int i=used-1;i>=0;--i){
            const auto &m=history[i];
            if(hidden.contains(i)||m.type==None||m.type==Snip)continue;
            if(m.hit(at,4/ratio()))return i;
        }
        return -1;
    }
    void mosaic(Mark &m){
        auto r=m.bounds().toAlignedRect().intersected(original.rect());
        if(r.isEmpty())return;
        m.points={QPointF(r.topLeft()),QPointF(r.bottomRight()+QPoint(1,1))};
        auto patch=original.copy(r).convertToFormat(QImage::Format_ARGB32_Premultiplied);
        {
            QPainter layer(&patch);
            layer.translate(-r.topLeft());
            paintMarks(layer,false,m.replaces);
        }
        m.tiles=patch.scaled(qMax(1,r.width()/m.size),qMax(1,r.height()/m.size),
                             Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
    }
    QSet<int> replaced()const{
        QSet<int> hidden;
        for(int i=0;i<used;++i)if(history[i].replaces>=0)hidden.insert(history[i].replaces);
        return hidden;
    }
    void paintMarks(QPainter &p,bool live,int skip=-1)const{
        p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::TextAntialiasing);
        auto hidden=replaced();
        for(int i=0;i<used;++i)if(i!=skip&&!hidden.contains(i)&&!(live&&tracking&&i==draft.replaces))history[i].paint(p);
        if(live&&tracking)draft.paint(p);
    }
    QImage result()const{
        QImage out=original.copy(area);
        if(out.isNull())return {};
        if(std::any_of(history.cbegin(),history.cbegin()+used,[](const Mark &m){return m.type!=Snip;})){
            out=out.convertToFormat(QImage::Format_ARGB32_Premultiplied);
            QPainter p(&out);p.translate(-area.topLeft());paintMarks(p,false);
        }
        return out;
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        auto to=target();p.save();p.setClipRect(fullRect());
        if(original.hasAlphaChannel()){
            p.fillRect(fullRect(),Qt::white);
            for(int y=0;y<height();y+=12)for(int x=(y/12%2)*12;x<width();x+=24)p.fillRect(x,y,12,12,QColor("#e2e1ed"));
        }
        auto render=[&](QPainter &layer){
            layer.setRenderHint(QPainter::SmoothPixmapTransform);
            layer.drawImage(fullRect(),preview.isNull()?original:preview);
            layer.translate(fullRect().topLeft());layer.scale(ratio(),ratio());
            paintMarks(layer,true);
        };
        // A mosaic replaces pixels including alpha. Keep the checkerboard out of that layer.
        if(original.hasAlphaChannel()&&std::any_of(history.cbegin(),history.cbegin()+used,
            [](const Mark &m){return m.type==Pixelate;})){
            QImage image(size()*devicePixelRatioF(),QImage::Format_ARGB32_Premultiplied);
            image.setDevicePixelRatio(devicePixelRatioF());image.fill(Qt::transparent);
            {QPainter layer(&image);render(layer);}
            p.drawImage(0,0,image);
        }else render(p);
        p.restore();
        if(hasSelection()){
            QPainterPath shade;shade.addRect(fullRect());
            if(!picking||adjusting)shade.addRect(to);
            p.fillPath(shade,QColor(10,12,28,124));
            const QString sizeText=picking&&!adjusting?QString(uiText("拖动框选截图区域    ·    Esc 取消","Drag to select    ·    Esc to cancel")):
                QString(stitched?uiText("长图    %1 × %2    ·    双击复制","Long capture   %1 × %2   ·   Double-click to copy"):"%1 × %2").arg(area.width()).arg(area.height());
            int w=QFontMetrics(lvFont(13,600)).horizontalAdvance(sizeText)+26;
            int y=picking&&!adjusting?32:qRound(to.top())-38;
            if(y<3)y=to.bottom()+98<height()?qRound(to.bottom()+66):qRound(to.top()+9);
            QRect note(picking&&!adjusting?(width()-w)/2:qBound(3,qRound(to.left()),width()-w-3),
                       qBound(3,y,height()-32),w,28);
            if(desktop||adjusting){
                box(p,note,9,QColor(28,27,44,236));label(p,note,sizeText,13,Qt::white,600,Qt::AlignCenter);
            }
            if(picking&&!adjusting)return;
        }
        p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor("#9689ff"),1.5));
        p.drawRect(to.adjusted(-1,-1,1,1));
        if(hasSelection()&&!adjusting){
            for(auto point:{to.topLeft(),to.topRight(),to.bottomLeft(),to.bottomRight(),
                 QPointF(to.center().x(),to.top()),QPointF(to.center().x(),to.bottom()),
                 QPointF(to.left(),to.center().y()),QPointF(to.right(),to.center().y())}){
                box(p,QRectF(point-QPointF(4,4),QSizeF(8,8)),2,Qt::white,purple);
            }
        }
        if(selected>=0&&tool==SelectMark){
            auto b=(tracking?draft:history[selected]).bounds();
            QRectF frame(to.topLeft()+(b.topLeft()-area.topLeft())*ratio(),b.size()*ratio());
            frame.adjust(-4,-4,4,4);
            p.setPen(QPen(Qt::white,2));p.drawRect(frame);
            p.setPen(QPen(purple,1,Qt::DashLine));p.drawRect(frame);
        }
        if(tracking&&tool==Snip){
            auto r=QRectF(draft.points.first(),draft.points.last()).normalized();
            QRectF sel(to.topLeft()+(r.topLeft()-area.topLeft())*ratio(),r.size()*ratio());
            QPainterPath shade;shade.addRect(to);shade.addRect(sel);
            p.fillPath(shade,QColor(24,21,43,130));
            p.setPen(QPen(Qt::white,2));p.setBrush(Qt::NoBrush);p.drawRect(sel);
            p.setPen(QPen(purple,1,Qt::DashLine));p.drawRect(sel);
            int x=qBound(2,int(sel.left()),width()-135),y=qMax(2,int(sel.top())-35);
            box(p,QRect(x,y,130,30),12,ink);
            label(p,{x,y,130,30},QString("%1 × %2").arg(r.toAlignedRect().width()).arg(r.toAlignedRect().height()),13,Qt::white,600,Qt::AlignCenter);
        }
    }
    void textAt(QPointF at){
        auto hidden=replaced();
        Mark m;m.type=TypeTool;m.size=letter;m.color=color;m.points<<at;
        for(int i=used-1;i>=0;--i){
            const auto &old=history[i];
            if(old.type==TypeTool&&!hidden.contains(i)&&old.textArea().contains(at)){
                m=old;m.replaces=i;break;
            }
        }
        TextEntry d(this,m.text);constrain(&d,mapToGlobal((target().topLeft()+(at-area.topLeft())*ratio()).toPoint())+QPoint(5,10),screen());
        if(d.exec()!=QDialog::Accepted)return;
        auto value=d.field->toPlainText();
        if(value==m.text||(m.replaces<0&&value.trimmed().isEmpty()))return;
        m.text=value;
        auto sz=m.textArea().size();
        auto &q=m.points.first();
        q.setX(qMax(double(area.x()),qMin(q.x(),area.right()+1.-sz.width())));
        q.setY(qMax(double(area.y()),qMin(q.y(),area.bottom()+1.-sz.height())));
        commit(m);
    }
    void mouseDoubleClickEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton || picking || !hasSelection() ||
           !target().contains(e->position()) || !completeSelection){
            QWidget::mouseDoubleClickEvent(e);return;
        }
        textDelay.stop();
        // Qt delivers a complete single click first. Discard its dot or number,
        // but keep strokes made by dragging and all earlier annotations.
        if(beforeClick>=0 && used==beforeClick+1)undo();
        beforeClick=-1;
        completeSelection();
    }
    void mousePressEvent(QMouseEvent *e)override{
        textDelay.stop();
        clickPoint=e->position();
        beforeClick=hasSelection()&&!picking&&target().contains(clickPoint)?used:-1;
        if(starting)starting();
        if(e->button()==Qt::RightButton&&desktop){if(cancel)cancel();return;}
        if(e->button()!=Qt::LeftButton)return;
        int edge=edgeAt(e->position());
        if(picking||edge||(desktop&&tool==SelectMark&&target().contains(e->position())&&pick(imagePoint(e->position()))<0)){
            adjusting=picking?Start:edge?edge:Slide;before=area;down=pixel(e->position());
            selected=-1;reshape(e->position());return;
        }
        if(e->button()!=Qt::LeftButton||!target().contains(e->position()))return;
        auto at=imagePoint(e->position());
        if(tool==TypeTool){
            if(hasSelection()){
                textPoint=at;
                textDelay.start(QApplication::doubleClickInterval()+10);
            }else textAt(at);
            return;
        }
        if(tool==SelectMark){
            selected=pick(at);update();if(changed)changed();
            if(selected>=0){
                draft=history[selected];draft.replaces=selected;tracking=true;anchor=at;
            }
            return;
        }
        draft=Mark{};draft.type=tool;draft.color=inkColor();draft.size=weight();draft.arrow=arrow;
        if(tool==NumberMark){
            int n=0;auto hidden=replaced();
            for(int i=0;i<used;++i)if(!hidden.contains(i)&&history[i].type==NumberMark)n=qMax(n,history[i].text.toInt());
            draft.text=QString::number(n+1);draft.points<<at;commit(draft);return;
        }
        draft.points<<at;tracking=true;update();
    }
    void trace(QMouseEvent *e){
        if(!tracking)return;
        auto b=imagePoint(e->position()),a=draft.points.first();
        if(tool==SelectMark){
            const auto &src=history[selected];
            QRectF bounds=src.bounds();auto shift=b-anchor;
            auto clamp=[](double d,double lo,double hi){return lo<=hi?qBound(lo,d,hi):0.;};
            shift.setX(clamp(shift.x(),area.left()-bounds.left(),area.right()+1-bounds.right()));
            shift.setY(clamp(shift.y(),area.top()-bounds.top(),area.bottom()+1-bounds.bottom()));
            draft.points=src.points.translated(shift);
            if(draft.type==Pixelate)draft.tiles=QImage();
        }else if(tool==Pencil||tool==Highlight){
            if(draft.points.last()!=b)draft.points<<b;
        }else{
            if((tool==Oval||tool==BoxTool)&&e->modifiers().testFlag(Qt::ShiftModifier)){
                double d=qMin(qAbs(b.x()-a.x()),qAbs(b.y()-a.y()));
                b=a+QPointF(b.x()<a.x()?-d:d,b.y()<a.y()?-d:d);
            }
            if((tool==LineMark||tool==PointerTool)&&e->modifiers().testFlag(Qt::ShiftModifier)){
                QLineF seg(a,b);seg.setAngle(45*qRound(seg.angle()/45));b=seg.p2();
            }
            draft.points={a,b};
        }
        update();
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if((e->position()-clickPoint).manhattanLength()>=QApplication::startDragDistance())beforeClick=-1;
        if(adjusting)reshape(e->position());
        else if(tracking)trace(e);
        else cursorAt(e->position());
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if((e->position()-clickPoint).manhattanLength()>=QApplication::startDragDistance())beforeClick=-1;
        if(adjusting&&e->button()==Qt::LeftButton){reshape(e->position());endReshape(true);cursorAt(e->position());return;}
        if(!tracking||e->button()!=Qt::LeftButton)return;
        trace(e);tracking=false;update();
        if(tool==SelectMark){
            if(QLineF(draft.points.first(),history[selected].points.first()).length()*ratio()<1)return;
            if(draft.type==Pixelate)mosaic(draft);
            commit(draft);selected=used-1;update();if(changed)changed();return;
        }else if(tool==Pixelate){
            if(draft.bounds().width()<2||draft.bounds().height()<2)return;
            mosaic(draft);
        }else if(tool==Snip){
            draft.crop=QRectF(draft.points.first(),draft.points.last()).normalized().toAlignedRect().intersected(area);
            if(draft.crop.width()<2||draft.crop.height()<2||draft.crop==area)return;
        }else if(tool!=Pencil&&draft.points.first()==draft.points.last())return;
        commit(draft);
    }
};


class Swatch:public QAbstractButton {
public:
    QColor value;
    Swatch(QWidget *w,QColor c):QAbstractButton(w),value(c){
        setCheckable(true);setCursor(Qt::PointingHandCursor);setAccessibleName(c.name());
        setAttribute(Qt::WA_Hover);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const auto mid=QRectF(rect()).center();p.translate(mid);
        if(isChecked()||underMouse()||hasFocus()){
            p.setBrush(Qt::NoBrush);p.setPen(QPen(isChecked()?purple:QColor("#c5bfeb"),1.6));p.drawEllipse(QPointF(),12.,12.);
        }
        p.setBrush(value);p.setPen(value.lightness()>232?QPen(QColor("#bab7cb")):QPen(Qt::NoPen));p.drawEllipse(QPointF(),9.,9.);
        if(isChecked())lvIcon(p,Tick,{0,0},14,value.lightness()>172?ink:QColor(Qt::white));
    }
};
class DiscardDialog:public QDialog{
public:
    DiscardDialog(QWidget *parent):QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint){
        setWindowTitle(uiText("退出编辑","Close editor"));setFixedSize(424,212);setAttribute(Qt::WA_TranslucentBackground);
        button(this,None,uiText("继续编辑","Keep editing"),Soft,{34,126,120,46},[this]{reject();});
        button(this,None,uiText("不保存","Discard"),Soft,{162,126,99,46},[this]{done(2);});
        button(this,None,uiText("另存为","Save as"),Filled,{269,126,121,46},[this]{accept();});
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),24);
        label(p,{37,31,335,38},uiText("要保存编辑结果吗？","Save your edits?"),20,ink,600);
        label(p,{37,72,350,30},uiText("未保存的修改会丢失，原图片不受影响。","Unsaved edits will be lost. The original stays intact."),14,muted);
    }
};

class FloatingStrip:public QWidget {
public:
    bool handle;
    QList<int> lines;
    QPoint offset;
    bool dragging=false;
    std::function<void()> moved;
    FloatingStrip(QWidget *w,bool canDrag):QWidget(w),handle(canDrag){setMouseTracking(true);}
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),handle?14:16);
        if(handle){
            p.setPen(Qt::NoPen);p.setBrush(QColor("#a39fb6"));
            for(int x:{20,24})for(int y:{24,29,34})p.drawEllipse(QPointF(x,y),1.2,1.2);
            p.setPen(QColor("#dbd9e7"));
            for(int x:lines)p.drawLine(x,20,x,39);
        }
    }
    void mousePressEvent(QMouseEvent *e)override{
        if(handle&&e->button()==Qt::LeftButton){
            offset=e->globalPosition().toPoint()-pos();dragging=true;setCursor(Qt::ClosedHandCursor);
        }
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!handle)return;
        if(!dragging){setCursor(Qt::OpenHandCursor);return;}
        auto pt=e->globalPosition().toPoint()-offset;
        move(qBound(0,pt.x(),parentWidget()->width()-width()),qBound(0,pt.y(),parentWidget()->height()-height()));
        if(moved)moved();
    }
    void mouseReleaseEvent(QMouseEvent*)override{dragging=false;setCursor(Qt::OpenHandCursor);}
};

class TinyHint:public QWidget{
public:
    QString text;
    TinyHint(QWidget *w):QWidget(w){setAttribute(Qt::WA_TransparentForMouseEvents);hide();}
    void showAt(QWidget *source,QString s){
        text=s;resize(QFontMetrics(lvFont(12)).horizontalAdvance(text)+21,28);
        auto pt=source->mapTo(parentWidget(),QPoint(source->width()/2,0));
        move(qBound(0,pt.x()-width()/2,parentWidget()->width()-width()),pt.y()>40?pt.y()-39:pt.y()+source->height()+9);
        show();raise();update();
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        box(p,rect(),9,QColor(29,29,43,240));label(p,rect(),text,12,Qt::white,500,Qt::AlignCenter);
    }
};

class Editor:public QDialog {
public:
    const QString path;
    DesktopPin *editingPin;
    QSettings *prefs;
    EditCanvas *canvas;
    FloatingStrip *bar,*panel;
    Button *back,*forward,*paletteKey,*erase,*pinBtn,*finish;
    Button *longBtn=nullptr;
    QButtonGroup tools,colors,arrowChoices;
    QSlider *slider;
    QLabel *amount;
    TinyHint *tip;
    QTimer noticeTimer,tipTimer;
    QString notice;
    QHash<QObject*,QString> hints;
    bool error=false,parked=false;
    QRect lastArea;
    Button *hovered=nullptr;
    Editor(QWidget *parent,QString file,const QImage &img,QScreen *monitor=nullptr,QSettings *config=nullptr):
        QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint),path(file),
        editingPin(dynamic_cast<DesktopPin*>(parent)),prefs(config){
        setWindowTitle(uiText("编辑图片","Edit image"));setAttribute(Qt::WA_TranslucentBackground);
        canvas=new EditCanvas(this,img);
        if(editingPin){
            setWindowTitle(uiText("再次编辑贴图","Edit pin"));setWindowFlag(Qt::WindowStaysOnTopHint);
            canvas->history=editingPin->marks;
            canvas->saved=canvas->used=canvas->history.size();
            canvas->tool=SelectMark;
        }
        if(monitor){
            setWindowTitle(uiText("屏幕截图","Screen capture"));
            setWindowFlag(Qt::WindowStaysOnTopHint);
            setScreen(monitor);
            setFixedSize(monitor->geometry().size());move(monitor->geometry().topLeft());
            canvas->desktop=true;canvas->picking=true;canvas->tool=SelectMark;
            canvas->setGeometry(rect());
        }else{
        auto space=parent->screen()->availableGeometry();
        setFixedSize(space.size()-QSize(8,8));
        // Keep the editing surface close to the size and position of the viewer.
        auto bounds=parent->size().expandedTo({680,460}).boundedTo({width()-50,height()-120});
        auto center=parent->geometry().center()-space.topLeft()-QPoint(4,4);
        auto size=img.size().scaled(bounds,Qt::KeepAspectRatio);
        int x=qBound(25,center.x()-size.width()/2,width()-size.width()-25);
        int y=qBound(41,center.y()-size.height()/2,height()-size.height()-76);
        canvas->setGeometry(x-14,y-14,size.width()+28,size.height()+28);
        }
        auto px=[&](int n){return qMax(1,qRound(n/canvas->ratio()));};
        canvas->stroke=px(3);canvas->letter=qMax(8,px(22));canvas->markerWidth=px(16);
        canvas->badgeSize=qMax(10,px(27));canvas->blockSize=qMax(3,px(12));
        canvas->changed=[this]{notice.clear();updateTools();};
        canvas->cancel=[this]{reject();};
        canvas->completeSelection=[this]{complete();};
        canvas->starting=[this]{dismissPanel();hideHint();};
        bar=new FloatingStrip(this,true);panel=new FloatingStrip(this,false);tip=new TinyHint(this);
        panel->hide();bar->moved=[this]{parked=true;placePanel();hideHint();};
        tipTimer.setSingleShot(true);tipTimer.setInterval(300);
        connect(&tipTimer,&QTimer::timeout,this,[this]{if(hovered&&hovered->underMouse())tip->showAt(hovered,hints.value(hovered));});
        int cur=31;
        int pitch=qBound(18,(width()-80)/(monitor?21:20),monitor?23:24);
        auto action=[&](Glyph g,QString title,QString help,std::function<void()> fn,int add=0){
            auto b=button(bar,g,title,ToolChip,{cur,15,pitch+add,29},[this,fn]{hideHint();fn();});
            b->setFocusPolicy(Qt::NoFocus);
            hints.insert(b,help);b->installEventFilter(this);
            cur+=pitch+add;return b;
        };
        auto divide=[&]{bar->lines<<cur+4;cur+=9;};
        auto tool=[&](Glyph g,QString title,QString key,QString extra={}){
            auto b=action(g,title,title+"   "+key+extra,[this,g]{chooseTool(g);});
            b->setCheckable(true);tools.addButton(b,int(g));b->setChecked(g==canvas->tool);
            new QShortcut(QKeySequence(key),this,[b]{b->click();});
        };
        tool(SelectMark,uiText("移动标注","Move"),"V",uiText("   ·   Delete 删除","   ·   Delete to remove"));tool(Snip,uiText("截图","Crop"),"C");
        if(monitor){
            longBtn=action(LongShot,uiText("截长图","Scrolling capture"),uiText("截长图   J   ·   向下滚动，Esc 完成","Scrolling capture   J   ·   Scroll down, Esc to finish"),[this]{scrollCapture();});
            new QShortcut(QKeySequence("J"),this,[this]{longBtn->click();});
        }
        divide();
        tool(BoxTool,uiText("矩形","Rectangle"),"R",uiText("   ·   Shift 正方形","   ·   Shift for square"));tool(Oval,uiText("圆形","Ellipse"),"O",uiText("   ·   Shift 正圆","   ·   Shift for circle"));
        tool(PointerTool,uiText("箭头","Arrow"),"A",uiText("   ·   Shift 对齐","   ·   Shift to snap"));tool(LineMark,uiText("直线","Line"),"L",uiText("   ·   Shift 对齐","   ·   Shift to snap"));
        tool(Pencil,uiText("画笔","Pen"),"P");tool(Highlight,uiText("荧光笔","Highlighter"),"H");
        tool(TypeTool,uiText("文本","Text"),"T");tool(NumberMark,uiText("连续编号","Number"),"N");tool(Pixelate,uiText("马赛克","Pixelate"),"M");
        paletteKey=action(PaletteDot,uiText("样式","Style"),uiText("颜色与大小   S","Color and size   S"),[this]{togglePanel();},6);
        divide();
        back=action(BackStep,uiText("撤销","Undo"),uiText("撤销   Ctrl + Z","Undo   Ctrl + Z"),[this]{dismissPanel();canvas->undo();});
        forward=action(ForwardStep,uiText("重做","Redo"),uiText("重做   Ctrl + Y","Redo   Ctrl + Y"),[this]{dismissPanel();canvas->redo();});
        erase=action(RemoveMark,uiText("删除","Delete"),uiText("删除选中标注   Delete","Remove selected mark   Delete"),[this]{canvas->removeSelected();});
        divide();
        pinBtn=action(Pin,editingPin?uiText("更新贴图","Update pin"):uiText("钉在桌面","Pin to desktop"),editingPin?uiText("更新贴图   Ctrl + P","Update pin   Ctrl + P"):uiText("钉在桌面   Ctrl + P","Pin to desktop   Ctrl + P"),[this]{pinSelection();});
        action(Duplicate,uiText("复制","Copy"),uiText("复制并继续编辑   Ctrl + C","Copy and keep editing   Ctrl + C"),[this]{dismissPanel();copy();});
        action(Export,uiText("另存为","Save as"),uiText("另存为 PNG   Ctrl + S","Save as PNG   Ctrl + S"),[this]{dismissPanel();save();});
        action(Close,uiText("退出","Quit"),uiText("退出编辑   Esc","Close editor   Esc"),[this]{dismissPanel();reject();});
        finish=action(Tick,editingPin?uiText("应用修改","Apply changes"):uiText("完成","Done"),editingPin?uiText("应用到原贴图   Enter","Apply to pin   Enter"):uiText("复制并完成   Enter","Copy and finish   Enter"),[this]{complete();});
        bar->setFixedSize(cur+16,60);
        const QStringList shades={"#20212b","#ffffff","#ef4444","#f68625","#ffd232","#22ac70","#1681ff","#6747d6","#e64798"};
        for(int i=0;i<shades.size();++i){
            auto swatch=new Swatch(panel,QColor(shades[i]));
            colors.addButton(swatch);swatch->setGeometry(21+i*28,17,27,30);
            swatch->setFocusPolicy(Qt::NoFocus);
            connect(swatch,&QAbstractButton::clicked,this,[this,swatch]{
                canvas->inkColor()=swatch->value;updateTools();
            });
        }
        for(int i=0;i<3;++i){
            auto b=new ArrowChoice(panel,ArrowKind(i),QStringList{uiText("单向","Single"),uiText("双向","Double"),uiText("细尾粗头","Tapered")}.at(i));
            b->setGeometry(22+85*i,80,80,43);arrowChoices.addButton(b,i);b->setChecked(i==0);
            connect(b,&QAbstractButton::clicked,this,[this,i]{canvas->arrow=ArrowKind(i);});
        }
        amount=new QLabel(panel);amount->setFont(lvFont(12,500));amount->setStyleSheet("color:#53469d");
        slider=new QSlider(Qt::Horizontal,panel);slider->setFocusPolicy(Qt::NoFocus);
        slider->setAccessibleName(uiText("调整大小","Resize"));slider->setCursor(Qt::PointingHandCursor);
        slider->setStyleSheet("QSlider::groove:horizontal{height:5px;border-radius:2px;background:#dfdbee}"
            "QSlider::sub-page:horizontal{background:#7564d4;border-radius:2px}"
            "QSlider::handle:horizontal{width:15px;margin:-5px 0;border-radius:7px;background:#6353c8}");
        connect(slider,&QSlider::valueChanged,this,[this](int v){canvas->weight()=v;showWeight();});
        noticeTimer.setSingleShot(true);
        connect(&noticeTimer,&QTimer::timeout,this,[this]{notice.clear();tip->hide();update();});
        new QShortcut(QKeySequence::Undo,this,[this]{canvas->undo();});
        new QShortcut(QKeySequence("Ctrl+Y"),this,[this]{canvas->redo();});
        new QShortcut(QKeySequence::Copy,this,[this]{copy();});
        new QShortcut(QKeySequence("Ctrl+P"),this,[this]{pinSelection();});
        new QShortcut(QKeySequence::Save,this,[this]{save();});
        new QShortcut(QKeySequence("Delete"),this,[this]{canvas->removeSelected();});
        new QShortcut(QKeySequence("S"),this,[this]{togglePanel();});
        for(auto key:{Qt::Key_Return,Qt::Key_Enter})new QShortcut(QKeySequence(key),this,[this]{complete();});
        for(auto key:{Qt::Key_BracketLeft,Qt::Key_BracketRight}){
            new QShortcut(QKeySequence(key),this,[this,key]{
                if(!paletteKey->isEnabled())return;
                slider->setValue(slider->value()+(key==Qt::Key_BracketLeft?-1:1));
                tell(amount->text());
            });
        }
        updateTools();
    }
    bool eventFilter(QObject *obj,QEvent *ev)override{
        if(hints.contains(obj)){
            if(ev->type()==QEvent::Enter){
                hideHint();hovered=static_cast<Button*>(obj);tipTimer.start();
            }
            if(ev->type()==QEvent::Leave&&obj==hovered)hideHint();
        }
        return QDialog::eventFilter(obj,ev);
    }
    void hideHint(){tipTimer.stop();tip->hide();hovered=nullptr;}
    QRect imageRect()const{return canvas->target().translated(canvas->pos()).toAlignedRect();}
    void dockBar(){
        auto r=imageRect();
        int x=qBound(0,r.center().x()-bar->width()/2,width()-bar->width());
        int y=r.bottom()+2;
        if(y+bar->height()>height())y=r.top()>=bar->height()?r.top()-bar->height():height()-bar->height();
        bar->move(x,qBound(0,y,height()-bar->height()));
    }
    void placePanel(){
        auto pos=paletteKey->mapTo(this,paletteKey->rect().center());
        int x=qBound(0,pos.x()-panel->width()/2,width()-panel->width());
        int y=bar->y()+bar->height()-12;
        if(y+panel->height()>height())y=bar->y()-panel->height()+12;
        panel->move(x,qMax(0,y));
    }
    void dismissPanel(){panel->hide();}
    void togglePanel(){
        hideHint();if(!paletteKey->isEnabled()||canvas->picking||canvas->adjusting)return;
        placePanel();panel->setVisible(!panel->isVisible());panel->raise();
    }
    void chooseTool(Glyph g){
        if(canvas->picking||canvas->adjusting||canvas->tracking){
            tools.button(canvas->tool)->setChecked(true);return;
        }
        bool same=g==canvas->tool;
        canvas->tool=g;canvas->tracking=false;canvas->selected=-1;
        canvas->setCursor(g==TypeTool?Qt::IBeamCursor:g==SelectMark?Qt::SizeAllCursor:Qt::CrossCursor);
        canvas->update();notice.clear();updateTools();
        if(same)togglePanel();
        else if(g==PointerTool){placePanel();panel->show();panel->raise();}
    }
    void showWeight(){
        QString kind=uiText("线宽","Width");
        if(canvas->tool==TypeTool)kind=uiText("字号","Font");
        else if(canvas->tool==NumberMark)kind=uiText("直径","Size");
        else if(canvas->tool==Pixelate)kind=uiText("颗粒","Block");
        amount->setText(kind+"  "+QString::number(canvas->weight())+" px");
    }
    void updateTools(){
        if(canvas->picking||canvas->adjusting){
            bar->hide();panel->hide();tip->hide();parked=false;lastArea={};update();return;
        }
        bar->show();
        if(lastArea!=canvas->area){lastArea=canvas->area;if(!parked)dockBar();}
        back->setEnabled(canvas->used>0);forward->setEnabled(canvas->used<canvas->history.size());
        erase->setEnabled(canvas->selected>=0);
        Glyph g=canvas->tool;
        bool noStyle=g==Snip||g==SelectMark, blocks=g==Pixelate;
        paletteKey->setEnabled(!noStyle);if(noStyle)dismissPanel();
        paletteKey->dot=noStyle?QColor("#c6c4d5"):blocks?QColor("#807f92"):canvas->inkColor();
        paletteKey->update();
        for(auto b:colors.buttons()){
            b->setVisible(!blocks);b->setChecked(static_cast<Swatch*>(b)->value==canvas->inkColor());
        }
        for(auto b:arrowChoices.buttons())b->setVisible(g==PointerTool);
        panel->setFixedSize(294,blocks?62:g==PointerTool?144:93);
        amount->setGeometry(26,blocks?17:48,103,26);
        slider->setGeometry(132,blocks?17:48,134,26);
        QSignalBlocker block(slider);
        int n=g==TypeTool||g==NumberMark?85:g==Highlight||blocks?48:22;
        int low=blocks?3:g==TypeTool||g==NumberMark?6:1;
        slider->setRange(low,std::max({n,canvas->weight(),qRound(n/canvas->ratio())}));
        slider->setValue(canvas->weight());showWeight();placePanel();update();
    }
    QVector<Mark> visibleMarks()const{
        QVector<Mark> visible;
        const auto hidden=canvas->replaced();
        for(int i=0;i<canvas->used;++i){
            auto mark=canvas->history[i];
            if(hidden.contains(i)||mark.type==None||mark.type==Snip||!mark.bounds().intersects(canvas->area))continue;
            mark.replaces=-1;
            mark.points.translate(-QPointF(canvas->area.topLeft()));
            visible.append(std::move(mark));
        }
        return visible;
    }
    void scrollCapture(){
        if(!canvas->desktop||canvas->stitched||canvas->picking||canvas->adjusting||canvas->tracking)return;
        dismissPanel();hideHint();canvas->textDelay.stop();
        const auto area=canvas->area;
        if(area.width()<80||area.height()<100){
            tell(uiText("选区太小，请扩大后再截长图。","Enlarge the selection for scrolling capture."),true);return;
        }
        ScrollCapture scrolling(screen(),area,imageRect(),canvas->original.copy(area));
        if(!scrolling.join.width()){tell(uiText("无法开始截长图，请缩小选区。","Select a smaller area for scrolling capture."),true);return;}
        const auto oldOpacity=windowOpacity();
        setWindowOpacity(0);setMask(QRegion(0,0,1,1));
        scrolling.exec();
        clearMask();setWindowOpacity(oldOpacity);raise();activateWindow();
        if(scrolling.join.height()==area.height()){
            tell(uiText("未拼接到新内容，已保留原选区。请在框内缓慢向下滚动。","No new content. Scroll slowly inside the selection."));return;
        }
        auto result=scrolling.join.result();
        if(result.isNull()){tell(uiText("内存不足，已保留原选区。","Low memory. Original selection kept."),true);return;}
        const double oldScale=canvas->ratio();
        canvas->history=visibleMarks();
        canvas->used=canvas->history.size();canvas->saved=0;
        canvas->original=std::move(result);
        canvas->initialArea=canvas->area=canvas->original.rect();
        canvas->beforeClick=-1;canvas->selected=-1;
        canvas->stitched=true;longBtn->setEnabled(false);
        canvas->prepare();
        const auto scale=[&](int n){return qMax(1,qRound(n*oldScale/canvas->ratio()));};
        canvas->stroke=scale(canvas->stroke);canvas->letter=scale(canvas->letter);
        canvas->badgeSize=scale(canvas->badgeSize);canvas->markerWidth=scale(canvas->markerWidth);
        canvas->blockSize=scale(canvas->blockSize);
        parked=false;lastArea={};tools.button(SelectMark)->setChecked(true);
        chooseTool(SelectMark);dismissPanel();canvas->sync();
    }
    void complete(){
        if(editingPin)pinSelection();
        else if(!canvas->tracking&&copy())accept();
    }
    void pinSelection(){
        if(canvas->picking||canvas->adjusting||canvas->tracking)return;
        auto out=canvas->result();
        if(out.isNull()){tell(uiText("贴图失败，请检查可用内存。","Could not pin. Check available memory."),true);return;}
        auto visible=visibleMarks();
        QImage source=visible.isEmpty()?out:canvas->original.copy(canvas->area);
        if(source.isNull()){tell(uiText("贴图失败，请检查可用内存。","Could not pin. Check available memory."),true);return;}
        auto pin=editingPin;
        if(pin)pin->applyCrop(canvas->area,std::move(out));
        else{
            const QRect r=imageRect();
            pin=new DesktopPin(std::move(out),QRect(mapToGlobal(r.topLeft()),r.size()),screen(),prefs);
        }
        pin->source=std::move(source);pin->marks=std::move(visible);
        accept();
        if(!editingPin){pin->show();pin->raise();}
    }
    void mousePressEvent(QMouseEvent*)override{dismissPanel();hideHint();}
    void paintEvent(QPaintEvent*)override{
        if(canvas->stitched){QPainter p(this);p.fillRect(rect(),QColor(16,16,28,178));return;}
        if(canvas->desktop)return;
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor(16,16,28,133));
        auto r=imageRect();
        QString text=notice;
        if(text.isEmpty()){
            text=QString("%1 × %2   ·   %3").arg(canvas->area.width()).arg(canvas->area.height()).arg(tools.checkedButton()->text());
            if(editingPin)text+=uiText("   ·   Enter 更新贴图","   ·   Enter to update pin");
            if(canvas->tool==SelectMark)text+=canvas->selected>=0?uiText("   ·   Delete 删除","   ·   Delete to remove"):uiText("   ·   拖动标注","   ·   Drag a mark");
            if(canvas->tool==Snip)text+=uiText("   ·   拖动框选","   ·   Drag to crop");
            if(canvas->tool==NumberMark)text+=uiText("   ·   单击添加","   ·   Click to add");
        }
        auto font=lvFont(12,500);
        text=QFontMetrics(font).elidedText(text,Qt::ElideMiddle,width()-50);
        int len=QFontMetrics(font).horizontalAdvance(text)+25;
        QRect note(qBound(8,r.left()-1,width()-len-8),qMax(5,r.top()-35),len,27);
        box(p,note,9,!notice.isEmpty()&&error?danger:QColor(28,27,43,235));
        label(p,note,text,12,Qt::white,500,Qt::AlignCenter);
    }

    void tell(QString s,bool fail=false){
        notice=s;error=fail;noticeTimer.start(fail?6000:3500);update();
        if(canvas->desktop)tip->showAt(bar,QFontMetrics(lvFont(12)).elidedText(s,Qt::ElideMiddle,width()-36));
    }
    bool copy(){
        if(canvas->picking||canvas->adjusting||canvas->tracking)return false;
        auto out=canvas->result();
        if(out.isNull()){tell(uiText("复制失败，请检查可用内存。","Copy failed. Check available memory."),true);return false;}
        QApplication::clipboard()->setImage(out);
        tell(QString(uiText("已复制到剪贴板   ·   %1 × %2 像素","Copied   ·   %1 × %2 pixels")).arg(out.width()).arg(out.height()));return true;
    }
    bool saveTo(QString name){
        if(!name.endsWith(".png",Qt::CaseInsensitive))name+=".png";
        if(!path.isEmpty()&&QFileInfo(path)==QFileInfo(name)){
            tell(uiText("为保留原图，请选择其他文件名。","Use a different name to keep the original."),true);return false;
        }
        QSaveFile file(name);
        if(!file.open(QIODevice::WriteOnly)){tell(uiText("无法写入，请选择其他位置。","Cannot write here. Choose another location."),true);return false;}
        const auto out=canvas->result();
        if(out.isNull()||!out.save(&file,"PNG")||!file.commit()){tell(uiText("保存失败，请检查空间和写入权限。","Save failed. Check disk space and permissions."),true);return false;}
        canvas->saved=canvas->used;
        tell(uiText("已保存   ·   ","Saved   ·   ")+QFileInfo(name).fileName());
        return true;
    }
    bool save(){
        if(canvas->picking||canvas->adjusting||canvas->tracking)return false;
        QFileInfo f(path);
        const auto folder=(canvas->desktop||editingPin||(prefs&&prefs->contains("capture/saveDirectory")))?
            QDir(saveDirectory(prefs)):f.dir();
        const auto proposed=folder.filePath(canvas->desktop||editingPin?screenshotName():
            f.completeBaseName()+(canvas->area!=canvas->original.rect()?uiText("-截图.png","-crop.png"):uiText("-编辑.png","-edit.png")));
        FilePicker d(this,FilePicker::SavePng,uiText("另存为 PNG","Save as PNG"),proposed);
        if(d.exec()!=QDialog::Accepted||d.selectedFiles().isEmpty())return false;
        auto name=d.selectedFiles().first();
        if(!name.endsWith(".png",Qt::CaseInsensitive)&&QFileInfo::exists(name+".png")){
            tell(uiText("同名 PNG 已存在，请重新指定文件名。","A PNG with this name exists. Choose a new name."),true);return false;
        }
        return saveTo(name);
    }
    void reject()override{
        if(canvas->adjusting){canvas->endReshape(false);return;}
        if(panel->isVisible()){dismissPanel();return;}
        if(canvas->tracking){canvas->tracking=false;canvas->update();return;}
        bool dirty=canvas->saved!=canvas->used;
        if(canvas->desktop&&canvas->saved==0&&std::all_of(canvas->history.cbegin(),canvas->history.cbegin()+canvas->used,
            [](const Mark &m){return m.type==Snip;}))dirty=false;
        if(dirty){
            DiscardDialog d(this);constrain(&d,geometry().center()-d.rect().center(),screen());
            int r=d.exec();
            if(!r||(r==1&&!save()))return;
        }
        QDialog::reject();
    }
};
inline void DesktopPin::edit(){
    Editor d(this,{},source,nullptr,prefs);
    d.move(screen()->availableGeometry().topLeft()+QPoint(4,4));
    const auto opacity=windowOpacity();
    setWindowOpacity(0);
    d.exec();
    setWindowOpacity(opacity);raise();update();
}
}
