#pragma once
#include <QtCore>
#include <QLocalServer>
#include <QLocalSocket>
#include <qt_windows.h>

namespace ui {
inline QString instanceKey(const QString &folder){
    return "LightView-"+QString::fromLatin1(QCryptographicHash::hash(folder.toUtf8(),QCryptographicHash::Sha256).toHex().left(16));
}
class Handle {
public:
    HANDLE value;
    explicit Handle(HANDLE handle):value(handle){}
    Handle(const Handle &)=delete;
    Handle &operator=(const Handle &)=delete;
    ~Handle(){if(value)CloseHandle(value);}
};
class InstanceLock {
    Handle handle;
    bool owned=false;
public:
    explicit InstanceLock(const QString &key):
        handle(CreateMutexW(nullptr,FALSE,(QStringLiteral("Local\\")+key).toStdWString().c_str())){}
    bool valid()const{return handle.value!=nullptr;}
    bool acquire(DWORD timeout=0){
        if(owned)return true;
        if(!valid())return false;
        const DWORD result=WaitForSingleObject(handle.value,timeout);
        return owned=(result==WAIT_OBJECT_0||result==WAIT_ABANDONED);
    }
    void release(){if(owned){ReleaseMutex(handle.value);owned=false;}}
    ~InstanceLock(){release();}
};

inline bool forwardOpen(const QString &id,const QString &input,int timeout,bool requireAck=false){
    QLocalSocket client;
    client.connectToServer(id);
    if(!client.waitForConnected(timeout))return false;
    const QByteArray message=input.toUtf8()+'\n';
    if(client.write(message)!=message.size())return false;
    client.flush();
    if(client.bytesToWrite()&&!client.waitForBytesWritten(2000))return false;
    // Keep the named pipe open until the primary has consumed the request.
    // Older versions only disconnect, without an acknowledgement.
    if(!client.bytesAvailable()&&client.state()==QLocalSocket::ConnectedState)client.waitForReadyRead(5000);
    const bool acknowledged=client.canReadLine()&&client.readLine()=="OK\n";
    client.disconnectFromServer();
    return !requireAck||acknowledged;
}
enum class Startup { Primary, Forwarded, Busy };
// The worker holds a second gate while the program files are being replaced.
// Only the process it restarts may take the main lock during the handoff.
inline Startup claimInstance(InstanceLock &lock,const QString &id,const QString &input,bool restarting,bool trayOnly){
    InstanceLock gate(id+"-install");
    if(!lock.valid()||!gate.valid())return Startup::Busy;
    if(!restarting&&!gate.acquire(45000))return Startup::Busy;
    if(lock.acquire()){
        // LightView 1.10.1 and earlier only expose a local socket.
        if(trayOnly){
            QLocalSocket legacy;
            legacy.connectToServer(id);
            if(legacy.waitForConnected(150))return Startup::Forwarded;
        }else if(!restarting&&forwardOpen(id,input,150))return Startup::Forwarded;
        return Startup::Primary;
    }
    gate.release();
    // A delayed sign-in launch must never raise an existing window.
    if(trayOnly)return Startup::Forwarded;
    if(restarting)return Startup::Busy;
    QElapsedTimer elapsed;elapsed.start();
    do{
        if(forwardOpen(id,input,300,true))return Startup::Forwarded;
        QThread::msleep(60);
    }while(elapsed.elapsed()<8000);
    return Startup::Busy;
}
}
