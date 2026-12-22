#include "viewer.h"
#include <QSessionManager>
#ifdef LIGHTVIEW_CHECKS
#include "tests.h"
#endif

int main(int argc,char **argv){
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication a(argc,argv);
    a.setApplicationName("LightView");a.setApplicationVersion("1.10.12");
#ifdef Q_OS_WIN
    // Qt blocks native input on WM_QUERYENDSESSION. A query without a matching
    // WM_ENDSESSION can otherwise leave every window unresponsive indefinitely.
    // We have no shutdown dialog and do not veto Windows ending the session.
    QObject::connect(&a,&QGuiApplication::commitDataRequest,&a,[](QSessionManager &session){
        session.allowsInteraction();
    },Qt::DirectConnection);
#endif
    a.setWindowIcon(QIcon(":/app.png"));a.setQuitOnLastWindowClosed(false);
    a.setFont(ui::lvFont(14));
    const auto args=a.arguments();
    QString folder=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
#ifdef LIGHTVIEW_CHECKS
    // An isolated copy named LightView.exe exercises the actual multi-process paths.
    if(QFileInfo(a.applicationFilePath()).fileName()!="LightView.exe")return runTests(a,args);
    folder=qEnvironmentVariable("LIGHTVIEW_TEST_PROFILE");
    if(folder.isEmpty())return 99;
#endif
    const QString id=ui::instanceKey(folder);
    if(args.size()==3&&args[1]=="--apply-update")
        return ui::install::worker(id,args[2].toUInt());

    const auto stage=ui::install::restartStage(args);
    const bool restarting=!stage.isEmpty();
    const bool trayOnly=args.size()==2&&args[1]==ui::trayArgument;
    QString input=!restarting&&!trayOnly&&args.size()>1?QFileInfo(args[1]).absoluteFilePath():QString();
#ifdef LIGHTVIEW_CHECKS
    input=args.value(1)=="--fixture-race"?folder+"/测试 image.png":QString();
#endif
    ui::InstanceLock lock(id);
    auto role=ui::claimInstance(lock,id,input,restarting,trayOnly);
    if(role!=ui::Startup::Primary)return role==ui::Startup::Forwarded?0:1;
    if(!restarting||args[1]=="--update-complete")ui::install::cleanDownloads(ui::install::downloads());
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    ui::Viewer viewer(folder+"/viewer.ini");
    QObject::connect(&server,&QLocalServer::newConnection,&viewer,[&]{
        while(auto socket=server.nextPendingConnection()){
            socket->setReadBufferSize(65536);
            auto receive=[socket,&viewer]{
                if(!socket->canReadLine())return;
                auto path=QString::fromUtf8(socket->readLine().chopped(1));
                socket->write("OK\n");socket->flush();socket->disconnectFromServer();
#ifdef LIGHTVIEW_CHECKS
                recordFixture(path==qEnvironmentVariable("LIGHTVIEW_TEST_PROFILE")+"/测试 image.png"?"forwarded":"wrong file");
#endif
                viewer.restore();
                if(!path.isEmpty()&&QDir::isAbsolutePath(path)&&!path.startsWith("//")&&!path.startsWith("\\"))viewer.load(path);
            };
            QObject::connect(socket,&QLocalSocket::readyRead,&viewer,receive);
            QObject::connect(socket,&QLocalSocket::disconnected,socket,&QObject::deleteLater);
            receive();
        }
    });
    // Publish the pipe only after the receiver is connected. Constructing the
    // viewer can process native messages during simultaneous launches.
    if(!server.listen(id))return 1;
    bool restored=true;
    if(restarting)restored=ui::restoreSession(viewer.prefs,stage,input);
    if(!input.isEmpty()&&(!restarting||QFileInfo(input).isFile()))viewer.load(input,false);
    if(!trayOnly)viewer.show();
    if(restarting){
        ui::install::acknowledge(stage,args[3].toUInt());
        const bool rolledBack=args[1]=="--update-rollback";
        if(rolledBack||!restored){
            const auto warning=!restored?
                ui::uiText("未能恢复全部贴图，临时会话文件已保留。","Some pins could not be restored. The session file was kept."):
                ui::uiText("无法替换程序文件，已恢复原版本。请检查目录权限或文件占用。","The previous version was restored. Check folder permissions and files in use.");
            viewer.tray.showMessage(ui::uiText("轻览","LightView"),warning,QSystemTrayIcon::Warning,8000);
        }
    }
#ifdef LIGHTVIEW_CHECKS
    startFixture(viewer,args,restarting);
#else
    if(!restarting)QTimer::singleShot(1500,&viewer,&ui::Viewer::checkAtStartup);
#endif
    return a.exec();
}
