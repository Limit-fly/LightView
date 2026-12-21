#pragma once
#include <QtCore>

namespace ui {
inline const QString trayArgument=QStringLiteral("--tray");

// Use the current user's Run entry as the source of truth. Portable copies
// share one entry, so an old copy must never remove another copy's command.
class LoginStartup {
    QSettings run;
public:
    explicit LoginStartup(const QString &profile):
#ifdef LIGHTVIEW_CHECKS
        run(profile+".run.ini",QSettings::IniFormat)
#else
        run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),QSettings::NativeFormat)
#endif
    { Q_UNUSED(profile); }
    static QString command(const QString &exe=QCoreApplication::applicationFilePath()){
        return QStringLiteral("\"")+QDir::toNativeSeparators(exe)+"\" "+trayArgument;
    }
    bool enabled()const{
        return run.value("LightView").toString().compare(command(),Qt::CaseInsensitive)==0;
    }
    bool setEnabled(bool enable){
        if(enable){
            if(command().size()>260)return false;
            run.setValue("LightView",command());
        }else if(enabled())run.remove("LightView");
        run.sync();
        return run.status()==QSettings::NoError&&enabled()==enable;
    }
};
}
