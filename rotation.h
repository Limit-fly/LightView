#pragma once
#include "design.h"

namespace ui {
class AngleInput final : public QDoubleSpinBox {
public:
    using QDoubleSpinBox::QDoubleSpinBox;
protected:
    bool event(QEvent *e)override{
        const bool handled=QDoubleSpinBox::event(e);
        // Some Windows styles reserve space for both steppers despite NoButtons.
        // Keep the editor within the rounded field after polish and DPI changes.
        switch(e->type()){
        case QEvent::Resize:case QEvent::Show:case QEvent::StyleChange:case QEvent::FontChange:
            lineEdit()->setGeometry(rect().adjusted(2,1,-2,-1));break;
        default:break;
        }
        return handled;
    }
};
class RotationBar final : public QWidget {
public:
    Button *left,*right,*horizontal,*vertical,*restore,*save;
    QSlider *slider;
    QDoubleSpinBox *degrees;
    std::function<void(bool)> changed;
    std::function<void(Qt::Orientation)> flipped;
    std::function<void()> saveCopy;
    explicit RotationBar(QWidget *owner):QWidget(owner){
        setAttribute(Qt::WA_NoMousePropagation);
        setMouseTracking(true);
        auto turn=[this](int delta){
            auto angle=degrees->value()+delta;
            if(angle>=360)angle-=360;
            if(angle<=-360)angle+=360;
            degrees->setValue(angle);
        };
        left=button(this,RotateLeft,Caption("向左旋转 90°","Rotate left 90°"),OnImage,{},[turn]{turn(-90);});
        right=button(this,RotateRight,Caption("向右旋转 90°","Rotate right 90°"),OnImage,{},[turn]{turn(90);});
        horizontal=button(this,FlipHorizontal,Caption("水平翻转","Flip horizontally"),OnImage,{},[this]{flip(Qt::Horizontal);});
        vertical=button(this,FlipVertical,Caption("垂直翻转","Flip vertically"),OnImage,{},[this]{flip(Qt::Vertical);});
        horizontal->setCheckable(true);vertical->setCheckable(true);
        restore=button(this,ResetOrientation,Caption("复位角度和方向","Reset rotation and flips"),OnImage,{},[this]{
            reset();changed(false);
        });
        save=button(this,SaveDisk,Caption("另存为 PNG 副本","Save a PNG copy"),OnImage,{},[this]{saveCopy();});
        degrees=new AngleInput(this);
        degrees->setButtonSymbols(QAbstractSpinBox::NoButtons);
        degrees->setDecimals(1);degrees->setRange(-360,360);degrees->setSuffix("°");
        degrees->setAlignment(Qt::AlignCenter);degrees->setKeyboardTracking(false);
        degrees->setFocusPolicy(Qt::ClickFocus);
        degrees->setContextMenuPolicy(Qt::NoContextMenu);
        degrees->setStyleSheet("QDoubleSpinBox{color:white;background:#49485e;border:1px solid #616077;border-radius:13px;padding:0px;}"
                               "QDoubleSpinBox:focus{border:1px solid #bcb2ff;selection-background-color:#6855cd;}");
        slider=new QSlider(Qt::Horizontal,this);
        slider->setRange(-180,180);slider->setPageStep(15);slider->setFocusPolicy(Qt::NoFocus);
        slider->setStyleSheet("QSlider::groove:horizontal{height:4px;background:#777589;border-radius:2px;}"
                             "QSlider::sub-page:horizontal{background:#afa2ff;border-radius:2px;}"
                             "QSlider::handle:horizontal{width:14px;margin:-5px 0;background:white;border-radius:7px;}");
        onLanguageChanged(this,[this]{
            for(auto b:{left,right,horizontal,vertical,restore,save})b->setToolTip(b->text());
            degrees->setFont(lvFont(13,500));
            degrees->setAccessibleName(uiText("旋转角度","Rotation angle"));
            degrees->setToolTip(uiText("输入角度后按回车键，输入 0 清除旋转","Enter an angle and press Enter. Use 0 to clear rotation."));
            slider->setAccessibleName(uiText("自由旋转","Free rotation"));
            slider->setToolTip(uiText("拖动调整旋转角度","Drag to rotate"));
        });
        connect(slider,&QSlider::valueChanged,this,[this](int angle){degrees->setValue(angle);});
        connect(slider,&QSlider::sliderReleased,this,[this]{changed(false);});
        connect(degrees,&QDoubleSpinBox::valueChanged,this,[this](double angle){
            syncSlider(angle);
            changed(slider->isSliderDown());
        });
        connect(degrees,&QDoubleSpinBox::editingFinished,this,[this]{
            if(degrees->hasFocus())degrees->clearFocus();
        });
        hide();
    }
    void syncSlider(double angle){
        QSignalBlocker block(slider);
        slider->setValue(qRound(angle>180?angle-360:angle<-180?angle+360:angle));
    }
    QTransform imageTransform()const{
        QTransform t;
        t.rotate(degrees->value());
        t.scale(horizontal->isChecked()?-1:1,vertical->isChecked()?-1:1);
        return t;
    }
    void flip(Qt::Orientation axis){
        // Reflect the displayed image about a screen axis. A reflection
        // reverses the sign of the preceding rotation (F R(a) = R(-a) F).
        const QSignalBlocker block(degrees);
        degrees->setValue(-degrees->value());syncSlider(degrees->value());
        flipped(axis);
    }
    void reset(){
        const QSignalBlocker block(degrees);
        degrees->clearFocus();degrees->setValue(0);syncSlider(0);
        horizontal->setChecked(false);vertical->setChecked(false);
    }
    void place(QSize canvas){
        const int span=canvas.width()>=460?qMin(156,canvas.width()-392):0;
        const bool compact=canvas.width()<392;
        const int d=compact?qBound(24,(canvas.width()-136)/6,32):32;
        const int gap=compact?2:8,step=d+(compact?0:3);
        const int field=6+d+span;
        const int row=(38-d)/2;
        left->setGeometry(4,row,d,d);
        slider->setVisible(span>0);slider->setGeometry(44,4,qMax(0,span-16),30);
        degrees->setGeometry(field,5,66,28);
        right->setGeometry(field+68,row,d,d);
        horizontal->setGeometry(right->x()+d+gap,row,d,d);
        vertical->setGeometry(horizontal->x()+step,row,d,d);
        restore->setGeometry(vertical->x()+step,row,d,d);
        save->setGeometry(restore->x()+d+gap,row,d,d);
        const int w=save->x()+d+4;
        setGeometry(qMin((canvas.width()-w)/2,canvas.width()-48-w),canvas.height()-48,w,38);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        box(p,QRectF(rect()).adjusted(.5,.5,-.5,-.5),19,QColor(28,27,44,230),QColor(255,255,255,70));
        p.setPen(QColor(255,255,255,64));
        if(save->x()-restore->geometry().right()>4){
            for(auto b:{horizontal,save})p.drawLine(b->x()-4,10,b->x()-4,28);
        }
    }
};
}
