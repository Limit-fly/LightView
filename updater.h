#pragma once
#include "design.h"
#include "install.h"
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <memory>

namespace ui {
struct Release {
    QString version;
    qint64 size=0;
    QByteArray sha256;
    QString chineseNotes,englishNotes;
    QString notes()const{
        const QString &text=english?englishNotes:chineseNotes;
        return text.isEmpty()?uiText("此版本没有提供更新说明。","No release notes were provided for this version."):text;
    }
    static QString base(){return "https://github.com/Limit-fly/LightView/releases/";}
    QUrl archive()const{return QUrl(base()+"download/v"+version+"/LightView-win64.zip");}
    static Release parse(const QByteArray &bytes){
        const auto data=QJsonDocument::fromJson(bytes).object();
        const QString version=data.value("version").toString();
        const QString hash=data.value("sha256").toString();
        const auto size=data.value("size").toInteger();
        static const QRegularExpression validVersion(R"(\A(?:0|[1-9]\d{0,5})(?:\.(?:0|[1-9]\d{0,5})){2}\z)");
        static const QRegularExpression digest(R"(\A[0-9a-fA-F]{64}\z)");
        if(!validVersion.match(version).hasMatch()||!digest.match(hash).hasMatch()||
           size<=0||size>256*1024*1024)return {};
        const auto notes=data.value("notes").toObject();
        return {version,size,QByteArray::fromHex(hash.toLatin1()),
                notes.value("zh_CN").toString().trimmed(),notes.value("en").toString().trimmed()};
    }
    bool newerThan(const QString &current)const{
        return QVersionNumber::fromString(version)>QVersionNumber::fromString(current);
    }
    static bool trusted(const QUrl &url){
        return url.scheme()=="https"&&url.userInfo().isEmpty()&&url.port(443)==443&&
            (url.host()=="github.com"||url.host()=="release-assets.githubusercontent.com"||
             url.host()=="objects.githubusercontent.com");
    }
};

class UpdateDialog final:public QDialog {
public:
    enum State { Checking, Current, Available, Downloading, Preparing, Restarting, Failed };
    State state=Checking;
    Release latest;
    QString current=qApp->applicationVersion(),destination=QDir::tempPath();
    std::function<void(UpdateDialog&)> verified;
    QString filePath,headline,detail;
    Button *primary,*secondary;
    RememberChoice *skip;
    QPlainTextEdit *changes;
    QSettings *prefs=nullptr;
    std::function<void(const Release &)> backgroundResult;
    QNetworkAccessManager network;
    QNetworkReply *active=nullptr;
    QByteArray manifest;
    std::unique_ptr<QTemporaryFile> temp;
    QCryptographicHash hash{QCryptographicHash::Sha256};
    qint64 received=0;

