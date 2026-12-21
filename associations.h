#pragma once
#include "design.h"
#include <qt_windows.h>
#include <shlwapi.h>
#include <shlobj.h>

namespace ui {
namespace association {
inline QStringList types(){
    static const QStringList result=[]{
        const auto supported=QImageReader::supportedImageFormats();
        QStringList list;
        for(const auto &name:QString("jpg jpeg png webp bmp gif tif tiff svg svgz ico cur tga icns wbmp pbm pgm ppm xbm xpm jfif").split(' '))
            if(supported.contains(name.toLatin1()))list<<name;
        return list;
    }();
    return result;
}
inline bool isDefault(const QString &ext){
    auto suffix=("."+ext).toStdWString();
    wchar_t result[32768];DWORD size=DWORD(std::size(result));
    if(AssocQueryStringW(ASSOCF_NOTRUNCATE,ASSOCSTR_EXECUTABLE,suffix.c_str(),L"open",result,&size)!=S_OK)return false;
    return QFileInfo(QString::fromWCharArray(result))==QFileInfo(QCoreApplication::applicationFilePath());
}
inline QString prog(const QString &ext){return "LightView.Image."+ext;}
inline const QString caps="LightView/Capabilities/";
// Stable registry key used by previous versions, independent of the display name.
inline const QString title=QStringLiteral("轻览 LightView");
inline QStringList registered(QSettings &store){
    QStringList found;
    for(const auto &e:types())if(store.value(caps+"FileAssociations/."+e).toString()==prog(e))found<<e;
    return found;
}
// Only add our application's Open With entries and declared capabilities.
// Windows owns the actual per-user defaults.
inline bool writeSelection(QSettings &store,const QStringList &selected,const QString &path){
    const auto old=registered(store);
    const QString exe="\""+QDir::toNativeSeparators(path)+"\"";
    const QString cmd=exe+" \"%1\"";
    const QString app="Classes/Applications/LightView.exe/";
    if(!selected.isEmpty()){
        store.setValue(caps+"ApplicationName",uiText("轻览","LightView"));
        store.setValue(caps+"ApplicationDescription",uiText("用轻览查看本地图片","Open local images with LightView"));
        store.setValue(caps+"ApplicationIcon",exe+",0");
        store.setValue(app+"FriendlyAppName",uiText("轻览","LightView"));
        store.setValue(app+"shell/open/command/.",cmd);
        store.setValue(app+"DefaultIcon/.",exe+",0");
    }
    for(const auto &ext:types()){
        const QString id=prog(ext),base="Classes/"+id+"/";
        const QString mapping=caps+"FileAssociations/."+ext;
        const QString open="Classes/."+ext+"/OpenWithProgids/"+id;
        const QString supported=app+"SupportedTypes/."+ext;
        if(selected.contains(ext)){
            store.setValue(base+".",uiText("轻览 ","LightView ")+ext.toUpper()+uiText(" 图片"," image"));
            store.setValue(base+"DefaultIcon/.",exe+",0");
            store.setValue(base+"shell/open/command/.",cmd);
            store.setValue(base+"Application/ApplicationName",uiText("轻览","LightView"));
            store.setValue(base+"Application/ApplicationIcon",exe+",0");
            store.setValue(supported,QStringLiteral(""));
            store.setValue(open,QStringLiteral(""));
            store.setValue(mapping,id);
        }else if(old.contains(ext)){
            store.remove(mapping);store.remove(open);store.remove(supported);
        }
    }
    if(!selected.isEmpty())store.setValue("RegisteredApplications/"+title,"Software\\LightView\\Capabilities");
    else if(!old.isEmpty())store.remove("RegisteredApplications/"+title);
    store.sync();
    return store.status()==QSettings::NoError;
}
inline bool windows11(){return QOperatingSystemVersion::current().microVersion()>=22000;}
inline bool launchSettings(){
    QString url="ms-settings:defaultapps";
    if(windows11())url+="?registeredAppUser="+QString::fromLatin1(QUrl::toPercentEncoding(title));
    auto uri=url.toStdWString();
    return INT_PTR(ShellExecuteW(nullptr,L"open",uri.c_str(),nullptr,nullptr,SW_SHOWNORMAL))>32;
}
}

class FormatOption:public QAbstractButton {
public:
    bool active=false;
    FormatOption(QWidget *parent,QString e):QAbstractButton(parent){
        setText(e);setCheckable(true);setFocusPolicy(Qt::StrongFocus);setAttribute(Qt::WA_Hover);
        setAccessibleName(e.toUpper());
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        const bool focus=hasFocus()&&testAttribute(Qt::WA_KeyboardFocusChange);
        const QColor accent=active?QColor("#167158"):purple;
        const QColor bg=active?QColor("#def4eb"):isChecked()?lilac:underMouse()?QColor("#efedf9"):QColor("#f2f1f9");
        box(p,QRectF(rect()).adjusted(1,1,-1,-1),12,bg,focus?purple:isChecked()?accent.lighter(172):QColor(Qt::transparent));
        box(p,QRectF(11,13,16,16),5,isChecked()?accent:QColor(Qt::white),isChecked()?accent:QColor("#aba8c1"));
        if(isChecked())lvIcon(p,Tick,{19,21},14,Qt::white);
        label(p,{35,0,width()-36,42},text().toUpper(),13,isChecked()?accent:ink,600);
    }
};
class FormatDialog:public QDialog {
public:
    QVector<FormatOption*> options;
    Button *applyButton=nullptr,*selectButton=nullptr;
    QString status;
    bool failure=false;
    int footer;
    QSettings registry;
    std::function<bool(QString)> query=association::isDefault;
    std::function<bool()> launch=association::launchSettings;
    explicit FormatDialog(QWidget *parent,QString mockPath={}):
        QDialog(parent,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint),
        registry(mockPath.isEmpty()?QStringLiteral("HKEY_CURRENT_USER\\Software"):mockPath,
                 mockPath.isEmpty()?QSettings::NativeFormat:QSettings::IniFormat){
        new SettingsDrag(this);
        setAttribute(Qt::WA_TranslucentBackground);setWindowTitle(uiText("默认看图软件","Default image viewer"));
        registry.setFallbacksEnabled(false);
        const auto types=association::types();
        footer=124+48*((types.size()+3)/4);
        setFixedSize(516,footer+182);
        button(this,Close,uiText("关闭","Close"),Round,{451,29,36,36},[this]{reject();});
        selectButton=button(this,None,uiText("全选","Select all"),Soft,{386,77,94,36},[this]{
            bool select=!allChecked();
            for(auto b:options)if(!b->active)b->setChecked(select);
            edited();
        });
        const auto old=association::registered(registry);
        for(int i=0;i<types.size();++i){
            auto b=new FormatOption(this,types[i]);options<<b;
            b->setGeometry(36+113*(i%4),123+48*(i/4),105,42);
            b->setChecked(old.contains(types[i]));
            connect(b,&QAbstractButton::clicked,this,[this]{edited();});
        }
        button(this,None,uiText("完成","Done"),Soft,{213,footer+100,116,46},[this]{accept();});
        applyButton=button(this,Tick,uiText("应用","Apply"),Filled,{340,footer+100,140,46},[this]{apply();});
        refresh();
    }
    QStringList selected()const{
        QStringList result;
        for(auto b:options)if(b->isChecked())result<<b->text();
        return result;
    }
    bool allChecked()const{return selected().size()==options.size();}
    void sync(){
        selectButton->setText(allChecked()?uiText("取消全选","Clear all"):uiText("全选","Select all"));
        bool enabled=!selected().isEmpty()||!association::registered(registry).isEmpty();
        applyButton->setEnabled(enabled);applyButton->setCursor(enabled?Qt::PointingHandCursor:Qt::ArrowCursor);
        update();
    }
    void edited(){failure=false;status.clear();sync();}
    void refresh(){
        for(auto b:options){
            b->active=query(b->text());
            if(b->active)b->setChecked(true);
            b->setEnabled(!b->active);b->setCursor(b->active?Qt::ArrowCursor:Qt::PointingHandCursor);
            b->setAccessibleDescription(b->active?uiText("已是默认应用","Already the default"):"");
            b->update();
        }
        sync();
    }
    void apply(){
        refresh();
        auto list=selected();
        failure=!association::writeSelection(registry,list,QCoreApplication::applicationFilePath());
        if(failure){status=uiText("无法注册所选格式，请检查当前账户的写入权限。","Could not register formats. Check write permissions.");update();return;}
        if(registry.format()==QSettings::NativeFormat)
            SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,nullptr,nullptr);
        if(list.isEmpty())status=uiText("已清除待设置的格式。","Pending format selections cleared.");
        else {
            bool pending=false;
            for(auto b:options)pending|=b->isChecked()&&!b->active;
            if(pending&&!launch()){
                failure=true;status=uiText("未能打开系统设置，请手动前往 Windows 的「默认应用」。","Open Default apps in Windows Settings manually.");
            }else status.clear();
        }
        sync();
    }
    void changeEvent(QEvent *e)override{
        QDialog::changeEvent(e);
        if(e->type()==QEvent::ActivationChange&&isActiveWindow()&&applyButton)refresh();
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),26);
        box(p,{36,30,40,40},14,lilac);lvIcon(p,Photo,{56,50},22,purple);
        label(p,{89,29,340,41},windowTitle(),21,ink,600);
        int active=0;for(auto b:options)if(b->active)++active;
        label(p,{38,77,174,36},QString(uiText("图片格式   ·   已选 %1 项","Formats   ·   %1 selected")).arg(selected().size()),14,ink,500);
        label(p,{215,77,165,36},QString(uiText("绿色为已默认 (%1)","Green = default (%1)")).arg(active),13,QColor("#167158"));
        box(p,{36,qreal(footer+8),444,76},15,pale);
        const QString info=association::windows11()?uiText("在系统设置中，逐项选择「轻览」。","Choose LightView for each file type in Windows Settings."):uiText("在「默认应用」中选「按应用设置默认值」→「轻览」→「管理」。","Default apps → Set defaults by app → LightView → Manage");
        QString instruction=status;
        if(instruction.isEmpty())instruction=active>0&&active==selected().size()?uiText("所选格式均已默认使用轻览。","LightView is the default for all selected formats."):uiText("点击「应用」后，在 Windows 中确认所选格式。","Click Apply, then confirm the formats in Windows.");
        label(p,{50,footer+17,418,25},instruction,14,failure?danger:ink,500);
        label(p,{50,footer+43,418,25},info,12,muted);
    }
};
}
