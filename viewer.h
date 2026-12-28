#pragma once
#include "design.h"
#include "updater.h"
#include "associations.h"
#include "imageinfo.h"
#include "editor.h"
#include "session.h"
#include "capturekey.h"
#include "startup.h"
#include "previews.h"
#include "rotation.h"
#include "imagecopy.h"
#include "navigation.h"

namespace ui {
inline QStringList formats(){
    static QStringList types=[]{
        QStringList out;
        for(const auto &fmt:QImageReader::supportedImageFormats()) if(fmt!="pdf")out<<("*."+QString::fromLatin1(fmt));
        out.removeDuplicates();out.sort();return out;
    }();
    return types;
}
class Viewer:public QWidget {
public:
    QSettings prefs;
    bool startupCheckHandled=false;
    QPointer<UpdateDialog> startupProbe;
    Release pendingUpdate;
    CaptureKey captureKey;
#ifdef LIGHTVIEW_CHECKS
    QImage testDesktop;
#endif
    QSystemTrayIcon tray;
    TrayMenu menu{5,230},imageMenu;
    // One window and network session outlive all transient Settings/About sheets.
    UpdateDialog updateTask{nullptr,&prefs};
    QTimer updateNotice;
    Button *progressItem=nullptr;
    ResizeGrip *grip;
    Button *minus,*closeBtn,*openBtn,*prevBtn,*nextBtn,*previewBtn=nullptr;
    bool previewHint=false;
    Previews previews{this};
    RotationBar rotation{this};
    QFileSystemWatcher folderWatcher;
    QStringList neighbors;
    QString folder;
    int position=-1;
    QHash<int,ImageFrame> nearby;
    QSet<int> loading;
    int navEpoch=0,workers=0,wanted=-1,stepDirection=0;
    qint64 currentBytes=-1;
    QDateTime currentModified;
    QTimer fitTimer;
    QTimer hoverTimer;
    QString filePath,imageName,format;
    QImage picture,cache;
    double zoom=1;
    QPointF pan,originPan;
    QPoint grabAt,originWin;
    bool panning=false,dragging=false,leaving=false,inDialog=false;
    Qt::Edges resizeEdges,hotEdges;
    QRect startFrame,resizeLimits;
    bool customFrame=false,frameHover=false;
    double startZoom=0;
    explicit Viewer(QString config):QWidget(nullptr,Qt::Window|Qt::FramelessWindowHint|Qt::WindowMinimizeButtonHint|Qt::NoDropShadowWindowHint),
        prefs(config,QSettings::IniFormat),tray(qApp->windowIcon()) {
        setLanguage(prefs.value("ui/language",SystemLanguage).toInt());
        onLanguageChanged(this,[this]{
            qApp->setFont(lvFont(14));
            updateTitle();
            updateTrayTip();
            updateTask.refreshLanguage();
            update();
        });
        setAttribute(Qt::WA_TranslucentBackground);setMouseTracking(true);setAcceptDrops(true);
        menu.add(Snip,Caption("截图","Capture screen"),19,[this]{
            // Allow the desktop compositor to remove the popup before grabbing.
            QTimer::singleShot(120,this,&Viewer::startCapture);
        });
        menu.add(Download,Caption("查看下载进度","Download progress"),61,[this]{
            if(!inDialog&&hasUpdateTask())openUpdate();
        });
        progressItem=menu.items.last();
        progressItem->setEnabled(false);
        menu.add(Gear,Caption("设置","Settings"),103,[this]{settings();});
        menu.add(Info,Caption("关于","About"),145,[this]{sheet(About);});
        menu.add(Quit,Caption("退出","Quit"),201,[this]{exitNow();});
        updateNotice.setSingleShot(true);
        connect(&updateNotice,&QTimer::timeout,this,&Viewer::notifyDownload);
        updateTask.stateChanged=[this]{
            progressItem->setEnabled(hasUpdateTask());
            if(!updateTask.isVisible()&&(updateTask.state==UpdateDialog::Ready||updateTask.state==UpdateDialog::Failed))
                updateNotice.start(0);
        };
        updateTask.installRequested=[this](UpdateDialog &dialog){
            QScopedValueRollback<bool> guard(inDialog,true);
            if(!dialog.isModal()){
                dialog.hide();dialog.setModal(true);dialog.show();
            }
            installUpdate(dialog);
        };
        imageMenu.add(Info,Caption("关于图片","Image info"),19,[this]{details();});
        imageMenu.add(Gear,Caption("设置","Settings"),61,[this]{settings();});
        imageMenu.add(Pencil,Caption("编辑","Edit"),117,[this]{edit();});
        connect(&tray,&QSystemTrayIcon::activated,this,[this](QSystemTrayIcon::ActivationReason reason){
            if(inDialog){if(auto w=QApplication::activeModalWidget()){w->raise();w->activateWindow();}return;}
            if(reason==QSystemTrayIcon::Context) menu.popup(QCursor::pos());
            else if(reason==QSystemTrayIcon::Trigger||reason==QSystemTrayIcon::DoubleClick)restore();
        });
        // Qt also registers a visible icon when Explorer finishes starting.
        tray.show();
        closeBtn=button(this,Close,Caption("关闭","Close"),OnImage,{},[this]{close();});
        minus=button(this,Minus,Caption("最小化","Minimize"),OnImage,{},[this]{showMinimized();});
        openBtn=button(this,Folder,Caption("打开图片","Open image"),Filled,{},[this]{choose();});
        prevBtn=button(this,Prev,Caption("上一张","Previous"),OnImage,{},[this]{step(-1);});
        nextBtn=button(this,Next,Caption("下一张","Next"),OnImage,{},[this]{step(1);});
        previewBtn=button(this,Thumbnails,Caption("",""),OnImage,{},[this]{
            updatePreviewTitle();
            syncPreviews();
        });
        previewBtn->setCheckable(true);
        previewBtn->installEventFilter(this);
        rotation.changed=[this](bool live){
            if(picture.isNull())return;
            zoom=fit();pan={};
            // Keep the prepared image while dragging. Only resample once on release.
            if(live)update();else refresh();
        };
        rotation.flipped=[this](Qt::Orientation axis){
            if(axis==Qt::Horizontal)pan.rx()=-pan.x();else pan.ry()=-pan.y();
            update();
        };
        rotation.saveCopy=[this]{saveTransformedCopy();};
        onLanguageChanged(this,[this]{updatePreviewTitle();});
        previews.loadingOriginal=[this](int i){return loading.contains(i);};
        previews.open=[this](int i){
            if(!inDialog)navigate(i,0);
        };
        fitTimer.setSingleShot(true);
        connect(&fitTimer,&QTimer::timeout,this,&Viewer::pumpNavigation);
        grip=new ResizeGrip(this);
        grip->resizeImage=[this](QSize initial,QSize wanted,bool done){
            if(picture.isNull())return;
            customFrame=true;
            const auto avail=screen()->availableGeometry();
            const auto maxSize=QSize(avail.right()+1-x(),avail.bottom()+1-y()).expandedTo({280,156});
            const auto sz=QSizeF(initial);
            const double factor=(wanted.width()*sz.width()+wanted.height()*sz.height())/
                (sz.width()*sz.width()+sz.height()*sz.height());
            double low=qMax(280./sz.width(),156./sz.height());
            double high=qMin(maxSize.width()/sz.width(),maxSize.height()/sz.height());
            auto target=(sz*qBound(qMin(low,high),factor,high)).toSize().expandedTo({280,156});
            resize(target);
            zoom=fit();pan={};refresh(!done);
        };
        connect(&folderWatcher,&QFileSystemWatcher::directoryChanged,this,[this](const QString &dir){
            if(dir==folder){scanFolder(true);pumpNavigation();}
        });
        resize(510,358);syncLayout();
        connect(&hoverTimer,&QTimer::timeout,this,[this]{
            const auto pt=QCursor::pos();
            syncHover((isActiveWindow()||underMouse())?mapFromGlobal(pt):QPoint(-1,-1));
        });
        hoverTimer.setInterval(85);
        shortcuts();
        captureKey.triggered=[this]{startCapture();};
        captureKey.current=QKeySequence::fromString(prefs.value("capture/hotkey","Ctrl+Shift+A").toString(),QKeySequence::PortableText);
        if(captureKey.current.isEmpty())captureKey.current=QKeySequence("Ctrl+Shift+A");
#ifndef LIGHTVIEW_CHECKS
        const QString problem=captureKey.start();
        updateTrayTip();
        if(!problem.isEmpty()){
            QTimer::singleShot(550,this,[this,problem]{
                if(tray.isVisible())tray.showMessage(uiText("轻览 · 快捷键冲突","LightView · Shortcut conflict"),problem,QSystemTrayIcon::Warning,7000);
                else settings();
            });
        }
#endif
    }
    void updateTitle(){
        imageName=QFileInfo(filePath).fileName();
        setWindowTitle(imageName.isEmpty()?uiText("轻览","LightView"):
                       imageName+uiText("  ·  轻览","  ·  LightView"));
    }
    void updateTrayTip(){
        tray.setToolTip(uiText("轻览  ·  截图  ","LightView  ·  Capture  ")+captureKey.description());
    }
    bool canCapture()const{
        if(leaving)return false;
        auto modal=QApplication::activeModalWidget();
        if(!modal)return !inDialog;
        // Allow a nested screenshot above Settings, including its pickers.
        // An editor or installer must never start a second capture.
        for(auto w=modal;w;w=w->parentWidget()){
            if(dynamic_cast<Editor*>(w)||dynamic_cast<UpdateDialog*>(w))return false;
            if(auto d=dynamic_cast<Sheet*>(w);d&&d->page==Settings)return true;
        }
        return false;
    }
    void startCapture(){
        if(!canCapture())return;
        QScopedValueRollback<bool> guard(inDialog,true);
        menu.hide();imageMenu.hide();
        QScreen *monitor=QGuiApplication::screenAt(QCursor::pos());
        if(!monitor)monitor=QGuiApplication::primaryScreen();
        if(!monitor)return;
#ifdef LIGHTVIEW_CHECKS
        QImage frame=testDesktop;
#else
        QImage frame=monitor->grabWindow(0).toImage();
#endif
        if(frame.isNull()){
            tray.showMessage(uiText("轻览","LightView"),uiText("未能读取当前屏幕，请检查屏幕状态后重试。","Cannot capture this display. Check the screen and try again."),QSystemTrayIcon::Warning);
            return;
        }
        frame.setDevicePixelRatio(1);
        Editor shot(nullptr,{},frame,monitor,&prefs);
        shot.setWindowState(Qt::WindowFullScreen);
        QTimer::singleShot(0,&shot,[&shot]{shot.raise();shot.activateWindow();});
        shot.exec();
    }
    void editHotkey(Sheet &d){
        KeySettings dialog(&d,captureKey);
        constrain(&dialog,d.geometry().center()-dialog.rect().center(),d.screen());
        if(dialog.exec()==QDialog::Accepted){
            prefs.setValue("capture/hotkey",captureKey.current.toString(QKeySequence::PortableText));
            prefs.sync();updateTrayTip();
            d.keyButton->detail=captureKey.description();
            d.keyButton->setProperty("conflict",false);d.keyButton->update();
        }
    }
    void shortcuts(){
        auto bind=[this](QKeySequence seq,std::function<void()> action){new QShortcut(seq,this,action);};
        bind(QKeySequence::Open,[this]{choose();});
        bind(QKeySequence(Qt::Key_Left),[this]{step(-1);});
        bind(QKeySequence(Qt::Key_Right),[this]{step(1);});
        bind(QKeySequence(Qt::Key_0),[this]{reset();});
        bind(QKeySequence(Qt::Key_1),[this]{if(!picture.isNull())setZoom(1.,rect().center());});
        bind(QKeySequence("Ctrl+,"),[this]{settings();});
        bind(QKeySequence("Ctrl+E"),[this]{edit();});
        bind(QKeySequence(Qt::Key_F1),[this]{sheet(About);});
    }
    void contextMenuEvent(QContextMenuEvent *e)override{
        if(!inDialog&&!picture.isNull()){
            imageMenu.popup(e->reason()==QContextMenuEvent::Keyboard?geometry().center():e->globalPos(),true);
            e->accept();
        }
    }
    void details(){
        if(picture.isNull()||inDialog)return;
        QScopedValueRollback<bool> guard(inDialog,true);
        ImageInfo d(this,filePath,picture,format,position,neighbors.size(),zoom);
        constrain(&d,geometry().center()-d.rect().center(),screen());d.exec();
    }
    static QImage transformedImage(const QImage &original,const QTransform &transform){
        return transform.isIdentity()?original:original.transformed(transform,Qt::SmoothTransformation);
    }
    QString writeTransformedCopy(const QString &name,const QString &source,const QImage &original,
                                 const QTransform &transform,const CopyFormat &fmt){
        return writeImageCopy(name,source,transformedImage(original,transform),fmt);
    }
    void saveTransformedCopy(){
        if(picture.isNull()||inDialog)return;
        QString error;
        {
            QScopedValueRollback<bool> guard(inDialog,true);
            // A pending navigation may finish while the file dialog is open.
            const auto original=picture;
            const auto source=filePath;
            const auto transform=rotation.imageTransform();
            const QFileInfo info(source);
            const QDir dir=prefs.contains("capture/saveDirectory")?QDir(saveDirectory(&prefs)):info.dir();
            CopyPicker picker(this,dir,info,format,&prefs);
            if(picker.exec()!=QDialog::Accepted||picker.selectedFiles().isEmpty())return;
            error=writeTransformedCopy(picker.selectedFiles().first(),source,original,transform,picker.outputFormat());
        }
        if(!error.isEmpty())sheet(Error,error);
    }
    void edit(){
        if(picture.isNull()||inDialog)return;
        const auto image=transformedImage(picture,rotation.imageTransform());
        if(image.isNull()){sheet(Error,uiText("无法处理图片，请检查可用内存。","Cannot transform the image. Check available memory."));return;}
        QScopedValueRollback<bool> guard(inDialog,true);
        Editor d(this,filePath,image,nullptr,&prefs,format);
        d.move(screen()->availableGeometry().topLeft()+QPoint(4,4));
        const auto opacity=windowOpacity();
        previews.hide();setWindowOpacity(0);
        d.exec();
        setWindowOpacity(opacity);syncPreviews();
        syncHover(mapFromGlobal(QCursor::pos()));
    }
    void setupSaveFormats(Sheet &d){
        const auto formats=CopyFormat::available({});
        const auto current=captureFormat(&prefs).toLatin1();
        QList<Caption> labels;
        int selected=0;
        for(const auto &fmt:formats){
            if(fmt.codec==current)selected=labels.size();
            labels.append(Caption(fmt.shortName()));
        }
        d.addChoices(d.saveFormats,302,selected,labels);
        d.quality->slider->setValue(imageQuality(&prefs));
        d.quality->setEnabled(formats.at(selected).adjustableQuality());
        connect(&d.saveFormats,&QButtonGroup::idToggled,&d,[&d,formats](int id,bool checked){
            if(checked)d.quality->setEnabled(formats.at(id).adjustableQuality());
        });
        connect(d.quality->slider,&QSlider::valueChanged,&d,[this,&d](int value){
            const auto old=prefs.value(imageQualityKey);
            prefs.setValue(imageQualityKey,value);prefs.sync();
            if(prefs.status()==QSettings::NoError)return;
            if(old.isValid())prefs.setValue(imageQualityKey,old);
            else prefs.remove(imageQualityKey);
            QSignalBlocker block(d.quality->slider);
            d.quality->slider->setValue(imageQuality(&prefs));
            d.quality->update();
            Sheet error(Error,&d,uiText("无法写入轻览配置，请检查文件权限。","Cannot save settings. Check file permissions."));
            error.setWindowTitle(uiText("无法设置图片保存质量","Cannot set image quality"));
            new SettingsDrag(&error);
            constrain(&error,d.geometry().center()-error.rect().center(),d.screen());error.exec();
        });
        for(auto b:d.saveFormats.buttons())onLanguageChanged(b,[b]{
            b->setAccessibleName(uiText("默认保存图片格式 ","Default image format ")+b->text());
        });
        connect(&d.saveFormats,&QButtonGroup::idClicked,&d,[this,&d,formats](int id){
            const auto old=prefs.value(captureFormatKey);
            const auto previous=captureFormat(&prefs).toLatin1();
            prefs.setValue(captureFormatKey,QString::fromLatin1(formats.at(id).codec));prefs.sync();
            if(prefs.status()==QSettings::NoError)return;
            if(old.isValid())prefs.setValue(captureFormatKey,old);
            else prefs.remove(captureFormatKey);
            for(int i=0;i<formats.size();++i)
                if(formats[i].codec==previous)d.saveFormats.button(i)->setChecked(true);
            Sheet error(Error,&d,uiText("无法写入轻览配置，请检查文件权限。","Cannot save settings. Check file permissions."));
            error.setWindowTitle(uiText("无法设置保存格式","Cannot set save format"));
            new SettingsDrag(&error);
            constrain(&error,d.geometry().center()-error.rect().center(),d.screen());error.exec();
        });
    }
    void showSaveDirectory(Sheet &d){
        d.folderButton->detail=QDir::toNativeSeparators(saveDirectory(&prefs));
        d.folderButton->setToolTip(d.folderButton->detail);
        d.folderButton->update();
    }
    void selectSaveDirectory(Sheet &d){
        SaveDirectoryPicker picker(&d,saveDirectory(&prefs));
        constrain(&picker,d.geometry().center()-picker.rect().center(),d.screen());
        if(picker.exec()!=QDialog::Accepted||picker.selectedFiles().isEmpty())return;
        QFileInfo info(picker.selectedFiles().first());
        auto warn=[&](QString message){
            Sheet error(Error,&d,message);error.setWindowTitle(uiText("无法设置保存位置","Cannot set save folder"));
            new SettingsDrag(&error);
            constrain(&error,d.geometry().center()-error.rect().center(),d.screen());error.exec();
        };
        if(!info.isDir()||!info.isWritable()){warn(uiText("请选择可写入的文件夹。","Choose a writable folder."));return;}
        const auto old=prefs.value("capture/saveDirectory");
        prefs.setValue("capture/saveDirectory",info.absoluteFilePath());prefs.sync();
        if(prefs.status()!=QSettings::NoError){
            if(old.isValid())prefs.setValue("capture/saveDirectory",old);
            else prefs.remove("capture/saveDirectory");
            warn(uiText("无法写入轻览配置，请检查文件权限。","Cannot save settings. Check file permissions."));return;
        }
        showSaveDirectory(d);
    }
    CloseAction closeAction()const{
        const QString value=prefs.value("window/closeAction").toString();
        if(value=="tray")return ToTray;
        if(value=="exit")return ExitApp;
        return AskOnClose;
    }
    void saveCloseAction(int action){
        if(action==AskOnClose)prefs.remove("window/closeAction");
        else if(action==ToTray||action==ExitApp)prefs.setValue("window/closeAction",action==ToTray?"tray":"exit");
        prefs.sync();
    }
    bool startupChecksEnabled()const{return prefs.value("updates/checkOnStartup",true).toBool();}
    void cancelStartupCheck(){
        startupCheckHandled=true;
        pendingUpdate={};
        if(startupProbe){
            startupProbe->backgroundResult=nullptr;
            startupProbe->stop();
            startupProbe->deleteLater();
            startupProbe=nullptr;
        }
    }
    void checkAtStartup(){
        if(startupCheckHandled||leaving||hasUpdateTask())return;
        startupCheckHandled=true;
        if(!startupChecksEnabled())return;
        auto probe=new UpdateDialog(this);
        startupProbe=probe;
        probe->backgroundResult=[this,probe](const Release &release){
            startupProbe=nullptr;
            probe->deleteLater();
            if(!release.version.isEmpty()){
                pendingUpdate=release;
                QTimer::singleShot(0,this,&Viewer::showPendingUpdate);
            }
        };
        probe->check();
    }
    void showPendingUpdate(){
        if(leaving||pendingUpdate.version.isEmpty())return;
        if(!startupChecksEnabled()||!pendingUpdate.newerThan(qApp->applicationVersion())||
           pendingUpdate.version==prefs.value("updates/skippedVersion").toString()){
            pendingUpdate={};return;
        }
        if(hasUpdateTask()){pendingUpdate={};return;}
        if(updateTask.shouldAutoDownload(pendingUpdate)){
            updateTask.startAutomatic(std::exchange(pendingUpdate,Release{}));
            return;
        }
        if(!isVisible()||isMinimized())return; // resume from restore/show
        if(inDialog||QApplication::activeModalWidget()||QApplication::activePopupWidget()||
           QApplication::mouseButtons()!=Qt::NoButton){
            QTimer::singleShot(600,this,&Viewer::showPendingUpdate);
            return;
        }
        openUpdate(nullptr,std::exchange(pendingUpdate,Release{}));
    }
    bool hasUpdateTask()const{
        return updateTask.state==UpdateDialog::Downloading||updateTask.state==UpdateDialog::Paused||
               updateTask.state==UpdateDialog::Ready||
               (updateTask.state==UpdateDialog::Failed&&(updateTask.retryDownload||updateTask.automatic));
    }
    void notifyDownload(){
        if(leaving||updateTask.isVisible())return;
        if(inDialog||QApplication::activeModalWidget()||QApplication::activePopupWidget()||
           QApplication::mouseButtons()!=Qt::NoButton){
            updateNotice.start(500);return;
        }
        if(updateTask.state==UpdateDialog::Failed){
            if(updateTask.automatic)return;
            tray.showMessage(uiText("轻览 · 更新未完成","LightView · Update unsuccessful"),updateTask.detail,QSystemTrayIcon::Warning);
            return;
        }
        if(updateTask.state!=UpdateDialog::Ready)return;
        // A background completion must not take focus from the current application.
        auto s=QGuiApplication::screenAt(QCursor::pos());
        if(!s)s=screen();
        auto corner=s->availableGeometry().bottomRight();
        constrain(&updateTask,corner-QPoint(updateTask.width()+12,updateTask.height()+12),s);
        updateTask.setModal(false);
        updateTask.setAttribute(Qt::WA_ShowWithoutActivating);
        updateTask.show();
    }
    void openUpdate(Sheet *origin=nullptr,Release offer={}){
        QScopedValueRollback<bool> guard(inDialog,true);
        cancelStartupCheck();
        updateNotice.stop();
        if(updateTask.isVisible())updateTask.hide();
        updateTask.setAttribute(Qt::WA_ShowWithoutActivating,false);
        updateTask.setModal(false);
        if(!hasUpdateTask()){
            if(offer.version.isEmpty()){
                updateTask.check();
                if(updateTask.automatic){
                    if(origin)origin->reject();
                    return;
                }
            }
            else{
                updateTask.latest=std::move(offer);
                updateTask.setState(UpdateDialog::Available);
            }
        }
        auto anchor=origin?static_cast<QWidget*>(origin):this;
        auto s=anchor->screen();
        const bool here=anchor->isVisible()&&!anchor->isMinimized();
        if(!here)if(auto cursorScreen=QGuiApplication::screenAt(QCursor::pos()))s=cursorScreen;
        auto center=here?anchor->geometry().center():s->availableGeometry().center();
        constrain(&updateTask,center-updateTask.rect().center(),s);
        int result=updateTask.exec();
        if(result==UpdateDialog::Background&&origin)origin->reject();
    }
    int sheet(Page page,QString msg={}){
        if(inDialog)return 0;
        QScopedValueRollback<bool> guard(inDialog,true);
        const bool here=isVisible()&&!isMinimized();
        Sheet d(page,here?this:nullptr,msg,closeAction());
        if(page==Settings){
            setupSaveFormats(d);
            d.loginStartup->setChecked(LoginStartup(prefs.fileName()).enabled());
            connect(d.loginStartup,&QCheckBox::clicked,&d,[this,&d](bool enable){
                if(LoginStartup(prefs.fileName()).setEnabled(enable))return;
                d.loginStartup->setChecked(LoginStartup(prefs.fileName()).enabled());
                Sheet error(Error,&d,uiText("请检查启动项权限和程序路径长度后重试。","Check startup permissions and the length of the app path, then try again."));
                error.setWindowTitle(uiText("无法更改开机启动","Cannot change startup"));
                new SettingsDrag(&error);
                constrain(&error,d.geometry().center()-error.rect().center(),d.screen());
                error.exec();
            });
            d.startupUpdates->setChecked(startupChecksEnabled());
            d.autoDownload->setChecked(prefs.value("updates/autoDownload",false).toBool());
            connect(d.autoDownload,&QCheckBox::toggled,&d,[this](bool enabled){
                prefs.setValue("updates/autoDownload",enabled);prefs.sync();
                if(enabled&&!pendingUpdate.version.isEmpty())showPendingUpdate();
            });
            connect(d.startupUpdates,&QCheckBox::toggled,&d,[this](bool enabled){
                prefs.setValue("updates/checkOnStartup",enabled);prefs.sync();
                if(!enabled)cancelStartupCheck();
            });
            connect(&d.closeOptions,&QButtonGroup::idClicked,&d,[this](int id){saveCloseAction(id);});
            connect(&d.languages,&QButtonGroup::idClicked,&d,[this,&d](int id){
                prefs.setValue("ui/language",id);prefs.sync();
                setLanguage(id);
                d.keyButton->detail=captureKey.description();
                d.keyButton->update();
            });
        }
        if(d.updateButton)connect(d.updateButton,&QAbstractButton::clicked,&d,[this,&d]{
            openUpdate(&d);
            if(d.startupUpdates){
                QSignalBlocker block(d.startupUpdates);
                d.startupUpdates->setChecked(startupChecksEnabled());
            }
        });
        if(d.folderButton){
            showSaveDirectory(d);
            connect(d.folderButton,&QAbstractButton::clicked,&d,[this,&d]{selectSaveDirectory(d);});
        }
        if(d.keyButton){
            d.keyButton->detail=captureKey.description();
            d.keyButton->setProperty("conflict",!captureKey.ready());
            connect(d.keyButton,&QAbstractButton::clicked,&d,[this,&d]{editHotkey(d);});
        }
        if(d.formatButton)connect(d.formatButton,&QAbstractButton::clicked,&d,[&d]{
            FormatDialog dialog(&d);
            constrain(&dialog,d.geometry().center()-dialog.rect().center(),d.screen());
            dialog.exec();
        });
        auto s=here?screen():QGuiApplication::screenAt(QCursor::pos());
        if(!s)s=QGuiApplication::primaryScreen();
        QPoint center=here?geometry().center():s->availableGeometry().center();
        constrain(&d,center-d.rect().center(),s);
        const int result=d.exec();
        if(d.remember&&d.remember->isChecked()&&(result==ToTray||result==ExitApp))
            saveCloseAction(result);
        return result;
    }
    void installUpdate(UpdateDialog &dialog){
        const auto root=QCoreApplication::applicationDirPath();
        QTemporaryDir stage(root+"/.LightView-update-XXXXXX");
        if(!stage.isValid()||!install::safeTree(root)){
            dialog.fail(uiText("程序目录不可写或包含链接，请检查安装位置。","Check write access to the app folder and remove directory links."));return;
        }
        const QString directory=stage.path();
        const QString archive=dialog.filePath;
        const Release release=dialog.latest;
        bool extracted=false;
        QEventLoop wait;
        auto job=QThread::create([&]{
            extracted=install::extract(archive,release.sha256,release.version,directory+"/files");
        });
        connect(job,&QThread::finished,&wait,&QEventLoop::quit);
        job->start();wait.exec();job->wait();delete job;
        if(!extracted){
            dialog.discardFile();
            dialog.fail(uiText("解压或版本核验失败。请检查磁盘空间后重试。","Extraction or version check failed. Check free space and retry."));return;
        }
        // The new process removes the verified download after a successful restart.
        dialog.temp.reset();
        dialog.setState(UpdateDialog::Restarting);dialog.repaint();
        if(!saveSession(prefs,directory,filePath)){
            dialog.fail(uiText("无法保存设置或贴图，已取消更新。","Could not save settings or pins. Update cancelled."));return;
        }
        const QString helper=directory+"/files/LightView.exe";
        qint64 workerPid=0;
        bool ready=false;
        if(install::runDetached(helper,{"--apply-update",install::processId()},&workerPid)){
            Handle worker(install::processHandle(DWORD(workerPid)));
            QElapsedTimer elapsed;elapsed.start();
            while(worker.value&&elapsed.elapsed()<20000&&WaitForSingleObject(worker.value,40)==WAIT_TIMEOUT){
                QFile file(directory+"/ready");
                if(file.open(QIODevice::ReadOnly)&&file.readAll().toLongLong()==workerPid){
                    ready=install::put(directory+"/go","ok");break;
                }
                QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
            }
        }
        if(!ready){
            QFile::remove(sessionPath(prefs,directory));
            dialog.fail(uiText("新版未能启动，已保留原版本。","The update could not start. The original version is intact."));return;
        }
        stage.setAutoRemove(false);
        // Quit requests may be vetoed by the modal install dialog. End every
        // nested event loop after handoff, without invoking the close prompt.
        leaving=true;captureKey.release();tray.hide();menu.hide();hide();
        QCoreApplication::exit(0);
    }
    void settings(){sheet(Settings);}
    void restore(){showNormal();raise();activateWindow();syncHover(mapFromGlobal(QCursor::pos()));}
    void exitNow(){leaving=true;captureKey.release();tray.hide();menu.hide();hide();QCoreApplication::quit();}
    void closeEvent(QCloseEvent *event)override{
        if(leaving||qApp->isSavingSession()){event->accept();return;}
        event->ignore();
        if(inDialog)return;
        int res=closeAction();
        if(res==AskOnClose)res=sheet(Confirm);
        if(res==ExitApp){event->accept();exitNow();}
        else if(res==ToTray){
            if(QSystemTrayIcon::isSystemTrayAvailable()){tray.show();hide();}
            else showMinimized();
        }
    }
    void choose(){
        if(inDialog)return;
        QString file;
        {
            QScopedValueRollback<bool> guard(inDialog,true);
            FilePicker picker(this,FilePicker::OpenImage,uiText("打开图片","Open image"),filePath.isEmpty()?QStandardPaths::writableLocation(QStandardPaths::PicturesLocation):QFileInfo(filePath).absolutePath(),
                        uiText("图片文件 (","Images (")+formats().join(" ")+uiText(");;所有文件 (*)",");;All files (*)"));
            if(picker.exec()==QDialog::Accepted)file=picker.selectedFiles().value(0);
        }
        if(!file.isEmpty())load(file);
    }
    void useFrame(const QString &path,ImageFrame frame){
        rotation.reset();
        picture=std::move(frame.original);cache=std::move(frame.fitted);
        format=std::move(frame.format);filePath=path;
        currentBytes=frame.bytes;currentModified=frame.modified;
        updateTitle();resizeEdges={};dragging=panning=false;
    }
    bool load(const QString &path,bool keepCenter=true){
        QFileInfo fi(path);
        if(!fi.isFile()){sheet(Error,uiText("找不到这个文件，请确认文件位置。","File not found. Check the path and try again."));return false;}
        ImageFrame frame;frame.read(fi,false);
        if(frame.original.isNull()){
            sheet(Error,uiText("无法读取“","Cannot read “")+QFontMetrics(lvFont(14)).elidedText(fi.fileName(),Qt::ElideMiddle,245)+uiText("”。\n请检查图片格式、大小或文件是否损坏。","”.\nCheck the file format, size or integrity."));return false;
        }
        const bool first=picture.isNull();
        useFrame(fi.absoluteFilePath(),std::move(frame));
        scanFolder();
        // Pick the canvas once. All later opens, including drops and forwarded
        // paths from Explorer, only fit the new pixels into the existing frame.
        if(first){
            auto s=screen();
            const QRect area=s->availableGeometry();
            const auto center=isVisible()&&keepCenter?geometry().center():area.center();
            resize((area.size()*(2./3.)).expandedTo({280,156}));
            constrain(this,center-rect().center(),s);
        }
        reset();fitTimer.stop();pumpNavigation();return true;
    }
    void trimNeighbors(bool all=false){
        for(auto it=nearby.begin();it!=nearby.end();){
            if(!all&&qAbs(it.key()-position)==1){++it;continue;}
            // Returning tens of megabytes to the OS can take a full frame.
            // Drop the last reference off the input/paint thread, before
            // running any more speculative reads.
            if(it->original.sizeInBytes()+it->fitted.sizeInBytes()>=8*1024*1024)
                QThreadPool::globalInstance()->start([retired=std::move(it.value())]()mutable{retired={};},3);
            it=nearby.erase(it);
        }
    }
    void clearNavigation(){
        ++navEpoch;trimNeighbors(true);loading.clear();wanted=-1;fitTimer.stop();
        // Running jobs still count towards the worker limit until they finish.
    }
    void scanFolder(bool preserveRequest=false){
        if(filePath.isEmpty())return;
        const auto target=preserveRequest?neighbors.value(wanted):QString();
        clearNavigation();
        QFileInfo current(filePath);
        folder=current.absolutePath();
        if(!folderWatcher.directories().contains(folder)){
            if(!folderWatcher.directories().isEmpty())folderWatcher.removePaths(folderWatcher.directories());
            folderWatcher.addPath(folder);
        }
        neighbors=current.dir().entryList(formats(),QDir::Files|QDir::Readable,QDir::NoSort);
        if(!neighbors.contains(current.fileName(),Qt::CaseInsensitive))neighbors<<current.fileName();
        QCollator coll(QLocale(QLocale::English));
        coll.setNumericMode(true);coll.setCaseSensitivity(Qt::CaseInsensitive);
        std::sort(neighbors.begin(),neighbors.end(),[&](const QString &a,const QString &b){
            int order=coll.compare(a,b);
            return order==0?a<b:order<0;
        });
        if(!target.isEmpty())wanted=neighbors.indexOf(target);
        updateArrows(true);
    }
    void syncArrows(){
        const int target=wanted>=0?wanted:position;
        prevBtn->setEnabled(target>0);
        nextBtn->setEnabled(target>=0&&target+1<neighbors.size());
        for(auto b:{prevBtn,nextBtn})b->setCursor(b->isEnabled()?Qt::PointingHandCursor:Qt::ArrowCursor);
    }
    void updateArrows(bool changed=false){
        position=neighbors.indexOf(QFileInfo(filePath).fileName(),0,Qt::CaseInsensitive);
        syncArrows();
        if(changed)previews.populate(folder,neighbors);
        previews.selectImage(position,picture);
        update(imageNameArea());
    }
    void startFrameRead(int i,bool speculative){
        if(i<0||i>=neighbors.size()||workers>=2||loading.contains(i))return;
        auto found=nearby.find(i);
        if(found!=nearby.end()){
            if(found->deferred&&speculative)return;
            if(!found->deferred&&found->fitted.size()==found->fitSize(size(),devicePixelRatioF()))return;
        }
        auto frame=nearby.take(i);
        if(frame.deferred)frame={};
        ++workers;loading.insert(i);
        auto watch=new QFutureWatcher<ImageFrame>(this);
        connect(watch,&QFutureWatcher<ImageFrame>::finished,this,[this,watch,i,epoch=navEpoch]{
            --workers;
            if(epoch==navEpoch){
                loading.remove(i);
                if(i==wanted||qAbs(i-position)==1){
                    auto result=watch->result();
                    if(!result.original.isNull())
                        previews.seed(i,result.fitted.isNull()?result.original:result.fitted);
                    nearby.insert(i,std::move(result));
                }
            }
            watch->deleteLater();
            pumpNavigation();
        });
        QPromise<ImageFrame> result;
        result.start();watch->setFuture(result.future());
        auto path=QDir(folder).filePath(neighbors.at(i));
        QThreadPool::globalInstance()->start([path,frame=std::move(frame),canvas=size(),dpr=devicePixelRatioF(),
                                              speculative,result=std::move(result)]()mutable{
            if(frame.original.isNull())frame.read(QFileInfo(path),speculative);
            frame.prepare(canvas,dpr,speculative);
            result.addResult(std::move(frame));result.finish();
        },speculative?1:2);
    }
    void pumpNavigation(){
        if(position<0||!isVisible()||isMinimized()||leaving)return;
        if(wanted>=0){
            const int i=wanted;
            const QString path=QDir(folder).filePath(neighbors.at(i));
            auto item=nearby.find(i);
            // A file can be replaced in place without a directory notification.
            if(item!=nearby.end()&&!item->original.isNull()&&!item->matches(QFileInfo(path))){
                nearby.erase(item);item=nearby.end();
            }
            if(item==nearby.end()||item->deferred||item->fitted.size()!=item->fitSize(size(),devicePixelRatioF())){
                startFrameRead(i,false);return;
            }
            auto next=nearby.take(i);wanted=-1;
            if(next.original.isNull()){
                neighbors.removeAt(i);clearNavigation();updateArrows(true);
                const int following=stepDirection>0?i:i-1;
                if(stepDirection&&following>=0&&following<neighbors.size())navigate(following,stepDirection);
                else pumpNavigation();
                return;
            }
            // Hand the old original to the reverse direction by implicit sharing.
            if(qAbs(i-position)==1){
                const bool fitted=rotation.degrees->value()==0&&zoom==fit();
                ImageFrame old{picture,fitted?cache:QImage(),format,currentBytes,currentModified};
                if(old.cacheable())nearby.insert(position,std::move(old));
            }
            useFrame(path,std::move(next));
            zoom=fit();pan={};updateArrows();syncLayout();update();
        }
        trimNeighbors();
        if(!fitTimer.isActive()){
            startFrameRead(position+1,true);
            startFrameRead(position-1,true);
        }
    }
    void navigate(int i,int dir){
        if(i<0||i>=neighbors.size())return;
        wanted=i==position?-1:i;stepDirection=dir;syncArrows();
        pumpNavigation();
    }
    void step(int dir){
        if(position>=0)navigate((wanted>=0?wanted:position)+dir,dir);
    }
    QSizeF rotatedSize()const{
        return rotation.imageTransform().mapRect(QRectF(picture.rect())).size();
    }
    double fit()const{
        const auto s=rotatedSize();
        return qMin(width()/s.width(),height()/s.height());
    }
    void reset(){if(!picture.isNull()){zoom=fit();pan={};refresh();}}
    void setZoom(double value,QPoint where){
        if(picture.isNull())return;
        double z=qBound(fit(),value,qMax(8.0,fit()*12));
        QPointF off=QPointF(where)-QPointF(width()*.5,height()*.5);
        pan=off-(off-pan)*(z/zoom);zoom=z;refresh();
    }
    QRectF imageBounds()const{
        QSizeF size=rotatedSize()*zoom;
        return QRectF(QPointF((width()-size.width())/2,(height()-size.height())/2)+pan,size);
    }
    void clampPan(){
        const auto s=rotatedSize()*zoom;
        double dx=qMax(0.,(s.width()-width())/2),dy=qMax(0.,(s.height()-height())/2);
        pan={qBound(-dx,pan.x(),dx),qBound(-dy,pan.y(),dy)};
    }
    void refresh(bool liveResize=false){
        if(picture.isNull())return;
        clampPan();
        cache=QImage();
        // Downsample once for crisp thin lines and small labels. At high zoom, paint only the viewport.
        qreal dpr=devicePixelRatioF();
        const auto scaled=ImageFrame::scaledSize(picture.size(),zoom*dpr);
        if(!liveResize&&!scaled.isEmpty()){
            cache=picture.scaled(scaled,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        }
        syncLayout();update();
    }
    void updatePreviewTitle(){
        const QString title=previewBtn->isChecked()?uiText("隐藏预览","Hide previews"):uiText("显示预览","Show previews");
        previewBtn->setText(title);previewBtn->setAccessibleName(title);previewBtn->setToolTip(title);
        if(previewHint)update();
    }
    bool eventFilter(QObject *obj,QEvent *e)override{
        if(obj==previewBtn){
            if(e->type()==QEvent::ToolTip)return true; // the inline caption is already visible
            if(e->type()==QEvent::Enter||e->type()==QEvent::Leave||e->type()==QEvent::Hide){
                previewHint=e->type()==QEvent::Enter;
                update();
            }
        }
        return QWidget::eventFilter(obj,e);
    }
    QRect previewHintArea()const{
        const auto b=previewBtn->geometry();
        // On narrow canvases keep the first row available for the filename.
        if(width()<390)return {width()-144,b.bottom()+3,132,26};
        return {b.x()-140,b.y()+(b.height()-28)/2,132,28};
    }
    QRect imageNameArea()const{
        const auto b=previewBtn->geometry();
        const int end=previewHint&&width()>=390?previewHintArea().x():b.x();
        return {12,b.y()+(b.height()-28)/2,end-20,28};
    }
    QString imageCounter()const{
        if(position<0||position>=neighbors.size())return {};
        return uiText("（%1/%2）"," (%1/%2)").arg(position+1).arg(neighbors.size());
    }
    void syncPreviews(){
        if(!previewBtn->isChecked()||picture.isNull()||!isVisible()||isMinimized()||windowOpacity()==0){
            previews.hide();return;
        }
        // At the right edge float inside the canvas, clear of the controls.
        // Never move or shrink the viewer to make space for the strip.
        const int outside=x()+width()+Previews::gap;
        const int right=screen()->availableGeometry().right()+1;
        const bool inside=outside+Previews::panelWidth>right;
        const int inset=inside?qMax(previewBtn->geometry().bottom(),previewHintArea().bottom())+7:0;
        const int left=inside?qMin(x()+width(),right)-64-Previews::panelWidth:outside;
        const int bottom=inside&&left<=x()+rotation.geometry().right()?height()-rotation.y()+4:0;
        previews.setGeometry(left,y()+inset,Previews::panelWidth,height()-inset-bottom);
        if(!previews.isVisible())previews.show();
    }
    void syncLayout(){
        const bool empty=picture.isNull();
        closeBtn->kind=minus->kind=empty?Round:OnImage;
        openBtn->setVisible(empty);openBtn->setGeometry(width()/2-92,219,184,48);
        const int d=width()<390?32:38;
        int y=empty?24:12;
        int x=width()-(empty?24:12)-d;
        closeBtn->setGeometry(x,y,d,d);minus->setGeometry(x-d-6,y,d,d);
        previewBtn->setGeometry(x-2*(d+6),y,d,d);
        const int side=height()<200?36:46;
        int top=qMax(74,(height()-side)/2);
        prevBtn->setGeometry(12,top,side,side);
        nextBtn->setGeometry(width()-12-side,top,side,side);
        grip->setGeometry(width()-44,height()-44,36,36);
        rotation.place(size());
        syncPreviews();
        syncHover(mapFromGlobal(QCursor::pos()));
    }
    Qt::Edges edgesAt(QPoint pt)const{
        if(picture.isNull()||!rect().contains(pt)||isMaximized()||isFullScreen())return {};
        constexpr int reach=8;
        Qt::Edges edges;
        if(pt.x()<reach)edges|=Qt::LeftEdge;
        else if(pt.x()>=width()-reach)edges|=Qt::RightEdge;
        if(pt.y()<reach)edges|=Qt::TopEdge;
        else if(pt.y()>=height()-reach)edges|=Qt::BottomEdge;
        return edges;
    }
    void updateEdges(QPoint pt){
        const auto edges=resizeEdges?resizeEdges:(dragging||panning||grip->moving?Qt::Edges{}:edgesAt(pt));
        if(hotEdges==edges)return;
        hotEdges=edges;
        const bool horizontal=edges&(Qt::LeftEdge|Qt::RightEdge);
        const bool vertical=edges&(Qt::TopEdge|Qt::BottomEdge);
        if(horizontal&&vertical)
            setCursor(edges.testFlag(Qt::LeftEdge)==edges.testFlag(Qt::TopEdge)?Qt::SizeFDiagCursor:Qt::SizeBDiagCursor);
        else if(horizontal)setCursor(Qt::SizeHorCursor);
        else if(vertical)setCursor(Qt::SizeVerCursor);
        else unsetCursor();
        update();
    }
    void dragEdges(QPoint delta,bool finished){
        QRect next=startFrame;
        if(resizeEdges&Qt::LeftEdge)
            next.setLeft(qBound(resizeLimits.left(),startFrame.left()+delta.x(),startFrame.right()-279));
        if(resizeEdges&Qt::RightEdge)
            next.setRight(qBound(startFrame.left()+279,startFrame.right()+delta.x(),resizeLimits.right()));
        if(resizeEdges&Qt::TopEdge)
            next.setTop(qBound(resizeLimits.top(),startFrame.top()+delta.y(),startFrame.bottom()-155));
        if(resizeEdges&Qt::BottomEdge)
            next.setBottom(qBound(startFrame.top()+155,startFrame.bottom()+delta.y(),resizeLimits.bottom()));
        if(next==geometry()&&!finished)return;
        if(next!=startFrame)customFrame=true;
        setGeometry(next);
        // Keep the same image pixels under the stationary part of the
        // window when expanding a zoomed view. In fit mode follow the frame.
        const double old=zoom;
        zoom=qMax(fit(),startZoom);
        pan=startZoom>0?originPan+QRectF(startFrame).center()-QRectF(next).center():QPointF();
        if(finished)resizeEdges={};
        if(zoom==old&&!cache.isNull()){
            clampPan();syncLayout();update();
        }else refresh(!finished);
    }
    void syncHover(QPoint pos){
        updateEdges(pos);
        bool empty=picture.isNull();
        const bool hover=resizeEdges||hotEdges||grip->moving||rotation.slider->isSliderDown()||rect().contains(pos);
        if(frameHover!=hover){frameHover=hover;update();}
        prevBtn->setVisible(!empty&&hover);nextBtn->setVisible(!empty&&hover);
        previewBtn->setVisible(!empty&&hover);
        rotation.setVisible(!empty&&hover);
        grip->setVisible(!empty&&hover);
        closeBtn->setVisible(empty||hover);minus->setVisible(empty||hover);
    }
    void enterEvent(QEnterEvent*e)override{syncHover(e->position().toPoint());}
    void leaveEvent(QEvent*)override{syncHover({-1,-1});}
    void showEvent(QShowEvent*)override{
        hoverTimer.start();syncLayout();syncArrows();
        previews.prepare();
        pumpNavigation();
        if(!pendingUpdate.version.isEmpty())QTimer::singleShot(0,this,&Viewer::showPendingUpdate);
    }
    void hideEvent(QHideEvent*)override{
        clearNavigation();previews.hide();
        hoverTimer.stop();dragging=panning=false;resizeEdges={};updateEdges({-1,-1});
    }
    void moveEvent(QMoveEvent*)override{syncPreviews();}
    void resizeEvent(QResizeEvent*)override{
        syncLayout();
        if(!picture.isNull())fitTimer.start(90);
    }
    void wheelEvent(QWheelEvent*e)override{
        if(!picture.isNull()&&!resizeEdges)setZoom(zoom*std::pow(1.18,e->angleDelta().y()/120.),e->position().toPoint());
    }
    void mouseDoubleClickEvent(QMouseEvent*e)override{
        if(e->button()!=Qt::LeftButton)return;
        dragging=panning=false;
        if(edgesAt(e->pos()))return;
        if(picture.isNull())choose();
        else if(zoom>fit()+.0001)reset();
        else setZoom(qMax(1.,fit()*2),e->pos());
    }
    void mousePressEvent(QMouseEvent*e)override{
        if(e->button()!=Qt::LeftButton)return;
        grabAt=e->globalPosition().toPoint();originWin=pos();originPan=pan;
        resizeEdges=edgesAt(e->pos());
        if(resizeEdges){
            dragging=panning=false;
            startFrame=geometry();
            resizeLimits=screen()->availableGeometry().united(startFrame);
            startZoom=zoom>fit()+.0001?zoom:0;
            syncHover(e->pos());return;
        }
        panning=!picture.isNull()&&zoom>fit()+.0001&&!e->modifiers().testFlag(Qt::ShiftModifier);
        dragging=!panning;
    }
    void mouseMoveEvent(QMouseEvent*e)override{
        syncHover(e->pos());
        if(!(e->buttons()&Qt::LeftButton))return;
        auto delta=e->globalPosition().toPoint()-grabAt;
        if(resizeEdges){dragEdges(delta,false);return;}
        if(dragging)move(originWin+delta);
        if(panning){pan=originPan+delta;clampPan();update();}
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton)return;
        if(resizeEdges)dragEdges(e->globalPosition().toPoint()-grabAt,true);
        dragging=panning=false;syncHover(mapFromGlobal(e->globalPosition().toPoint()));
    }
    void dragEnterEvent(QDragEnterEvent*e)override{
        if(e->mimeData()->hasUrls()&&e->mimeData()->urls().first().isLocalFile())e->acceptProposedAction();
    }
    void dropEvent(QDropEvent*e)override{
        auto file=e->mimeData()->urls().value(0).toLocalFile();
        if(!file.isEmpty()){e->acceptProposedAction();load(file);}
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);
        if(picture.isNull()){
            surface(p,rect(),28);
            qApp->windowIcon().paint(&p,QRect(width()/2-38,46,76,76));
            label(p,{0,129,width(),41},uiText("轻览","LightView"),27,ink,700,Qt::AlignCenter);
            label(p,{0,171,width(),29},uiText("拖入图片，或从电脑中选择","Drop an image here or browse your files"),15,muted,400,Qt::AlignCenter);
            label(p,{0,283,width(),29},uiText("Ctrl + O  打开图片     ·     支持 PNG、JPEG、WebP 等","Ctrl + O to open     ·     PNG, JPEG, WebP and more"),12,muted,400,Qt::AlignCenter);
        }else{
            // A fully transparent pixel is click-through on Windows layered
            // windows. Keep even the empty margins and PNG edges draggable.
            p.fillRect(rect(),QColor(0,0,0,1));
            if(customFrame&&frameHover){
                p.save();
                p.setClipRegion(QRegion(rect()).subtracted(QRegion(imageBounds().toAlignedRect())));
                p.fillRect(rect(),QColor(32,30,51,74));p.restore();
            }
            p.setRenderHint(QPainter::SmoothPixmapTransform,true);
            const auto transform=rotation.imageTransform();
            if(transform.isIdentity())p.drawImage(imageBounds(),cache.isNull()?picture:cache);
            else{
                p.save();p.translate(imageBounds().center());p.setTransform(transform,true);
                const auto s=QSizeF(picture.size())*zoom;
                p.drawImage(QRectF(-s.width()/2,-s.height()/2,s.width(),s.height()),cache.isNull()?picture:cache);
                p.restore();
            }
            if(previewBtn->isVisible()){
                if(!imageName.isEmpty())previewCaption(p,imageName,imageNameArea(),Qt::AlignLeft,imageCounter());
                if(previewHint)previewCaption(p,previewBtn->text(),previewHintArea(),Qt::AlignRight);
            }
            if(hotEdges||(customFrame&&frameHover)){
                p.setPen(QPen(QColor(182,174,243,165),1));
                p.drawRect(rect().adjusted(0,0,-1,-1));
            }
            if(hotEdges){
                p.setRenderHint(QPainter::Antialiasing);
                p.setPen(QPen(QColor("#9786ff"),3,Qt::SolidLine,Qt::RoundCap));
                if(hotEdges&Qt::LeftEdge)p.drawLine(2,2,2,height()-3);
                if(hotEdges&Qt::RightEdge)p.drawLine(width()-3,2,width()-3,height()-3);
                if(hotEdges&Qt::TopEdge)p.drawLine(2,2,width()-3,2);
                if(hotEdges&Qt::BottomEdge)p.drawLine(2,height()-3,width()-3,height()-3);
            }
        }
    }
};
}