    explicit UpdateDialog(QWidget *owner,QSettings *config=nullptr):QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint),prefs(config){
        setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(460,299);
        setWindowTitle(uiText("检查更新","Check for updates"));
        new SettingsDrag(this);
        button(this,Close,uiText("关闭","Close"),Round,{392,30,36,36},[this]{reject();});
        skip=new RememberChoice(this,Caption("此版本不再提示","Don't remind me about this version"));
        skip->setGeometry(30,307,392,37);
        changes=new QPlainTextEdit(this);
        changes->setGeometry(46,149,367,118);
        changes->setReadOnly(true);changes->setFrameShape(QFrame::NoFrame);
        changes->setAccessibleName(uiText("本次更新内容","What's new"));
        changes->setContextMenuPolicy(Qt::NoContextMenu);
        changes->setFont(lvFont(14));
        changes->setStyleSheet("QPlainTextEdit{background:transparent;color:#34314e;}"
            "QScrollBar:vertical{width:7px;background:transparent;}"
            "QScrollBar::handle:vertical{background:#b9b1dd;border-radius:3px;min-height:18px;}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}");
        secondary=button(this,None,uiText("版本说明","Release notes"),Soft,{36,217,171,46},[this]{
            if(state==Available){reject();return;}
            if(state==Checking||state==Downloading){reject();return;}
            QDesktopServices::openUrl(QUrl(Release::base()+(latest.version.isEmpty()?"latest":"tag/v"+latest.version)));
        });
        primary=button(this,None,uiText("检查更新","Check for updates"),Filled,{217,217,207,46},[this]{
            if(state==Available)download();
            else if(state==Failed)check();
            else if(state==Current)accept();
        });
        setState(Checking);
    }
    ~UpdateDialog()override{stop();}
    void stop(){
        if(auto reply=std::exchange(active,nullptr)){
            reply->disconnect(this);
            if(reply->isRunning())reply->abort();
            reply->deleteLater();
        }
        temp.reset();
    }
    void done(int result)override{
        if(state==Preparing||state==Restarting)return;
        if(prefs&&state==Available){
            if(skip->isChecked())prefs->setValue("updates/skippedVersion",latest.version);
            else if(prefs->value("updates/skippedVersion").toString()==latest.version)
                prefs->remove("updates/skippedVersion");
            prefs->sync();
        }
        stop();QDialog::done(result);
    }
    void setState(State next,QString error={}){
        state=next;
        if(backgroundResult&&state!=Checking){
            auto notify=std::move(backgroundResult);
            backgroundResult=nullptr;
            notify(state==Available?latest:Release{});
            return;
        }
        const bool offer=state==Available;
        const auto center=geometry().center();
        setFixedSize(460,offer?432:299);
        if(isVisible())constrain(this,center-rect().center(),screen());
        primary->move(217,offer?350:217);secondary->move(36,offer?350:217);
        changes->setVisible(offer);skip->setVisible(offer);
        if(offer){
            changes->setPlainText(latest.notes());
            skip->setChecked(prefs&&prefs->value("updates/skippedVersion").toString()==latest.version);
        }
        const bool committing=state==Preparing||state==Restarting;
        const bool busy=state==Checking||state==Downloading||committing;
        secondary->setEnabled(!committing);
        for(auto child:findChildren<QAbstractButton*>())if(child!=primary&&child!=secondary)child->setEnabled(!committing);
        QString action;
        switch(state){
        case Checking:
            headline=uiText("正在检查新版本…","Checking for updates…");
            detail=uiText("正在读取 GitHub 上的最新正式版信息。","Looking up the latest stable release on GitHub.");
            action=uiText("检查中…","Checking…");break;
        case Current:
            headline=uiText("已是最新版本","You’re up to date");
            detail=uiText("没有比当前版本更新的正式版。","No newer stable release is available.");
            action=uiText("完成","Done");break;
        case Available:
            headline=uiText("发现新版本 ","New version available   ")+latest.version;
            detail=uiText("更新后自动重启，保留设置和贴图。","Restarts automatically and keeps settings and pins.");
            action=uiText("立即更新","Update now");break;
        case Downloading:
            headline=uiText("正在下载版本 ","Downloading version ")+latest.version;
            detail=uiText("下载完成后将自动校验、安装并重启。","LightView will verify the download, install it and restart.");
            action=uiText("下载中…","Downloading…");break;
        case Preparing:
            headline=uiText("正在准备安装…","Preparing the update…");
            detail=uiText("正在解压并核对新版文件，请稍候。","Extracting and checking the new files. Please wait.");
            action=uiText("解压中…","Extracting…");break;
        case Restarting:
            headline=uiText("即将自动重启","Restarting shortly");
            detail=uiText("正在保存设置和桌面贴图。更新后将自动重新打开轻览。","Saving settings and pins. LightView will reopen automatically.");
            action=uiText("安装中…","Installing…");break;
        case Failed:
            headline=uiText("更新未完成","Update unsuccessful");detail=error;
            action=uiText("重试","Retry");break;
        }
        secondary->setText(offer?uiText("稍后提醒","Remind me later"):
                           busy?uiText("取消","Cancel"):uiText("版本说明","Release notes"));
        secondary->setAccessibleName(secondary->text());
        primary->setText(action);primary->setAccessibleName(action);primary->setEnabled(!busy);
        primary->setAccessibleDescription(headline+" "+detail);
        update();
    }
    void fail(QString message){stop();setState(Failed,message);}
    void fileError(){
        fail(uiText("无法写入临时文件，请检查磁盘空间和写入权限。","Check free space and write access to your temporary folder."));
    }
    void check(){
        stop();latest={};manifest.clear();received=0;
        setState(Checking);
        request(QUrl(Release::base()+"latest/download/LightView-update.json"));
    }
    void readManifest(){
        latest=Release::parse(manifest);
        if(latest.version.isEmpty()){
            fail(uiText("版本信息无效，请稍后重试或查看版本说明。","Invalid release information. Retry later or open the release notes."));
            return;
        }
        setState(latest.newerThan(current)?Available:Current);
    }
    bool startFile(){
        if(destination.isEmpty()||!QDir().mkpath(destination)){fileError();return false;}
        temp=std::make_unique<QTemporaryFile>(QDir(destination).filePath(".LightView-XXXXXX.part"));
        if(!temp->open()){fileError();return false;}
        hash.reset();received=0;setState(Downloading);return true;
    }
    void download(){
        if(state==Available&&startFile())request(latest.archive());
    }
    void receive(const QByteArray &chunk){
        if(chunk.isEmpty())return;
        received+=chunk.size();
        if(received>(state==Checking?16384:latest.size)){
            fail(uiText("收到的数据过大，已停止下载。","Response exceeds the expected size. Download stopped."));return;
        }
        if(state==Checking){manifest+=chunk;return;}
        if(!temp||temp->write(chunk)!=chunk.size()){fileError();return;}
        hash.addData(chunk);update();
    }
    void finishFile(){
        if(received!=latest.size||hash.result()!=latest.sha256){
            fail(uiText("文件大小或校验值不符，已丢弃下载文件。","Size or checksum mismatch. The download was discarded."));return;
        }
        if(!temp->flush()){fileError();return;}
        filePath=temp->fileName();
        temp->close();
        setState(Preparing);
        if(verified)verified(*this);
    }
#ifdef LIGHTVIEW_CHECKS
    inline static std::function<void(UpdateDialog&,const QUrl &)> simulateRequest;
#endif
    void request(const QUrl &url){
#ifdef LIGHTVIEW_CHECKS
        if(simulateRequest){simulateRequest(*this,url);return;}
#endif
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::UserAgentHeader,"LightView/"+qApp->applicationVersion());
        req.setRawHeader("Cache-Control","no-cache");
        req.setTransferTimeout(30000);
        req.setMaximumRedirectsAllowed(5);
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::UserVerifiedRedirectPolicy);
        auto reply=active=network.get(req);
        reply->setReadBufferSize(256*1024);
        connect(reply,&QNetworkReply::redirected,this,[this,reply](const QUrl &to){
            if(Release::trusted(reply->url().resolved(to)))reply->redirectAllowed();
            else fail(uiText("下载地址异常，已停止更新。","Unexpected download host. Update stopped."));
        });
        connect(reply,&QIODevice::readyRead,this,[this,reply]{
            const auto data=reply->readAll();
            if(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()==200)receive(data);
        });
        connect(reply,&QNetworkReply::finished,this,[this,reply]{
            active=nullptr;reply->deleteLater();
            if(reply->error()!=QNetworkReply::NoError||reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()!=200){
                fail(uiText("无法从 GitHub 获取更新，请检查网络后重试，或打开版本说明手动下载。",
                            "Could not reach GitHub. Check your connection or open the release notes to download manually."));return;
            }
            receive(reply->readAll());
            if(state==Checking)readManifest();
            else if(state==Downloading)finishFile();
        });
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),26);
        box(p,{36,30,40,40},14,lilac);lvIcon(p,state==Restarting||state==Current?Tick:Info,{56,50},22,purple);
        label(p,{88,27,280,26},windowTitle(),19,ink,600);
        label(p,{89,53,280,19},uiText("当前版本 ","Current version ")+current,12,muted);
        if(state==Available){
            box(p,{35,84,390,192},18,pale);
            label(p,{50,94,273,27},headline,16,ink,600);
            label(p,{322,94,88,27},QString("%1 MB").arg(latest.size/1000000.,0,'f',1),13,purple,600,Qt::AlignRight|Qt::AlignVCenter);
            label(p,{50,122,360,23},uiText("本次更新内容","What's new"),13,purple,600);
            label(p,{39,280,380,26},detail,13,muted);
            return;
        }
        box(p,{35,84,390,119},18,pale);
        label(p,{50,93,359,27},headline,16,state==Failed?danger:ink,600);
        p.setFont(lvFont(14));p.setPen(muted);
        p.drawText(QRect(50,122,360,48),Qt::TextWordWrap|Qt::AlignTop,detail);
        if(state==Downloading){
            const auto ratio=double(received)/latest.size;
            box(p,{50,170,295,7},3.5,lilac);
            if(ratio>0)box(p,{50,170,295*ratio,7},3.5,purple);
            label(p,{350,158,60,30},QString::number(int(ratio*100))+"%",13,purple,500,Qt::AlignCenter);
        }
    }
};
}
