#pragma once
#include "instance.h"
#include <QtCore/private/qzipreader_p.h>
#include <memory>

namespace ui::install {
// The ZIP never supplies an output path. Only these names are managed by the updater.
inline const QStringList &files(){
    static const QStringList list={
        "Guide.txt","使用说明.txt","LICENSE","THIRD_PARTY.md","docs/DEVELOPMENT.md",
        "licenses/COPYING.RUNTIME","licenses/COPYING3","licenses/COPYING3.LIB",
        "licenses/Qt-LICENSE.txt","licenses/Qt-attributions.json","qt.conf",
        "libgcc_s_seh-1.dll","libstdc++-6.dll","libwinpthread-1.dll",
        "generic/qtuiotouchplugin.dll","iconengines/qsvgicon.dll",
        "imageformats/qgif.dll","imageformats/qicns.dll","imageformats/qico.dll",
        "imageformats/qjpeg.dll","imageformats/qsvg.dll","imageformats/qtga.dll",
        "imageformats/qtiff.dll","imageformats/qwbmp.dll","imageformats/qwebp.dll",
        "platforms/qwindows.dll","styles/qmodernwindowsstyle.dll","tls/qschannelbackend.dll",
        "Qt6Core.dll","Qt6Gui.dll","Qt6Network.dll","Qt6Svg.dll","Qt6Widgets.dll","LightView.exe"
    };
    return list;
}
inline bool safeFile(const QString &path){
    const auto native=QDir::toNativeSeparators(path).toStdWString();
    const DWORD flags=GetFileAttributesW(native.c_str());
    return flags==INVALID_FILE_ATTRIBUTES?GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND:
           !(flags&FILE_ATTRIBUTE_REPARSE_POINT);
}
inline QString downloads(){return QCoreApplication::applicationDirPath()+"/updates";}
// Remove only LightView's versioned partial files. At startup retain anything
// newer than the running build, including a download interrupted by a restart.
inline void cleanDownloads(const QString &path,const QString &keep={}){
    QDir dir(path);
    if(!dir.exists()||!safeFile(path))return;
    static const QRegularExpression owned(R"(\ALightView-([0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6})-[a-f0-9]{64}\.part\z)");
    for(const auto &name:dir.entryList({"LightView-*.part"},QDir::Files|QDir::NoSymLinks)){
        const auto match=owned.match(name);
        if(!match.hasMatch()||name==keep)continue;
        if(keep.isEmpty()&&QVersionNumber::fromString(match.captured(1))>
                QVersionNumber::fromString(QCoreApplication::applicationVersion()))continue;
        if(safeFile(dir.filePath(name)))dir.remove(name);
    }
    if(keep.isEmpty())QDir().rmdir(path);
}
inline bool safeTree(const QString &root){
    if(!safeFile(root))return false;
    for(const auto &name:files()){
        auto path=root+"/"+name;
        if(!safeFile(QFileInfo(path).absolutePath())||!safeFile(path))return false;
    }
    return true;
}
inline bool put(const QString &path,const QByteArray &data){
    if(!QDir().mkpath(QFileInfo(path).absolutePath()))return false;
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly)&&file.write(data)==data.size()&&file.commit();
}
inline bool matchesVersion(const QString &path,const QString &expected){
    const auto file=QDir::toNativeSeparators(path).toStdWString();
    DWORD ignored=0,len=GetFileVersionInfoSizeW(file.c_str(),&ignored);
    if(!len||len>1024*1024)return false;
    QByteArray info(int(len),Qt::Uninitialized);
    if(!GetFileVersionInfoW(file.c_str(),0,len,info.data()))return false;
    void *data=nullptr;UINT size=0;
    if(!VerQueryValueW(info.data(),L"\\StringFileInfo\\040904b0\\ProductName",&data,&size)||
       QString::fromWCharArray(static_cast<const wchar_t*>(data))!="LightView")return false;
    if(!VerQueryValueW(info.data(),L"\\",&data,&size)||size<sizeof(VS_FIXEDFILEINFO))return false;
    auto v=static_cast<const VS_FIXEDFILEINFO*>(data);
    return QVersionNumber(HIWORD(v->dwFileVersionMS),LOWORD(v->dwFileVersionMS),
                          HIWORD(v->dwFileVersionLS)).toString()==expected;
}
inline bool extract(const QString &archive,const QByteArray &expectedHash,const QString &version,const QString &out){
    QFile input(archive);
    if(!input.open(QIODevice::ReadOnly)||input.size()<=0||input.size()>256*1024*1024)return false;
    QCryptographicHash sha(QCryptographicHash::Sha256);
    if(!sha.addData(&input)||sha.result()!=expectedHash||!input.seek(0))return false;
    QZipReader zip(&input);
    if(!zip.isReadable()||zip.count()!=files().size())return false;
    QSet<QString> names;
    qint64 bytes=0;
    for(const auto &entry:zip.fileInfoList()){
        const auto name=entry.filePath;
        if(!entry.isFile||entry.isSymLink||entry.isDir||!files().contains(name)||names.contains(name)||
           entry.size<=0||entry.size>128*1024*1024)return false;
        names.insert(name);bytes+=entry.size;
    }
    if(bytes>512*1024*1024||names.size()!=files().size())return false;
    if(!safeTree(out)||!QDir().mkpath(out))return false;
    for(const auto &entry:zip.fileInfoList()){
        // Qt 6.12 lists UTF-8 names correctly but looks up some ZIP members
        // using the system code page. Never use that lookup key as a disk path.
        auto data=zip.fileData(entry.filePath);
        if(data.isEmpty()&&entry.filePath=="使用说明.txt")
            data=zip.fileData(QString::fromLocal8Bit(entry.filePath.toUtf8()));
        if(data.size()!=entry.size||zip.status()!=QZipReader::NoError||
           !put(out+"/"+entry.filePath,data))return false;
    }
    return matchesVersion(out+"/LightView.exe",version);
}
inline bool sameProcess(HANDLE handle,const QString &expected){
    if(!handle)return false;
    wchar_t name[32768];DWORD length=32768;
    return QueryFullProcessImageNameW(handle,0,name,&length)&&
           QFileInfo(QString::fromWCharArray(name,int(length)))==QFileInfo(expected);
}
inline bool stageName(const QString &name){
    static const QRegularExpression pattern(R"(\A\.LightView-update-[a-zA-Z0-9]{6}\z)");
    return pattern.match(name).hasMatch();
}
inline bool copyAtomic(const QString &from,const QString &to){
    QFile input(from);
    if(!input.open(QIODevice::ReadOnly)||input.size()>128*1024*1024)return false;
    const auto data=input.readAll();
    return data.size()==input.size()&&put(to,data);
}
struct Replacement {
    QString root,stage;
    QStringList changed;
    bool apply(){
        if(!safeTree(root)||!safeTree(stage+"/files")||!safeTree(stage+"/backup"))return false;
        for(const auto &name:files()){
            const auto from=stage+"/files/"+name,to=root+"/"+name,backup=stage+"/backup/"+name;
            if(!QFileInfo::exists(from))return false;
            if(QFileInfo::exists(to)){
                QFile a(from),b(to);
                if(!a.open(QIODevice::ReadOnly)||!b.open(QIODevice::ReadOnly))return false;
                if(a.size()==b.size()&&a.size()<128*1024*1024&&a.readAll()==b.readAll())continue;
                a.close();b.close();
                if(!copyAtomic(to,backup))return false;
            }
            if(!copyAtomic(from,to))return false;
            changed.prepend(name);
        }
        return true;
    }
    bool restore()const{
        bool restored=true;
        for(const auto &name:changed){
            const auto to=root+"/"+name,backup=stage+"/backup/"+name;
            if(!(QFileInfo::exists(backup)?copyAtomic(backup,to):QFile::remove(to)))restored=false;
        }
        return restored;
    }
};
inline bool runDetached(const QString &exe,const QStringList &args,qint64 *pid=nullptr){
    return QProcess::startDetached(exe,args,QFileInfo(exe).absolutePath(),pid);
}
inline QString processId(){return QString::number(QCoreApplication::applicationPid());}
inline HANDLE processHandle(quint32 pid){
    return OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
}
// The helper runs from the verified payload. Its parent and destination are
// fixed by the staging layout, never by a user-supplied destination argument.
inline int worker(const QString &id,quint32 pid){
    const QString here=QCoreApplication::applicationDirPath();
    const QString stage=QFileInfo(here).absolutePath(),root=QFileInfo(stage).absolutePath();
    const auto name=QFileInfo(stage).fileName(),exe=root+"/LightView.exe";
    Handle parent(processHandle(pid));
    if(QFileInfo(here).fileName()!="files"||!stageName(name)||!safeFile(stage)||
       !sameProcess(parent.value,exe)||!safeTree(root))return 2;
    InstanceLock gate(id+"-install");
    if(!gate.acquire(3000)||!put(stage+"/ready",processId().toLatin1()))return 3;
    if(WaitForSingleObject(parent.value,60000)!=WAIT_OBJECT_0||!QFileInfo::exists(stage+"/go"))return 4;
    Replacement update{root,stage,{}};
    auto launch=[&](bool rollback){
        qint64 child=0;
        if(!runDetached(exe,{rollback?"--update-rollback":"--update-complete",name,processId()},&child))return false;
        Handle process(processHandle(DWORD(child)));
        if(!process.value)return QFileInfo::exists(stage+"/started");
        for(int i=0;i<400;++i){
            if(QFileInfo::exists(stage+"/started"))return true;
            if(WaitForSingleObject(process.value,50)==WAIT_OBJECT_0)return QFileInfo::exists(stage+"/started");
        }
        // Never overwrite a running application, even on an unusually slow startup.
        return true;
    };
    if(update.apply()&&launch(false))return 0;
    if(update.restore()&&launch(true))return 0;
    return 5; // Preserve backup if Windows also prevented the rollback.
}
inline QString restartStage(const QStringList &args){
    if(args.size()!=4||(args[1]!="--update-complete"&&args[1]!="--update-rollback")||!stageName(args[2]))return {};
    auto stage=QCoreApplication::applicationDirPath()+"/"+args[2];
    Handle worker(processHandle(args[3].toUInt()));
    if(!safeFile(stage)||!sameProcess(worker.value,stage+"/files/LightView.exe")||
       !QFileInfo::exists(stage+"/go"))return {};
    return stage;
}
inline void acknowledge(const QString &stage,quint32 helperPid){
    if(!put(stage+"/started","ok"))return;
    Handle worker(processHandle(helperPid));
    if(worker.value&&WaitForSingleObject(worker.value,5000)!=WAIT_OBJECT_0)return;
    if(!stageName(QFileInfo(stage).fileName())||!safeFile(stage))return;
    // Cleanup only this transaction's files and empty directories.
    for(const QString &dir:{stage+"/backup",stage+"/files"}){
        if(!safeTree(dir))return;
        for(const auto &file:files()){
            QFile::remove(dir+"/"+file);
            if(file.contains('/'))QDir().rmdir(QFileInfo(dir+"/"+file).absolutePath());
        }
        QDir().rmdir(dir);
    }
    for(const auto &file:{"ready","go","started"})QFile::remove(stage+"/"+file);
    QDir().rmdir(stage);
}
}
