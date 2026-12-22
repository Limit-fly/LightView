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
    Button *left,*right,*save;
    QSlider *slider;
    QDoubleSpinBox *degrees;
    std::function<void(double,bool)> changed;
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
        save=button(this,SaveDisk,Caption("另存旋转副本","Save rotated copy as"),OnImage,{},[this]{saveCopy();});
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
            for(auto b:{left,right,save})b->setToolTip(b->text());
            degrees->setFont(lvFont(13,500));
            degrees->setAccessibleName(uiText("旋转角度","Rotation angle"));
            degrees->setToolTip(uiText("输入角度后按回车键，输入 0 复位","Enter an angle and press Enter. Use 0 to reset."));
            slider->setAccessibleName(uiText("自由旋转","Free rotation"));
            slider->setToolTip(uiText("拖动调整旋转角度","Drag to rotate"));
        });
        connect(slider,&QSlider::valueChanged,this,[this](int angle){degrees->setValue(angle);});
        connect(slider,&QSlider::sliderReleased,this,[this]{changed(degrees->value(),false);});
        connect(degrees,&QDoubleSpinBox::valueChanged,this,[this](double angle){
            syncSlider(angle);
            changed(angle,slider->isSliderDown());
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
    void reset(){
        const QSignalBlocker block(degrees);
        degrees->setValue(0);degrees->clearFocus();syncSlider(0);
    }
    void place(QSize canvas){
        const bool wide=canvas.width()>=460;
        const int w=wide?336:180;
        setGeometry((canvas.width()-w)/2,canvas.height()-48,w,38);
        left->setGeometry(4,3,32,32);right->setGeometry(w-75,3,32,32);
        save->setGeometry(w-36,3,32,32);
        slider->setVisible(wide);slider->setGeometry(44,4,140,30);
        degrees->setGeometry(w-143,5,66,28);
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        box(p,QRectF(rect()).adjusted(.5,.5,-.5,-.5),19,QColor(28,27,44,230),QColor(255,255,255,70));
        p.setPen(QColor(255,255,255,64));p.drawLine(width()-40,10,width()-40,28);
    }
};
}
