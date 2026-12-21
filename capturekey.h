#pragma once
#include "design.h"
#include <qt_windows.h>
namespace ui {
// A hidden, stable window owns the registration even when the viewer is in the tray.
class CaptureKey : public QWidget {
    int activeId=0;
public:
    QKeySequence current{"Ctrl+Shift+A"};
    bool temporary=false;
    std::function<void()> triggered;
    CaptureKey():QWidget(nullptr,Qt::Tool|Qt::FramelessWindowHint){}
    ~CaptureKey() override {release();}
    bool ready()const{return activeId!=0;}
    QString start(){
        auto requested=current;
        if(apply(requested).isEmpty())return {};
        if(requested==QKeySequence("Ctrl+Shift+A")){
            if(!apply(QKeySequence("Ctrl+Shift+Alt+A")).isEmpty())
                return uiText("Ctrl+Shift+A 和 Ctrl+Shift+Alt+A 均不可用。请进入「设置」→「截图快捷键」选择其他组合。","Ctrl+Shift+A and Ctrl+Shift+Alt+A are unavailable. Choose a new combination in Settings → Capture shortcut.");
            temporary=true;
            return uiText("Ctrl+Shift+A 不可用，截图快捷键已临时改为 Ctrl+Shift+Alt+A。","Ctrl+Shift+A is busy. Using Ctrl+Shift+Alt+A temporarily.");
        }
        return requested.toString()+uiText(" 无法注册，请在设置中更换截图快捷键。"," is unavailable. Choose a new shortcut in Settings.");
    }
    QString description()const{
        auto name=current==QKeySequence("Ctrl+Shift+Alt+A")?QString("Ctrl+Shift+Alt+A"):current.toString();
        return name+(!ready()?uiText(" 未启用"," (off)"):temporary?uiText("（临时）"," (temp)"):"");
    }
    void release(){
        if(activeId)UnregisterHotKey(reinterpret_cast<HWND>(winId()),activeId);
        activeId=0;
    }
    QString apply(const QKeySequence &seq){
        if(seq.count()!=1)return uiText("请按下一个组合键。","Enter a single key combination.");
        if(ready()&&seq==current)return {};
        auto combo=seq[0];auto k=combo.key();auto m=combo.keyboardModifiers();
        UINT mods=MOD_NOREPEAT;
        if(m&Qt::AltModifier)mods|=MOD_ALT;
        if(m&Qt::ShiftModifier)mods|=MOD_SHIFT;
        if(m&Qt::ControlModifier)mods|=MOD_CONTROL;
        if(m&Qt::MetaModifier)mods|=MOD_WIN;
        UINT vk=0;
        if(k>=Qt::Key_F1&&k<=Qt::Key_F24)vk=VK_F1+(k-Qt::Key_F1);
        else{
            if(!(mods&(MOD_ALT|MOD_CONTROL|MOD_WIN)))return uiText("字母或数字请搭配 Ctrl、Alt 或 Win。","Add Ctrl, Alt or Win to a letter or digit.");
            if((k>=Qt::Key_A&&k<=Qt::Key_Z)||(k>=Qt::Key_0&&k<=Qt::Key_9))vk=k;
            else if(k==Qt::Key_Space)vk=VK_SPACE;
            else if(k==Qt::Key_Print)vk=VK_SNAPSHOT;
            else return uiText("请使用字母、数字、空格或 F 功能键。","Use a letter, number, Space or a function key.");
        }
        if(seq==QKeySequence("Ctrl+S")||seq==QKeySequence("Ctrl+C")||seq==QKeySequence("Ctrl+O")
           ||seq==QKeySequence("Ctrl+E")||seq==QKeySequence("Ctrl+Z")
           ||seq==QKeySequence("Ctrl+Y")||seq==QKeySequence("F1"))return uiText("与轻览已有快捷键冲突，请换一个组合。","Already assigned in LightView. Try another.");
        const int next=activeId==201?202:201;
        if(!RegisterHotKey(reinterpret_cast<HWND>(winId()),next,mods,vk))
            return uiText("快捷键已被占用或受系统限制，请换一个。","Shortcut in use or blocked. Try another.");
        release();activeId=next;current=seq;
        return {};
    }
    bool nativeEvent(const QByteArray &type,void *message,qintptr *result)override{
        auto msg=static_cast<MSG*>(message);
        if(msg->message==WM_HOTKEY && activeId && msg->wParam==WPARAM(activeId)){
            *result=0;
            QTimer::singleShot(0,this,[this]{if(triggered)triggered();});
            return true;
        }
        return QWidget::nativeEvent(type,message,result);
    }
#ifdef LIGHTVIEW_CHECKS
    void postTestEvent(){PostMessageW(reinterpret_cast<HWND>(winId()),WM_HOTKEY,activeId,0);}
#endif
};

class KeySettings:public QDialog {
public:
    QKeySequenceEdit *input;
    QString problem;
    Button *applyBtn;
    KeySettings(QWidget *parent,CaptureKey &binding):QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint){
        new SettingsDrag(this);
        setFixedSize(442,304);setAttribute(Qt::WA_TranslucentBackground);
        setWindowTitle(uiText("截图快捷键","Capture shortcut"));
        button(this,Close,uiText("关闭","Close"),Round,{376,28,36,36},[this]{reject();});
        input=new QKeySequenceEdit(binding.current,this);
        input->setMaximumSequenceLength(1);input->setFont(lvFont(17,600));
        input->setGeometry(36,118,370,50);
        input->setStyleSheet("QKeySequenceEdit QLineEdit{border:1px solid #dcd8ed;border-radius:13px;background:#f4f2fc;padding:8px 14px;color:#53469d;selection-background-color:#6552c6;selection-color:white;} QKeySequenceEdit QLineEdit:focus{border:1px solid #8f7cec;}");
        if(!binding.ready())problem=uiText("当前快捷键不可用，请重新设置。","Shortcut unavailable. Choose another one.");
        if(binding.temporary)problem=uiText("Ctrl+Shift+A 不可用，点击应用可保存当前备用键。","Ctrl+Shift+A is busy. Apply to keep the fallback.");
        connect(input,&QKeySequenceEdit::keySequenceChanged,this,[this]{problem.clear();update();});
        button(this,None,uiText("恢复默认","Reset"),Soft,{36,216,137,46},[this]{input->setKeySequence(QKeySequence("Ctrl+Shift+A"));});
        applyBtn=button(this,Tick,uiText("应用","Apply"),Filled,{267,216,139,46},[this,&binding]{
            problem=binding.apply(input->keySequence());
            if(problem.isEmpty()){binding.temporary=false;accept();}else update();
        });
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),24);
        box(p,{36,28,40,40},14,lilac);lvIcon(p,Snip,{56,48},21,purple);
        label(p,{89,27,242,42},uiText("截图快捷键","Capture shortcut"),20,ink,600);
        label(p,{37,78,380,30},uiText("单击输入框后按下组合键，隐藏到托盘后仍然有效。","Press a key combination. It also works from the tray."),14,ink);
        label(p,{38,173,371,29},problem.isEmpty()?QString(uiText("可使用 Ctrl、Alt、Shift 组合键或 F 功能键。","Use a modifier with a letter or digit, or an F key.")):problem,13,problem.isEmpty()?muted:danger);
    }
};
}

