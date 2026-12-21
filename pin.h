#pragma once
#include "marks.h"
#include <cmath>

namespace ui {

inline QString screenshotName(){
    return uiText("轻览截图-","LightView-")+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")+".png";
}

// Keep the editable crop and its marks, never a reference to the whole desktop.
class DesktopPin final : public QWidget {
public:
    QImage image,source;
    QVector<Mark> marks;
    QPointer<QSettings> prefs;
    QString savedPath;
    TrayMenu menu{4};
    DesktopPin(QImage pixels, QRect location, QScreen *monitor, QSettings *config=nullptr)
        : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint |
                           Qt::WindowStaysOnTopHint | Qt::NoDropShadowWindowHint),
          image(std::move(pixels)),source(image),prefs(config),base(location.size()) {
        setAttribute(Qt::WA_DeleteOnClose);
        setAttribute(Qt::WA_TranslucentBackground);
        onLanguageChanged(this,[this]{setWindowTitle(uiText("轻览 · 桌面贴图","LightView · Pin"));});
        setScreen(monitor);
        setGeometry(location);
        setCursor(Qt::OpenHandCursor);
        menu.setWindowFlag(Qt::WindowStaysOnTopHint);
        menu.add(SaveDisk,Caption("保存","Save"),19,[this]{save(false);});
        menu.add(Export,Caption("另存为","Save as"),61,[this]{save(true);});
        menu.add(Pencil,Caption("再次编辑","Edit again"),103,[this]{edit();});
        menu.add(RemoveMark,Caption("销毁","Dismiss pin"),159,[this]{close();});
    }
    void edit();
    void applyCrop(QRect crop,QImage pixels){
        if(crop!=image.rect()){
            const qreal sx=width()/double(image.width()),sy=height()/double(image.height());
            auto origin=pos()+QPoint(qRound(crop.x()*sx),qRound(crop.y()*sy));
            base=QSize(qRound(crop.width()*sx),qRound(crop.height()*sy)).expandedTo({1,1});
            zoom=1;setGeometry(QRect(origin,base));
        }
        image=std::move(pixels);
        update();
    }
private:
    QSize base;
    qreal zoom=1;
    QPoint offset;
    bool dragging=false;

    void saveError(QString message){
        Sheet d(Error,this,message);
        d.setWindowTitle(uiText("贴图保存失败","Could not save pin"));
        constrain(&d,geometry().center()-d.rect().center(),screen());d.exec();
    }
    void saved(const QString &file){
        savedPath=file;
        auto label=new QLabel(this,Qt::ToolTip|Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint);
        label->setAttribute(Qt::WA_TranslucentBackground);
        label->setAttribute(Qt::WA_ShowWithoutActivating);
        label->setAttribute(Qt::WA_TransparentForMouseEvents);
        label->setFont(lvFont(13,500));
        label->setTextFormat(Qt::PlainText);
        label->setStyleSheet("QLabel{background:#312e47;color:white;border-radius:13px;padding:8px 15px;}");
        label->setText(uiText("已保存   ","Saved   ")+QFontMetrics(label->font()).elidedText(QDir::toNativeSeparators(file),Qt::ElideMiddle,360));
        label->adjustSize();
        constrain(label,geometry().center()-label->rect().center(),screen());label->show();
        QTimer::singleShot(1900,label,&QObject::deleteLater);
    }
    void save(bool as){
        auto name=savedPath;
        const QDir folder(saveDirectory(prefs));
        if(as){
            const auto proposed=folder.filePath(screenshotName());
            FilePicker d(this,FilePicker::SavePng,uiText("贴图另存为 PNG","Save pin as PNG"),proposed);
            if(d.exec()!=QDialog::Accepted||d.selectedFiles().isEmpty())return;
            name=d.selectedFiles().first();
            if(!name.endsWith(".png",Qt::CaseInsensitive)){
                name+=".png";
                if(QFileInfo::exists(name)){saveError(uiText("同名 PNG 已存在，请重新指定文件名。","A PNG with this name exists. Choose a new name."));return;}
            }
        }else if(name.isEmpty()){
            if(!folder.exists()&&(!prefs||!prefs->contains("capture/saveDirectory")))QDir().mkpath(folder.absolutePath());
            // Publish only a complete file. A new pin must never replace another pin's PNG.
            QTemporaryFile tmp(folder.filePath(".lightview-XXXXXX"));
            if(tmp.open()&&image.save(&tmp,"PNG")&&tmp.flush()){
                tmp.close();
                const auto first=screenshotName();
                for(int n=0;n<100;++n){
                    name=folder.filePath(n?first.chopped(4)+"-"+QString::number(n)+".png":first);
                    if(QFileInfo::exists(name))continue;
                    if(tmp.rename(name)){tmp.setAutoRemove(false);saved(name);return;}
                    if(!QFileInfo::exists(name))break;
                }
            }
            saveError(uiText("无法写入默认保存位置，请在设置中更换目录或使用“另存为”。","Cannot write to the default folder. Change it in Settings or use Save as."));return;
        }
        QSaveFile file(name);
        if(!file.open(QIODevice::WriteOnly)||!image.save(&file,"PNG")||!file.commit()){
            saveError(uiText("无法保存，请检查磁盘空间和写入权限，或使用“另存为”。","Check disk space and permissions or use Save as."));return;
        }
        saved(name);
    }
    void contextMenuEvent(QContextMenuEvent *e) override {
        if(!dragging)menu.popup(e->reason()==QContextMenuEvent::Keyboard?geometry().center():e->globalPos(),true);
        e->accept();
    }
    void hideEvent(QHideEvent *) override {menu.hide();}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        // Keep transparent parts of PNGs draggable in a layered window.
        if(image.hasAlphaChannel())p.fillRect(rect(),QColor(0,0,0,1));
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(rect(),image);
    }
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()!=Qt::LeftButton)return;
        dragging=true;
        offset=e->globalPosition().toPoint()-pos();
        setCursor(Qt::ClosedHandCursor);
        raise();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(dragging && (e->buttons()&Qt::LeftButton))
            move(e->globalPosition().toPoint()-offset);
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(e->button()!=Qt::LeftButton)return;
        dragging=false;
        setCursor(Qt::OpenHandCursor);
    }
    void wheelEvent(QWheelEvent *e) override {
        if(dragging || !e->angleDelta().y())return;
        // Resize from the original dimensions, keeping the point under the cursor fixed.
        const int span=qMax(base.width(),base.height());
        const qreal low=qMin(1.,48./span);
        const qreal high=qMax(1.,qMin(16.,8192./(span*devicePixelRatioF())));
        zoom=qBound(low,zoom*std::pow(1.15,e->angleDelta().y()/120.),high);
        const QSize next=(base*zoom).expandedTo({1,1});
        if(next==size())return;
        const auto at=e->position();
        QPointF anchor(at.x()*next.width()/width(),at.y()*next.height()/height());
        setGeometry(QRect((e->globalPosition()-anchor).toPoint(),next));
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton)close();
    }
};
} // namespace ui
