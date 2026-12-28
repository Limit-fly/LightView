#pragma once
#include "language.h"
#include <cmath>

namespace ui {
const QColor ink("#25243b"), muted("#68677e"), purple("#6252c6"), lilac("#ebe7ff"), pale("#f4f2fc"), paper("#fbfaff"), danger("#b43049");
enum Glyph { None, Close, Minus, Photo, Folder, Quit, Hide, Info, Gear, Tick, Pin, Prev, Next,
    Grip, RotateLeft, RotateRight, FlipHorizontal, FlipVertical, ResetOrientation,
    Pencil, Snip, BoxTool, Oval, PointerTool, TypeTool, BackStep, ForwardStep, Duplicate, Export,
    SelectMark, LineMark, Highlight, NumberMark, Pixelate, PaletteDot, RemoveMark, SaveDisk, LongShot, Download, Thumbnails };
inline QFont lvFont(int px,int weight=400) {
    QFont f(english?"Segoe UI":"Microsoft YaHei UI");
    f.setPixelSize(px); f.setWeight(QFont::Weight(weight)); return f;
}
inline void box(QPainter &p,QRectF r,qreal radius,QColor bg,QColor edge=Qt::transparent) {
    p.setPen(edge.alpha()?QPen(edge,1):QPen(Qt::NoPen)); p.setBrush(bg);
    p.drawRoundedRect(r,radius,radius);
}
inline void label(QPainter &p,QRect r,QString s,int size,QColor c=ink,int weight=400,int align=Qt::AlignVCenter|Qt::AlignLeft) {
    QFont font=lvFont(size,weight);
    while(size>11&&QFontMetrics(font).horizontalAdvance(s)>r.width())font.setPixelSize(--size);
    p.setFont(font);p.setPen(c);p.drawText(r,align|Qt::TextSingleLine,s);
}
inline void lvIcon(QPainter &p,Glyph glyph,QPointF mid,qreal size,QColor c) {
    p.save(); p.translate(mid);p.scale(size/24,size/24);p.translate(-12,-12);
    p.setPen(QPen(c,1.85,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));p.setBrush(Qt::NoBrush);
    auto line=[&](qreal a,qreal b,qreal x,qreal y){p.drawLine(QPointF(a,b),QPointF(x,y));};
    auto circle=[&](qreal x,qreal y,qreal r){p.drawEllipse(QPointF(x,y),r,r);};
    switch(glyph) {
    case FlipHorizontal:case FlipVertical:{
        if(glyph==FlipVertical){p.translate(24,0);p.rotate(90);}
        line(12,2,12,5);line(12,8,12,10);line(12,14,12,16);line(12,19,12,22);
        p.drawPolygon(QPolygonF{{8,5},{2,19},{8,19}});
        p.setBrush(c);p.drawPolygon(QPolygonF{{16,5},{22,19},{16,19}});break;
    }
    case ResetOrientation:
        p.drawArc(QRectF(3,3,18,18),140*16,-292*16);
        line(4.8,1.8,4.8,6.8);line(4.8,6.8,9.8,6.8);
        p.drawRoundedRect(QRectF(9.5,9.5,5,6),1,1);break;
    case RotateLeft:case RotateRight:
        if(glyph==RotateRight){p.translate(24,0);p.scale(-1,1);}
        p.drawArc(QRectF(4,4,16,16),135*16,-296*16);
        line(5.9,2,5.9,7);line(5.9,7,10.9,7);break;
    case Thumbnails:
        p.drawRoundedRect(QRectF(2,3,20,18),3,3);
        line(14,3,14,21);line(14,9,22,9);line(14,15,22,15);
        line(2,16,7,11);line(7,11,14,18);circle(10,8,1);break;
    case Download:
        line(12,3,12,15);line(7,10,12,15);line(12,15,17,10);
        line(4,16,4,20);line(4,20,20,20);line(20,20,20,16);break;
    case LongShot:
        p.drawRoundedRect(QRectF(4,2,16,20),3,3);
        line(12,6,12,17);line(8,13,12,17);line(16,13,12,17);break;
    case SaveDisk:{
        QPainterPath body;body.moveTo(5,3);body.lineTo(16,3);body.lineTo(21,8);body.lineTo(21,19);
        body.quadTo(21,21,19,21);body.lineTo(5,21);body.quadTo(3,21,3,19);
        body.lineTo(3,5);body.quadTo(3,3,5,3);p.drawPath(body);
        line(8,3,8,9);line(8,9,15,9);line(15,9,15,3);
        line(7,21,7,14);line(7,14,17,14);line(17,14,17,21);break;}
    case SelectMark:{
        QPainterPath a;a.moveTo(4,2.5);a.lineTo(20,12);a.lineTo(13,13.5);a.lineTo(9,20.5);
        a.closeSubpath();p.drawPath(a);line(13,14,19,21);break;}
    case LineMark:line(4,20,20,4);break;
    case Highlight:{
        QPainterPath a;a.moveTo(6,12);a.lineTo(16,2);a.lineTo(22,8);a.lineTo(12,18);a.closeSubpath();
        p.drawPath(a);line(7,13,3,17);line(3,17,5,19);line(5,19,10,16);line(2,22,16,22);break;}
    case NumberMark:circle(12,12,9.5);line(10,9,12,7);line(12,7,12,17);line(9.5,17,14.5,17);break;
    case Pixelate:
        for(int i=0;i<3;++i)for(int j=0;j<3;++j){
            auto fill=c;if((i+j)%2)fill.setAlpha(72);
            box(p,{3.+6*i,3.+6*j,5.5,5.5},.9,fill);
        }break;
    case RemoveMark:line(3,6,21,6);line(9,3,15,3);line(6,6,7,21);line(18,6,17,21);line(7,21,17,21);line(10,10,10,17);line(14,10,14,17);break;
    case Grip: line(5,18,18,5);line(12,18,18,12);break;
    case Pencil: {
        QPainterPath a;a.moveTo(3,21);a.lineTo(4,15);a.lineTo(16,3);a.quadTo(17,2,18,3);
        a.lineTo(21,6);a.quadTo(22,7,21,8);a.lineTo(9,20);a.closeSubpath();p.drawPath(a);line(14,5,19,10);break;}
    case Snip:line(6,2,6,18);line(6,18,22,18);line(2,6,18,6);line(18,6,18,22);break;
    case BoxTool:p.drawRoundedRect(QRectF(2.5,4.5,19,15),2,2);break;
    case Oval:p.drawEllipse(QRectF(2.5,4,19,16));break;
    case PointerTool:line(4,20,20,4);line(20,4,10,4);line(20,4,20,14);break;
    case TypeTool:line(4,4,20,4);line(12,4,12,20);line(8.5,20,15.5,20);line(4,4,4,7);line(20,4,20,7);break;
    case BackStep:case ForwardStep:{
        if(glyph==ForwardStep){p.translate(24,0);p.scale(-1,1);}
        QPainterPath a;a.moveTo(4,9);a.lineTo(14,9);a.cubicTo(23,9,23,20,14,20);a.lineTo(11,20);p.drawPath(a);
        line(3,9,8.5,3.5);line(3,9,8.5,14.5);break;}
    case Duplicate:p.drawRoundedRect(QRectF(8,8,13,13),2,2);line(15,4,15,3);line(15,3,3,3);line(3,3,3,15);line(3,15,4,15);break;
    case Export:line(12,3,12,15);line(6,10,12,16);line(18,10,12,16);line(3,16,3,21);line(3,21,21,21);line(21,21,21,16);break;
    case Prev: line(15.5,5,8.5,12);line(8.5,12,15.5,19);break;
    case Next: line(8.5,5,15.5,12);line(15.5,12,8.5,19);break;
    case Close: line(6,6,18,18);line(6,18,18,6);break;
    case Minus: line(5,12,19,12);break;
    case Photo: p.drawRoundedRect(QRectF(2.5,3,19,18),4,4);circle(8,8.5,1.4);line(3,17,8,12.5);line(8,12.5,11.5,16);line(11.5,16,16.5,10.5);line(16.5,10.5,21,15);break;
    case Folder: {QPainterPath path;path.moveTo(2,17);path.lineTo(2,7);path.quadTo(2,4,5,4);path.lineTo(9,4);path.lineTo(12,7);path.lineTo(19,7);path.quadTo(22,7,22,10);path.lineTo(22,17);path.quadTo(22,20,19,20);path.lineTo(5,20);path.quadTo(2,20,2,17);p.drawPath(path);line(3,10,21,10);break;}
    case Quit: p.drawArc(QRectF(3,3,18,18),120*16,300*16);line(12,2,12,11);break;
    case Hide: line(12,3,12,14);line(7,10,12,15);line(17,10,12,15);p.drawRoundedRect(QRectF(3,18,18,3),1.5,1.5);break;
    case Info: circle(12,12,9.2);line(12,11,12,16);line(12,7.5,12,7.7);break;
    case Gear: {
        for(int j=0;j<3;j++){int y=5+7*j;int x=(j==1?15:9);line(3,y,x-2.5,y);line(x+2.5,y,21,y);circle(x,y,2.5);}break;}
    case Tick:line(4,12,10,18);line(10,18,20,6);break;
    case Pin:line(7,3,17,3);line(8,3,8,10);line(16,3,16,10);line(8,10,5,14);line(16,10,19,14);line(5,14,19,14);line(12,14,12,21);break;
    default:break;
    }
    p.restore();
}

enum Kind{Round,Filled,Soft,Menu,Choice,OnImage,LinkRow,ToolChip};
class Button:public QAbstractButton {
public:
    Glyph mark;Kind kind;QString detail;
    QColor dot;
    Button(QWidget *w,Glyph g,Caption title,Kind k,QRect area,QString subtitle={}):QAbstractButton(w),mark(g),kind(k),detail(subtitle) {
        auto refresh=[this,title]{setText(title.text());setAccessibleName(text());};
        if(title.zh==title.en)refresh();else onLanguageChanged(this,refresh);
        setGeometry(area);setCursor(Qt::PointingHandCursor);
        setFocusPolicy(k==OnImage?Qt::NoFocus:Qt::StrongFocus);
        setAttribute(Qt::WA_Hover); setMouseTracking(true);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const bool h=underMouse()||isDown()||(hasFocus()&&testAttribute(Qt::WA_KeyboardFocusChange));
        QColor bg=h?lilac:QColor(Qt::transparent),fg=ink;
        QRectF r=QRectF(rect()).adjusted(.65,.65,-.65,-.65);
        if(kind==ToolChip){
            if(mark==Tick) {bg=h?QColor("#5041b5"):purple;fg=Qt::white;}
            else if(!isEnabled()){bg=Qt::transparent;fg=QColor("#c5c3d0");}
            else if(isChecked()){bg=lilac;fg=purple;}
            else if((mark==Close||mark==RemoveMark)&&h){fg=danger;bg=QColor("#ffe7ef");}
            else if(h)fg=purple;
            box(p,r,8,bg);
            if(mark==PaletteDot){
                box(p,{r.center().x()-11,r.center().y()-8,16,16},8,dot,QColor(0,0,0,50));
                p.setPen(QPen(fg,1.5,Qt::SolidLine,Qt::RoundCap));
                auto q=r.center()+QPointF(10,1);
                p.drawLine(q+QPointF(-2,-1),q+QPointF(0,1));p.drawLine(q+QPointF(0,1),q+QPointF(2,-1));
            }else lvIcon(p,mark,r.center(),mark==Tick?21:18,fg);
            return;
        }
        if(kind==OnImage||kind==Round) {
            if(kind==OnImage){fg=Qt::white;bg=QColor(28,27,44,h?245:215);}
            else {fg=muted;bg=h?lilac:pale;}
            bool nav=mark==Prev||mark==Next;
            if(nav&&h)bg=isDown()?QColor("#5142b2"):purple;
            if(mark==Thumbnails&&(isChecked()||h))bg=isChecked()&&h?QColor("#5142b2"):purple;
            if(mark==FlipHorizontal||mark==FlipVertical){
                if(isChecked())bg=h?QColor("#8066ec"):purple;
                else if(h)bg=QColor("#49485e");
            }
            if(!isEnabled()){bg=QColor(154,154,162,158);fg=QColor(100,100,108);}
            if(mark==Close&&h){bg=kind==OnImage?QColor("#bd3655"):QColor("#ffe4e9");fg=kind==OnImage?QColor(Qt::white):danger;}
            box(p,r,height()/2,bg,kind==OnImage?QColor(255,255,255,70):QColor(Qt::transparent));
            lvIcon(p,mark,r.center(),nav?25:qMin(20,width()-6),fg);return;
        }
        if(kind==LinkRow){
            box(p,r,17,h?lilac:pale);
            lvIcon(p,mark,{28,height()/2.},22,purple);
            if(mark==Folder||mark==Snip){
                label(p,{54,3,width()-90,25},text(),15,ink,600);
                const auto path=QFontMetrics(lvFont(12)).elidedText(detail,Qt::ElideMiddle,width()-100);
                label(p,{54,27,width()-90,23},path,12,mark==Snip?(property("conflict").toBool()?danger:purple):muted);
            }else{
                label(p,{54,0,width()-90,height()},text(),15,ink,600);
            }
            lvIcon(p,Next,{width()-28.,height()/2.},18,muted);
            return;
        }
        if(kind==Choice){
            const bool selected=isChecked();
            box(p,r,13,selected?purple:bg);
            label(p,rect(),text(),14,selected?QColor(Qt::white):ink,selected?600:500,Qt::AlignCenter);
            return;
        }
        if(kind==Menu) {
            if(!isEnabled())p.setOpacity(.4);
            const bool destructive=mark==Quit||mark==RemoveMark;
            if(destructive){fg=danger;bg=h?QColor("#ffeaee"):QColor(Qt::transparent);}
            box(p,r,12,bg);
            lvIcon(p,mark,{23,height()/2.},20,destructive?danger:purple);
            label(p,{46,0,width()-50,height()},text(),14,fg,500);
            return;
        }
        if(kind==Filled){bg=h?QColor("#5142b2"):purple;fg=Qt::white;}
        if(kind==Soft){bg=h?QColor("#ded8fc"):lilac;fg=purple;}
        if(isDown())bg=bg.darker(107);
        if(!isEnabled()){bg=QColor("#ecebf3");fg=QColor("#9493a4");}
        box(p,r,height()/2,bg);
        auto sz=QFontMetrics(lvFont(15,600)).horizontalAdvance(text());
        int off=mark==None?0:14;
        if(mark!=None)lvIcon(p,mark,{width()/2.-sz/2.-5,height()/2.},20,fg);
        label(p,rect().translated(off,0),text(),15,fg,600,Qt::AlignCenter);
    }
};
inline Button* button(QWidget *w,Glyph g,Caption s,Kind k,QRect r,std::function<void()> act,QString detail={}) {
    auto b=new Button(w,g,s,k,r,detail);
    QObject::connect(b,&QAbstractButton::clicked,w,[act]{act();});return b;
}
inline void surface(QPainter &p,QRectF r,int rad){
    p.setRenderHint(QPainter::Antialiasing);
    r.adjust(10,9,-10,-11);
    for(int j=9;j>0;--j) box(p,r.adjusted(-j,-j*.65,j,j).translated(0,1),rad+j,QColor(26,22,62,3+(9-j)));
    box(p,r,rad,paper,QColor("#e3e0f0"));
}
inline void constrain(QWidget *w,QPoint pt,QScreen *s) {
    auto a=s->availableGeometry().adjusted(3,3,-3,-3);
    w->move(qMax(a.left(),qMin(pt.x(),a.right()+1-w->width())),qMax(a.top(),qMin(pt.y(),a.bottom()+1-w->height())));
}
// Buttons receive normal clicks until the pointer actually starts dragging.
// Text fields and file views keep their native left-button selection gestures.
class SettingsDrag final : public QObject {
    QDialog *dialog;
    QPointer<QAbstractButton> pressedButton;
    QPoint press,offset;
    bool held=false,moved=false;
    void finish(){
        held=false;
        pressedButton.clear();
        if(QWidget::mouseGrabber()==dialog)dialog->releaseMouse();
    }
    void dragTo(QPoint global){
        if(!moved){
            if((global-press).manhattanLength()<4)return;
            moved=true;
            if(pressedButton)pressedButton->setDown(false);
            dialog->grabMouse(Qt::ClosedHandCursor);
        }
        auto screen=QGuiApplication::screenAt(global);
        if(!screen)screen=dialog->screen();
        constrain(dialog,global-offset,screen);
    }
    bool eventFilter(QObject *object,QEvent *event)override{
        const auto type=event->type();
        if(object==dialog&&(type==QEvent::Hide||type==QEvent::WindowDeactivate||type==QEvent::UngrabMouse)){
            if(held)finish();
            return false;
        }
        if(type!=QEvent::MouseButtonPress&&type!=QEvent::MouseButtonDblClick&&type!=QEvent::MouseButtonRelease
           &&type!=QEvent::MouseMove)return false;
        auto widget=qobject_cast<QWidget*>(object);
        if(!widget||widget->window()!=dialog||!dialog->isVisible())return false;
        auto mouse=static_cast<QMouseEvent*>(event);
        const QPoint global=mouse->globalPosition().toPoint();
        if(type==QEvent::MouseButtonPress||type==QEvent::MouseButtonDblClick){
            if(mouse->button()!=Qt::LeftButton||mouse->buttons()!=Qt::LeftButton)return false;
            if(widget==dialog){
                if(dialog->childAt(mouse->position().toPoint()))return false;
            }else{
                auto button=qobject_cast<QAbstractButton*>(widget);
                if(!button||button->parentWidget()!=dialog||qobject_cast<QToolButton*>(button))return false;
                pressedButton=button;
            }
            held=true;moved=false;press=global;offset=global-dialog->pos();
            return widget==dialog;
        }
        if(!held)return false;
        if(type==QEvent::MouseMove){
            if(mouse->buttons()&Qt::LeftButton)dragTo(global);
            else finish();
            return moved;
        }
        if(mouse->button()!=Qt::LeftButton)return false;
        dragTo(global);
        const bool consume=moved||widget==dialog;
        finish();return consume;
    }
public:
    explicit SettingsDrag(QDialog *owner):QObject(owner),dialog(owner){qApp->installEventFilter(this);}
};
class FilePicker : public QFileDialog {
    Button *closeButton=nullptr;
public:
    enum Purpose { DefaultFolder, OpenImage, SaveCopy };
    FilePicker(QWidget *owner,Purpose purpose,const QString &title,const QString &path,QString filters={})
        :QFileDialog(owner,title,path,filters){
        setOption(QFileDialog::DontUseNativeDialog);
        setWindowFlags(Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        const bool directory=purpose==DefaultFolder;
        if(directory){
            setFileMode(QFileDialog::Directory);
            setOption(QFileDialog::ShowDirsOnly);
            setDirectory(path);
        }else if(purpose==SaveCopy){
            setAcceptMode(QFileDialog::AcceptSave);
        }else{
            setFileMode(QFileDialog::ExistingFile);
            setOption(QFileDialog::HideNameFilterDetails);
        }
        setViewMode(QFileDialog::List);
        setWindowTitle(title);
        setLabelText(QFileDialog::LookIn,uiText("位置","Look in"));
        setLabelText(QFileDialog::FileName,directory?uiText("文件夹","Folder"):uiText("文件名","File name"));
        setLabelText(QFileDialog::FileType,purpose==SaveCopy?uiText("图片格式","Image format"):uiText("类型","Type"));
        setLabelText(QFileDialog::Accept,directory?uiText("选择文件夹","Select folder"):
                     acceptMode()==QFileDialog::AcceptSave?uiText("保存","Save"):uiText("打开","Open"));
        setLabelText(QFileDialog::Reject,uiText("取消","Cancel"));
        setSidebarUrls({QUrl("file:"),QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)),
                        QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)),
                        QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))});
        localizePlaces(this);
        if(auto types=findChild<QComboBox*>("fileTypeCombo");directory&&types)types->setItemText(0,uiText("文件夹","Folder"));
        const QHash<QString,QString> hints={{"backButton",uiText("后退","Back")},{"forwardButton",uiText("前进","Forward")},
            {"toParentButton",uiText("上一级文件夹","Parent folder")},{"newFolderButton",uiText("新建文件夹","New folder")},
            {"listModeButton",uiText("列表","List")},{"detailModeButton",uiText("详细信息","Details")}};
        for(auto tool:findChildren<QToolButton*>()){
            const auto hint=hints.value(tool->objectName());
            if(!hint.isEmpty()){tool->setToolTip(hint);tool->setAccessibleName(hint);}
        }
        layout()->setContentsMargins(34,84,34,34);
        layout()->setSpacing(9);
        setStyleSheet(
            "QLabel{color:#44405a;}"
            "QLineEdit,QComboBox,QListView,QTreeView{background:white;color:#25243b;"
            "border:1px solid #ddd9ee;border-radius:10px;padding:5px;selection-background-color:#6252c6;selection-color:white;}"
            "QComboBox::drop-down{border:0;width:22px;}"
            "QToolButton{background:#f1effa;border-radius:9px;padding:5px;}"
            "QToolButton:hover,QPushButton:hover{background:#ded8fc;}"
            "QPushButton{background:#ebe7ff;color:#5544b2;border-radius:14px;padding:8px 16px;}"
            "QPushButton:default{background:#6252c6;color:white;}"
            "QPushButton:disabled{background:#eeeef4;color:#9290a1;}");
        closeButton=button(this,Close,Caption("关闭","Close"),Round,{},[this]{reject();});
        resize(QSize(728,482).boundedTo(owner->screen()->availableGeometry().size()-QSize(8,8)));
        new SettingsDrag(this);
    }
    void resizeEvent(QResizeEvent *e)override{
        QFileDialog::resizeEvent(e);
        if(closeButton)closeButton->setGeometry(width()-65,29,36,36);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),26);
        box(p,{36,28,40,40},14,lilac);lvIcon(p,Folder,{56,48},22,purple);
        label(p,{89,27,260,42},windowTitle(),21,ink,600);
    }
};
class SaveDirectoryPicker final : public FilePicker {
public:
    SaveDirectoryPicker(QWidget *owner,const QString &path)
        :FilePicker(owner,DefaultFolder,uiText("默认保存位置","Default save folder"),path){}
};
inline QString saveDirectory(const QSettings *prefs=nullptr){
    const auto dir=prefs?prefs->value("capture/saveDirectory").toString():QString();
    if(!dir.isEmpty())return dir;
    const auto pictures=QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    return pictures.isEmpty()?QDir::homePath():pictures;
}
enum Page{Confirm,Settings,About,Error};
enum CloseAction{AskOnClose=0,ToTray=1,ExitApp=2};
class RememberChoice final:public QCheckBox {
public:
    explicit RememberChoice(QWidget *owner,Caption caption=Caption("记住我的选择，下次不再询问","Remember my choice")):QCheckBox(owner){
        onLanguageChanged(this,[this,caption]{setText(caption.text());setAccessibleName(text());});
        setCursor(Qt::PointingHandCursor);setFont(lvFont(14));
    }
    bool hitButton(const QPoint &pos)const override{return rect().contains(pos);}
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        if(!isEnabled())p.setOpacity(.45);
        const bool hot=underMouse()||(hasFocus()&&testAttribute(Qt::WA_KeyboardFocusChange));
        if(hot)box(p,rect(),11,pale);
        box(p,{8.5,9.5,18,18},5,isChecked()?purple:paper,isChecked()||hot?purple:QColor("#9a96b0"));
        if(isChecked())lvIcon(p,Tick,{17.5,18.5},16,Qt::white);
        label(p,{36,0,width()-38,height()},text(),14,isChecked()?purple:ink,500);
    }
};
inline constexpr int defaultImageQuality=90;
class ImageQuality final:public QWidget {
public:
    QSlider *slider=new QSlider(Qt::Horizontal,this);
    explicit ImageQuality(QWidget *parent):QWidget(parent){
        slider->setRange(1,100);
        slider->setValue(defaultImageQuality);
        slider->setTracking(false);
        slider->setCursor(Qt::PointingHandCursor);
        slider->setStyleSheet(
            "QSlider::groove:horizontal{height:6px;border-radius:3px;background:#e0ddef;}"
            "QSlider::sub-page:horizontal{background:#7564d4;border-radius:3px;}"
            "QSlider::handle:horizontal{width:16px;margin:-5px 0;border-radius:8px;background:#6252c6;}"
            "QSlider::handle:horizontal:focus{background:#4936ba;}"
            "QSlider::handle:horizontal:disabled,QSlider::sub-page:horizontal:disabled{background:#c7c3d9;}");
        onLanguageChanged(this,[this]{
            slider->setAccessibleName(uiText("图片保存质量","Image quality"));
            slider->setToolTip(uiText("适用于 JPG 和 WebP","Applies to JPG and WebP"));
            update();
        });
        connect(slider,&QSlider::sliderMoved,this,[this]{update();});
        connect(slider,&QSlider::valueChanged,this,[this]{update();});
    }
    void resizeEvent(QResizeEvent *)override{
        slider->setGeometry(112,0,width()-166,height());
    }
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        if(!isEnabled())p.setOpacity(.55);
        label(p,{4,0,106,height()},slider->accessibleName(),14,ink,500);
        label(p,{width()-52,0,48,height()},QString::number(slider->sliderPosition())+"%",14,
              isEnabled()?purple:muted,600,Qt::AlignRight|Qt::AlignVCenter);
    }
};
class Sheet:public QDialog {
public:
    Page page;QString message;
    RememberChoice *remember=nullptr,*startupUpdates=nullptr,*autoDownload=nullptr,*loginStartup=nullptr;
    QButtonGroup closeOptions,languages,saveFormats;
    ImageQuality *quality=nullptr;
    void addChoices(QButtonGroup &group,int y,int current,const QList<Caption> &names){
        for(int i=0;i<names.size();++i){
            const int left=342*i/names.size(),right=342*(i+1)/names.size();
            auto b=new Button(this,None,names[i],Choice,{38+left,y,right-left-2,40});
            b->setCheckable(true);group.addButton(b,i);b->setChecked(i==current);
        }
    }
    Button *updateButton=nullptr,*formatButton=nullptr,*keyButton=nullptr,*folderButton=nullptr;
    Sheet(Page type,QWidget *parent,QString msg={},CloseAction action=AskOnClose):QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint),page(type),message(msg){
        setAttribute(Qt::WA_TranslucentBackground);setWindowIcon(qApp->windowIcon());
        setFixedSize(416,type==Settings?696:type==About?326:type==Error?254:282);
        auto title=QStringList{uiText("关闭轻览","Close LightView"),uiText("设置","Settings"),uiText("关于轻览","About LightView"),uiText("无法打开图片","Cannot open image")}.at(page);
        setWindowTitle(title);
        button(this,Close,Caption("关闭","Close"),Round,{351,29,36,36},[this]{reject();});
        if(page==Confirm) {
            remember=new RememberChoice(this);remember->setGeometry(30,142,238,37);
            button(this,Quit,uiText("退出软件","Quit"),Soft,{36,197,138,48},[this]{done(ExitApp);});
            button(this,Hide,uiText("隐藏到托盘","Hide to tray"),Filled,{186,197,194,48},[this]{done(ToTray);});
        } else if(page==Settings) {
            new SettingsDrag(this);
            updateButton=new Button(this,None,Caption("检查更新","Check for updates"),Soft,{188,29,153,36});
            startupUpdates=new RememberChoice(this,Caption("启动时自动检查更新","Check for updates on startup"));
            startupUpdates->setGeometry(30,557,348,37);
            autoDownload=new RememberChoice(this,Caption("自动后台下载更新","Download updates in the background"));
            autoDownload->setGeometry(30,596,348,37);
            loginStartup=new RememberChoice(this,Caption("开机自动启动并隐藏到托盘","Start in the tray when I sign in"));
            loginStartup->setGeometry(30,635,348,37);
            onLanguageChanged(this,[this]{setWindowTitle(uiText("设置","Settings"));update();});
            addChoices(closeOptions,114,action,{{"每次询问","Ask every time"},{"隐藏到托盘","Hide to tray"},{"退出软件","Quit"}});
            addChoices(languages,218,languageMode,{{"跟随系统","System"},{"简体中文","Chinese"},{"英语","English"}});
            connect(&closeOptions,&QButtonGroup::idToggled,this,[this]{update();});
            quality=new ImageQuality(this);quality->setGeometry(34,347,348,36);
            keyButton=new Button(this,Snip,Caption("截图快捷键","Capture shortcut"),LinkRow,{34,385,348,55});
            folderButton=new Button(this,Folder,Caption("默认保存位置","Default save folder"),LinkRow,{34,446,348,55},QDir::toNativeSeparators(saveDirectory()));
            formatButton=new Button(this,Photo,Caption("默认看图软件","Default image viewer"),LinkRow,{34,507,348,44});
        } else if(page==About){
            new SettingsDrag(this);
            updateButton=new Button(this,None,Caption("检查更新","Check for updates"),Soft,{36,245,169,46});
            button(this,None,uiText("知道了","OK"),Filled,{215,245,165,46},[this]{accept();});
        } else button(this,None,uiText("知道了","OK"),Filled,{123,height()-81,170,46},[this]{accept();});
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);surface(p,rect(),26);
        if(page==About) {
            qApp->windowIcon().paint(&p,QRect(174,35,68,68));
            label(p,{0,110,width(),36},uiText("轻览","LightView"),22,ink,700,Qt::AlignCenter);
            label(p,{0,148,width(),25},uiText("版本 ","Version ")+qApp->applicationVersion()+"   ·   Qt "+QString(qVersion()),13,purple,500,Qt::AlignCenter);
            label(p,{0,184,width(),24},uiText("轻量的本地看图工具，专注于图片本身。","A lightweight viewer for local images."),14,muted,400,Qt::AlignCenter);
            label(p,{0,210,width(),22},uiText("滚轮缩放   ·   左右键切图   ·   Ctrl + O 打开","Wheel to zoom   ·   ← → to browse   ·   Ctrl + O to open"),13,muted,400,Qt::AlignCenter);
            return;
        }
        box(p,{36,30,40,40},14,lilac);lvIcon(p,page==Settings?Gear:page==Error?Info:Quit,{56,50},22,purple);
        label(p,{89,29,250,41},windowTitle(),21,ink,600);
        if(page==Settings) {
            label(p,{39,79,290,26},uiText("关闭主窗口时","When closing the viewer"),14,muted,500);
            box(p,{34,110,348,48},16,pale);
            const QStringList notes={uiText("每次关闭时，选择退出软件或隐藏到托盘。","Ask whether to quit or hide to the tray."),uiText("轻览在后台运行，单击托盘图标可恢复。","Click the tray icon to restore the viewer."),uiText("关闭主窗口将退出轻览，同时关闭所有贴图。","Quitting LightView also closes all pins.")};
            label(p,{39,164,344,24},notes.value(closeOptions.checkedId()),13,muted);
            label(p,{39,186,290,26},uiText("界面语言","Language"),14,muted,500);
            box(p,{34,214,348,48},16,pale);
            label(p,{39,269,185,26},uiText("默认保存图片格式","Default image format"),14,muted,500);
            label(p,{225,269,151,26},uiText("截图、长截图和贴图","Captures and pins"),12,muted,400,Qt::AlignRight|Qt::AlignVCenter);
            box(p,{34,298,348,48},16,pale);
        }
        else if(page==Confirm) {
            label(p,{39,83,344,25},uiText("要退出软件，还是隐藏到右下角的系统托盘？","Quit LightView or hide it in the system tray?"),14,ink);
            label(p,{39,110,344,24},uiText("隐藏后，单击托盘图标即可恢复。","Click the tray icon to restore the viewer."),13,muted);
        } else {
            p.setPen(muted);p.setFont(lvFont(14));p.drawText(QRect(38,80,338,82),Qt::TextWrapAnywhere|Qt::AlignVCenter,message);
        }
    }
};
class TrayMenu:public QWidget {
public:
    QVector<Button*> items;
    explicit TrayMenu(int rows=3,int menuWidth=202):QWidget(nullptr,Qt::Popup|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint){
        setAttribute(Qt::WA_TranslucentBackground);setFixedSize(menuWidth,50+42*rows);
    }
    void add(Glyph icon,Caption name,int y,std::function<void()> act){
        items<<button(this,icon,name,Menu,{17,y,width()-34,42},[this,act]{hide();QTimer::singleShot(0,this,act);});
    }
    void popup(QPoint pt,bool imageMenu=false){
        auto s=QGuiApplication::screenAt(pt);if(!s)s=QGuiApplication::primaryScreen();
        constrain(this,imageMenu?pt-QPoint(10,9):pt-QPoint(width()-20,height()-12),s);show();raise();activateWindow();setFocus();
    }
    void keyPressEvent(QKeyEvent *e)override{
        int i=items.indexOf(dynamic_cast<Button*>(focusWidget()));
        if(e->key()==Qt::Key_Escape)hide();
        else if(!items.isEmpty()&&(e->key()==Qt::Key_Down||e->key()==Qt::Key_Up)){
            const int n=items.size();
            const int step=e->key()==Qt::Key_Down?1:-1;
            if(i<0&&step<0)i=0;
            for(int k=0;k<n;++k){
                i=(i+step+n)%n;
                if(items[i]->isEnabled()){items[i]->setFocus(Qt::TabFocusReason);break;}
            }
        }
        else if((e->key()==Qt::Key_Return||e->key()==Qt::Key_Enter)&&i>=0)items[i]->click();
        else QWidget::keyPressEvent(e);
    }
    void mousePressEvent(QMouseEvent *e)override{if(!rect().contains(e->pos()))hide();}
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),20);
        p.setPen(QColor("#e1dfee"));p.drawLine(31,height()-67,width()-31,height()-67);
    }
};
}


