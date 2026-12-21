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
    enum State { Checking, Current, Available, Downloading, Paused, Ready, Preparing, Restarting, Failed };
    static constexpr int Background=42;
    State state=Checking;
    Release latest;
    QString current=qApp->applicationVersion(),destination=install::downloads();
    std::function<void(UpdateDialog&)> installRequested;
    std::function<void()> stateChanged;
    QString filePath,headline,detail;
    Button *primary,*secondary;
    RememberChoice *skip,*manualOnly;
    QPlainTextEdit *changes;
    QSettings *prefs=nullptr;
    std::function<void(const Release &)> backgroundResult;
    QNetworkAccessManager network;
    QNetworkReply *active=nullptr;
    QByteArray manifest;
    std::unique_ptr<QFile> temp;
    QCryptographicHash hash{QCryptographicHash::Sha256};
    qint64 received=0;
    static constexpr int maxRetries=5;
    int retries=0;
    QTimer retryTimer,statsTimer;
    QElapsedTimer clock;
    QList<QPair<qint64,qint64>> samples;
    double speed=0;
    bool retryDownload=false,automatic=false;

    explicit UpdateDialog(QWidget *owner,QSettings *config=nullptr):QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint),prefs(config){
        setAttribute(Qt::WA_TranslucentBackground);
        setFixedSize(460,299);
        setWindowTitle(uiText("检查更新","Check for updates"));
        new SettingsDrag(this);
        button(this,Close,Caption("关闭","Close"),Round,{392,30,36,36},[this]{reject();});
        skip=new RememberChoice(this,Caption("此版本不再提示","Don't remind me about this version"));
        skip->setGeometry(30,307,392,37);
        manualOnly=new RememberChoice(this,Caption("不再提示更新，仅手动检查","Only check for updates manually"));
        manualOnly->setGeometry(30,345,392,37);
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
            if(state==Available||state==Ready||state==Paused){reject();return;}
            if(state==Checking||state==Downloading){reject();return;}
            QDesktopServices::openUrl(QUrl(Release::base()+(latest.version.isEmpty()?"latest":"tag/v"+latest.version)));
        });
        primary=button(this,None,uiText("检查更新","Check for updates"),Filled,{217,217,207,46},[this]{
            if(state==Downloading)QDialog::done(Background);
            else if(state==Ready){
                if(!installRequested)return;
                setState(Preparing);
                installRequested(*this);
            }
            else if(state==Available||state==Paused)download();
            else if(state==Failed&&retryDownload)download();
            else if(state==Failed)check();
            else if(state==Current)accept();
        });
        connect(manualOnly,&QCheckBox::clicked,this,[this](bool manual){
            if(!prefs)return;
            prefs->setValue("updates/checkOnStartup",!manual);
            prefs->sync();
            updateReminderControls();
        });
        retryTimer.setSingleShot(true);
        connect(&retryTimer,&QTimer::timeout,this,&UpdateDialog::requestArchive);
        statsTimer.setInterval(500);
        connect(&statsTimer,&QTimer::timeout,this,&UpdateDialog::refreshStats);
        setState(Checking);
    }
    ~UpdateDialog()override{stop();}
    void discardFile(){
        if(temp)temp->remove();
        temp.reset();
    }
    void stop(){
        retryTimer.stop();
        statsTimer.stop();
        if(auto reply=std::exchange(active,nullptr)){
            reply->disconnect(this);
            if(reply->isRunning())reply->abort();
            reply->deleteLater();
        }
        // A verified package survives "Later" and an application restart.
        if(!filePath.isEmpty()&&state!=Ready)discardFile();
        temp.reset();filePath.clear();
    }
    void done(int result)override{
        if(state==Preparing||state==Restarting)return;
        if(state==Paused){QDialog::done(result);return;}
        if(state==Downloading){
            stop();setState(Paused);QDialog::done(result);return;
        }
        if(prefs&&(state==Available||state==Ready)){
            if(skip->isChecked())prefs->setValue("updates/skippedVersion",latest.version);
            else if(prefs->value("updates/skippedVersion").toString()==latest.version)
                prefs->remove("updates/skippedVersion");
            prefs->sync();
        }
        if(state!=Ready)stop();
        QDialog::done(result);
    }
    void updateReminderControls(){
        skip->setEnabled(!manualOnly->isChecked());
        if(state==Ready)return;
        secondary->setText(manualOnly->isChecked()?uiText("关闭","Close"):uiText("稍后提醒","Remind me later"));
        secondary->setAccessibleName(secondary->text());
    }
    void setState(State next,QString error={}){
        const bool changed=state!=next;
        state=next;
        if(backgroundResult&&state!=Checking){
            auto notify=std::move(backgroundResult);
            backgroundResult=nullptr;
            notify(state==Available?latest:Release{});
            return;
        }
        const bool offer=state==Available;
        const bool releasePage=offer||state==Ready;
        const auto center=geometry().center();
        const bool transfer=state==Downloading;
        setFixedSize(460,releasePage?470:transfer?343:299);
        if(isVisible())constrain(this,center-rect().center(),screen());
        primary->move(217,height()-82);secondary->move(36,height()-82);
        changes->setVisible(releasePage);skip->setVisible(releasePage);manualOnly->setVisible(releasePage);
        if(releasePage){
            changes->setPlainText(latest.notes());
            changes->verticalScrollBar()->setValue(0);
            skip->setChecked(prefs&&prefs->value("updates/skippedVersion").toString()==latest.version);
            manualOnly->setChecked(prefs&&!prefs->value("updates/checkOnStartup",true).toBool());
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
            detail=uiText("可在后台下载，安装前会再次询问。","Download in the background. Confirm before installing.");
            action=uiText("立即更新","Update now");break;
        case Downloading:
            headline=uiText("正在下载版本 ","Downloading version ")+latest.version;
            detail=uiText("后台下载时可正常看图和截图，安装前会询问。","Keep viewing and capturing. Confirm before installing.");
            action=uiText("后台下载","Run in background");break;
        case Paused:
            headline=uiText("下载已暂停","Download paused");
            detail=progressText()+"\n"+uiText("已保留进度，可以继续下载。","Your progress has been saved.");
            action=uiText("继续下载","Resume download");break;
        case Ready:
            headline=uiText("版本 %1 已下载并校验","Version %1 is ready").arg(latest.version);
            detail=uiText("是否立即安装？重启后会恢复设置、图片和贴图。","Install now? Your settings, image and pins will be restored.");
            action=uiText("立即安装","Install now");break;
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
        secondary->setText(state==Ready?uiText("稍后安装","Later"):state==Paused?uiText("关闭","Close"):
                           transfer?uiText("暂停下载","Pause download"):offer?uiText("稍后提醒","Remind me later"):
                           busy?uiText("取消","Cancel"):uiText("版本说明","Release notes"));
        secondary->setAccessibleName(secondary->text());
        if(releasePage)updateReminderControls();
        primary->setText(action);primary->setAccessibleName(action);primary->setEnabled(transfer||!busy);
        primary->setAccessibleDescription(headline+" "+detail);
        update();
        if(changed&&stateChanged)stateChanged();
    }
    void refreshLanguage(){
        setWindowTitle(uiText("检查更新","Check for updates"));
        changes->setAccessibleName(uiText("本次更新内容","What's new"));
        changes->setFont(lvFont(14));
        setState(state,uiText("更新中断，请重试。","Update interrupted. Please retry."));
    }
    void fail(QString message){stop();setState(Failed,message);}
    void fileError(){
        fail(uiText("无法读写更新文件，请检查软件目录权限和磁盘空间。","Check free space and write access to the app folder."));
    }
    void check(){
        stop();latest={};manifest.clear();received=0;retryDownload=false;automatic=false;
        setState(Checking);
        request(QUrl(Release::base()+"latest/download/LightView-update.json"));
    }
    void readManifest(){
        latest=Release::parse(manifest);
        if(latest.version.isEmpty()){
            fail(uiText("版本信息无效，请稍后重试或查看版本说明。","Invalid release information. Retry later or open the release notes."));
            return;
        }
        if(!latest.newerThan(current)){setState(Current);return;}
        // A startup probe only reports metadata. The persistent task owns the file.
        if(!backgroundResult&&shouldAutoDownload(latest)){
            startAutomatic(latest);
            return;
        }
        setState(Available);
    }
    bool shouldAutoDownload(const Release &release)const{
        return prefs&&prefs->value("updates/autoDownload",false).toBool()
            &&release.version!=prefs->value("updates/skippedVersion").toString();
    }
    void startAutomatic(Release release){
        if(isVisible())QDialog::done(Background);
        latest=std::move(release);
        automatic=true;
        if(startFile())requestArchive();
    }
    void resetStats(){
        clock.start();samples={{0,received}};speed=0;
    }
    QString sizeText(double bytes)const{
        if(bytes>=1000000)return QString::number(bytes/1000000.,'f',2)+" MB";
        if(bytes>=1000)return QString::number(bytes/1000.,'f',1)+" KB";
        return QString::number(qRound64(bytes))+" B";
    }
    QString timeLeft()const{
        if(speed<1)return uiText("估算中…","Estimating…");
        auto secs=qCeil((latest.size-received)/speed);
        if(secs>=3600)return uiText("%1 小时 %2 分","%1 h %2 min").arg(secs/3600).arg(secs/60%60);
        if(secs>=60)return uiText("%1 分 %2 秒","%1 min %2 s").arg(secs/60).arg(secs%60);
        return uiText("%1 秒","%1 s").arg(secs);
    }
    QString statusLine()const{
        if(retryTimer.isActive()){
            const int left=(retryTimer.remainingTime()+999)/1000;
            return uiText("连接中断，%1 秒后重试（%2/%3）","Interrupted. Retrying in %1 s (%2/%3)").arg(left).arg(retries).arg(maxRetries);
        }
        return detail;
    }
    void refreshStats(){
        const auto ms=clock.elapsed();
        samples.append({ms,received});
        while(samples.size()>1&&samples[1].first<=ms-5000)samples.removeFirst();
        const auto span=ms-samples.first().first;
        speed=span>=250&&!retryTimer.isActive()?1000.*(received-samples.first().second)/span:0;
        primary->setAccessibleDescription(headline+" "+progressText()+" "+sizeText(speed)+"/s "+timeLeft()+" "+statusLine());
        update();
    }
    QString progressText()const{
        return sizeText(received)+" / "+sizeText(latest.size)+"   "+QString::number(received*100/qMax<qint64>(1,latest.size))+"%";
    }
    bool resetPartial(){
        if(!temp->resize(0)||!temp->seek(0)){fileError();return false;}
        hash.reset();received=0;resetStats();
        return true;
    }
    bool startFile(){
        stop();retries=0;retryDownload=false;
        if(destination.isEmpty()||!QDir().mkpath(destination)||!install::safeFile(destination)){fileError();return false;}
        QDir cache(destination);
        const auto name="LightView-"+latest.version+"-"+QString::fromLatin1(latest.sha256.toHex())+".part";
        const auto path=cache.filePath(name);
        if(!install::safeFile(path)){fileError();return false;}
        install::cleanDownloads(destination,name);
        temp=std::make_unique<QFile>(path);
        if(!temp->open(QIODevice::ReadWrite)){fileError();return false;}
        // Rebuild the digest from disk instead of trusting a saved offset.
        hash.reset();received=temp->size();
        if(received>latest.size){
            if(!resetPartial())return false;
        }else if(received&&(!hash.addData(temp.get())||temp->pos()!=received)){
            fileError();return false;
        }
        if(received==latest.size&&hash.result()!=latest.sha256&&!resetPartial())return false;
        resetStats();setState(Downloading);statsTimer.start();return true;
    }
    void download(){
        automatic=false;
        if((state==Available||state==Paused||retryDownload)&&startFile())requestArchive();
    }
    void requestArchive(){
        if(state!=Downloading||!temp)return;
        if(received==latest.size){finishFile();return;}
        resetStats();
        if(received)detail=uiText("正在续传，下载完成后会询问是否安装。","Resuming. You’ll be asked before installation.");
        refreshStats();
#ifdef LIGHTVIEW_CHECKS
        if(testArchive.isValid()){request(testArchive);return;}
#endif
        request(latest.archive());
    }
    void interrupted(int retryAfter=0){
        if(!temp||!temp->flush()){fileError();return;}
        if(retries>=maxRetries||retryAfter>300){
            retryDownload=true;
            fail(uiText("下载中断，进度已保留。请稍后点击“重试”继续下载。",
                        "Download interrupted. Progress saved. Choose Retry later to resume."));return;
        }
        int seconds=qMax(retryAfter,2<<retries);
        ++retries;
        retryTimer.start(seconds*1000);refreshStats();
    }
    void receive(const QByteArray &chunk){
        if(chunk.isEmpty())return;
        if(received+chunk.size()>(state==Checking?16384:latest.size)){
            discardFile();
            fail(uiText("收到的数据过大，已停止下载。","Response exceeds the expected size. Download stopped."));return;
        }
        if(state==Checking){manifest+=chunk;received+=chunk.size();return;}
        if(!temp||temp->write(chunk)!=chunk.size()){fileError();return;}
        received+=chunk.size();hash.addData(chunk);
    }
    void finishFile(){
        if(received!=latest.size||hash.result()!=latest.sha256){
            discardFile();
            fail(uiText("文件大小或校验值不符，已丢弃下载文件。","Size or checksum mismatch. The download was discarded."));return;
        }
        if(!temp->flush()){fileError();return;}
        filePath=temp->fileName();
        temp->close();statsTimer.stop();retryTimer.stop();
        setState(Ready);
    }
#ifdef LIGHTVIEW_CHECKS
    QUrl testArchive;
    inline static std::function<void(UpdateDialog&,const QUrl &)> simulateRequest;
#endif
    static bool validRange(const QByteArray &range,qint64 offset,qint64 size){
        return range=="bytes "+QByteArray::number(offset)+"-"+QByteArray::number(size-1)+"/"+QByteArray::number(size);
    }
    void readBody(QNetworkReply *reply){
        if(reply!=active||!reply->bytesAvailable())return;
        const auto status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto bytes=reply->readAll();
        if(status!=200&&(status!=206||state!=Downloading))return;
        if(state==Downloading&&!reply->property("bodyStarted").toBool()){
            // Only append to a cache when the returned range matches exactly.
            if(status==206&&!validRange(reply->rawHeader("Content-Range"),received,latest.size)){
                fail(uiText("续传位置不匹配，已停止下载。","Invalid resume offset. Download stopped."));return;
            }
            if(status==200&&received&&!resetPartial())return;
            reply->setProperty("bodyStarted",true);
        }
        receive(bytes);
    }
    static bool transient(int code,QNetworkReply::NetworkError error){
        if(error==QNetworkReply::SslHandshakeFailedError)return false;
        if(code>=400)return code==408||code==429||code>=500;
        return error==QNetworkReply::TimeoutError||error==QNetworkReply::TemporaryNetworkFailureError||
               error==QNetworkReply::RemoteHostClosedError||error==QNetworkReply::OperationCanceledError||
               error==QNetworkReply::HostNotFoundError||error==QNetworkReply::ConnectionRefusedError||
               error==QNetworkReply::UnknownNetworkError||error==QNetworkReply::NetworkSessionFailedError||
               error==QNetworkReply::ProxyTimeoutError||error==QNetworkReply::ProxyConnectionClosedError;
    }
    void request(const QUrl &url,int redirects=0){
#ifdef LIGHTVIEW_CHECKS
        if(simulateRequest){simulateRequest(*this,url);return;}
#endif
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::UserAgentHeader,"LightView/"+qApp->applicationVersion());
        req.setRawHeader("Cache-Control","no-cache");
        if(state==Downloading){
            req.setRawHeader("Accept-Encoding","identity");
            if(received)req.setRawHeader("Range","bytes="+QByteArray::number(received)+"-");
        }
        req.setTransferTimeout(state==Downloading?60000:30000);
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
        auto reply=active=network.get(req);
        reply->setReadBufferSize(256*1024);
        connect(reply,&QIODevice::readyRead,this,[this,reply]{readBody(reply);});
        connect(reply,&QNetworkReply::finished,this,[this,reply,redirects]{
            readBody(reply);
            if(active!=reply)return;
            active=nullptr;reply->deleteLater();
            const auto code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if(code>=300&&code<400){
                const auto target=reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
                const auto to=reply->url().resolved(target);
                if(!target.isEmpty()&&redirects<5&&Release::trusted(to))request(to,redirects+1);
                else fail(uiText("下载地址异常，已停止更新。","Unexpected download host. Update stopped."));
                return;
            }
            if(state==Downloading){
                if(code==416&&received){if(resetPartial())interrupted();return;}
                if((code==200||code==206)&&received==latest.size&&reply->error()==QNetworkReply::NoError){
                    finishFile();return;
                }
                if(transient(code,reply->error())||((code==200||code==206)&&reply->error()==QNetworkReply::NoError)){
                    interrupted(reply->rawHeader("Retry-After").toInt());return;
                }
            }else if(state==Checking&&code==200&&reply->error()==QNetworkReply::NoError){
                readManifest();return;
            }
            fail(uiText("无法从 GitHub 获取更新，请检查网络后重试，或打开版本说明手动下载。",
                        "Could not reach GitHub. Check your connection or open the release notes to download manually."));
        });
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);surface(p,rect(),26);
        box(p,{36,30,40,40},14,lilac);lvIcon(p,state==Restarting||state==Current||state==Ready?Tick:Info,{56,50},22,purple);
        label(p,{88,27,280,26},windowTitle(),19,ink,600);
        label(p,{89,53,280,19},uiText("当前版本 ","Current version ")+current,12,muted);
        if(state==Available||state==Ready){
            box(p,{35,84,390,192},18,pale);
            label(p,{50,94,273,27},headline,16,ink,600);
            label(p,{322,94,88,27},QString("%1 MB").arg(latest.size/1000000.,0,'f',1),13,purple,600,Qt::AlignRight|Qt::AlignVCenter);
            label(p,{50,122,360,23},uiText("本次更新内容","What's new"),13,purple,600);
            label(p,{39,280,380,26},detail,13,muted);
            return;
        }
        if(state==Downloading){
            box(p,{35,84,390,129},18,pale);
            const auto ratio=qBound(0.,double(received)/qMax<qint64>(1,latest.size),1.);
            const int right=Qt::AlignRight|Qt::AlignVCenter;
            label(p,{51,94,280,26},headline,16,ink,600);
            label(p,{339,94,69,26},QString::number(int(ratio*100))+"%",16,purple,600,right);
            box(p,{52,130,356,8},4,lilac);
            if(ratio>0)box(p,{52,130,qMax(8.,356*ratio),8},4,purple);
            label(p,{51,148,190,24},sizeText(received)+" / "+sizeText(latest.size),14,ink,500);
            label(p,{248,148,160,24},sizeText(speed)+"/s",14,purple,600,right);
            label(p,{51,177,159,23},uiText("预计剩余时间","Time remaining"),13,muted);
            label(p,{213,177,195,23},retryTimer.isActive()?uiText("等待重试","Waiting to retry"):timeLeft(),13,ink,500,right);
            label(p,{38,219,384,30},statusLine(),13,retryTimer.isActive()?purple:muted);
            return;
        }
        box(p,{35,84,390,119},18,pale);
        label(p,{50,93,359,27},headline,16,state==Failed?danger:ink,600);
        p.setFont(lvFont(14));p.setPen(muted);
        p.drawText(QRect(50,122,360,74),Qt::TextWordWrap|Qt::AlignTop,detail);
    }
};
}
