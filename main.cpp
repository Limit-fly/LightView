#include "viewer.h"
#include <QLocalServer>
#include <QLocalSocket>
#ifdef LIGHTVIEW_CHECKS
#include "tests.h"
#endif

int main(int argc,char **argv){
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication a(argc,argv);
    a.setApplicationName("LightView");
    a.setApplicationVersion("1.10.1");a.setWindowIcon(QIcon(":/app.png"));
    a.setQuitOnLastWindowClosed(false);a.setFont(ui::lvFont(14));
    const auto args=a.arguments();
#ifdef LIGHTVIEW_CHECKS
    return runTests(a,args);
#else
    QString input=args.size()>1?QFileInfo(args[1]).absoluteFilePath():QString();
    QString folder=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QString id="LightView-"+QString::fromLatin1(QCryptographicHash::hash(folder.toUtf8(),QCryptographicHash::Sha256).toHex().left(16));
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalSocket client;
    client.connectToServer(id);
    if(client.waitForConnected(400)){
        client.write(input.toUtf8()+'\n');client.flush();
        if(client.bytesToWrite())client.waitForBytesWritten(1000);
        client.disconnectFromServer();return 0;
    }
    ui::Viewer viewer(folder+"/viewer.ini");
    QObject::connect(&server,&QLocalServer::newConnection,&viewer,[&]{
        while(auto socket=server.nextPendingConnection()){
            socket->setReadBufferSize(65536);
            auto receive=[socket,&viewer]{
                if(!socket->canReadLine())return;
                auto path=QString::fromUtf8(socket->readLine().chopped(1));socket->disconnectFromServer();
                viewer.restore();
                if(!path.isEmpty()&&QDir::isAbsolutePath(path)&&!path.startsWith("//")&&!path.startsWith("\\\\"))viewer.load(path);
            };
            QObject::connect(socket,&QLocalSocket::readyRead,&viewer,receive);
            QObject::connect(socket,&QLocalSocket::disconnected,socket,&QObject::deleteLater);
            receive();
        }
    });
    server.listen(id);
    if(!input.isEmpty())viewer.load(input,false);
    viewer.show();
    return a.exec();
#endif
}

