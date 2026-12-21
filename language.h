#pragma once
#include <QtWidgets>

namespace ui {
enum LanguageMode { SystemLanguage, Chinese, English };
inline int languageMode=SystemLanguage;
inline bool english=false;
inline QString uiText(const char *zh,const char *en){
    return QString::fromUtf8(english?en:zh);
}
inline void setLanguage(int mode){
    languageMode=mode==Chinese||mode==English?mode:SystemLanguage;
    const auto system=QLocale::system();
    const auto first=system.uiLanguages().value(0,system.name());
    english=languageMode==English||(languageMode==SystemLanguage&&!first.startsWith("zh",Qt::CaseInsensitive));
    static auto *chinese=new QTranslator(qApp);
    static bool installed=false;
    if(english&&installed){
        qApp->removeTranslator(chinese);
        installed=false;
    }else if(!english&&!installed){
        if(chinese->isEmpty()&&!chinese->load(":/qtbase_zh_CN.qm"))
            qFatal("Failed to load embedded Qt translations");
        installed=qApp->installTranslator(chinese);
    }
    QLocale::setDefault(QLocale(english?"en_US":"zh_CN"));
    qApp->setApplicationDisplayName(uiText("轻览","LightView"));
}
// Long-lived menus and controls follow changes without recreating windows.
template<class F> inline void onLanguageChanged(QObject *owner,F update){
    QObject::connect(qApp,&QGuiApplication::applicationDisplayNameChanged,owner,update);
    update();
}
struct Caption {
    QString zh,en;
    Caption(QString value):zh(value),en(value){}
    Caption(const char *chinese,const char *english):zh(QString::fromUtf8(chinese)),en(QString::fromUtf8(english)){}
    QString text()const{return english?en:zh;}
};

// Qt refreshes sidebar names asynchronously from the filesystem. Render the
// localized alias on every paint, leaving all directory and URL data alone.
class PlaceDelegate final : public QStyledItemDelegate {
    QFileDialog *dialog;
    const QHash<QUrl,QString> names={
        {QUrl("file:"),uiText("我的电脑","My Computer")},
        {QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)),uiText("桌面","Desktop")},
        {QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)),uiText("图片","Pictures")},
        {QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)),uiText("文档","Documents")}
    };
public:
    PlaceDelegate(QFileDialog *picker,QListView *view):QStyledItemDelegate(view),dialog(picker){}
    void initStyleOption(QStyleOptionViewItem *option,const QModelIndex &index)const override{
        QStyledItemDelegate::initStyleOption(option,index);
        const auto url=dialog->sidebarUrls().value(index.row());
        option->text=names.value(url,option->text);
    }
};
inline void localizePlaces(QFileDialog *dialog){
    if(auto side=dialog->findChild<QListView*>("sidebar")){
        side->setMinimumWidth(156);
        auto delegate=new PlaceDelegate(dialog,side);
        side->setItemDelegate(delegate);
        const auto urls=dialog->sidebarUrls();
        for(int i=0;i<urls.size();++i){
            const auto index=side->model()->index(i,0);
            QStyleOptionViewItem option;
            delegate->initStyleOption(&option,index);
            side->model()->setData(index,option.text,Qt::AccessibleTextRole);
        }
    }
}
}
