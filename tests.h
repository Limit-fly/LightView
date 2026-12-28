#pragma once
#include <QtTest/QTest>
#include <QTcpServer>
#include <QTcpSocket>
#include <QNetworkProxy>
using namespace ui;
#define REQUIRE(x) do {if(!(x))qFatal("FAILED line %d: %s",__LINE__,#x);}while(0)
static void snapshot(QWidget &w,QString s) {
    REQUIRE(w.grab().save(s+".png"));
}
// Compare builds with the same synthetic 4K folder. Timings measure data
// readiness, not desktop composition. No assertions on machine-dependent speed.
static int previewBenchmark(QTemporaryDir &temp){
    QImage image(3840,2160,QImage::Format_RGB32);
    for(int y=0;y<image.height();++y){
        auto row=reinterpret_cast<QRgb*>(image.scanLine(y));
        for(int x=0;x<image.width();++x)row[x]=qRgb(x/12,y/9,(x+y)/20);
    }
    QByteArray jpg,png;
    for(auto data:{&jpg,&png}){
        QBuffer out(data);out.open(QIODevice::WriteOnly);
        REQUIRE(image.save(&out,data==&jpg?"JPG":"PNG"));
    }
    image={};
    for(int i=0;i<48;++i){
        QFile f(temp.filePath(QString::number(i)+(i%2?".jpg":".png")));
        const auto &data=i%2?jpg:png;
        REQUIRE(f.open(QIODevice::WriteOnly)&&f.write(data)==data.size());
    }
    for(int delay:{0,500,0,500,0,500}){
        Viewer v(temp.filePath("bench.ini"));
        v.show();v.hoverTimer.stop();
        REQUIRE(v.load(temp.filePath("0.png")));
        v.setGeometry(0,0,480,576);v.reset();
        auto &p=v.previews;
        if(delay)QTest::qWait(delay);
        QElapsedTimer t;
        auto waitFor=[&](int start,int count){
            for(;;){
                bool ready=true;
                for(int i=start;i<start+count;++i)ready&=!p.imageRect(i).isEmpty();
                if(ready)return t.elapsed();
                REQUIRE(t.elapsed()<15000);
                QCoreApplication::processEvents();QThread::msleep(1);
            }
        };
        t.start();v.previewBtn->click();
        REQUIRE(p.isVisible()&&p.height()==576&&p.rowHeight()==96);
        const auto first=waitFor(0,1),page=waitFor(0,6);
        v.previewBtn->click();t.restart();v.previewBtn->click();
        const auto again=waitFor(0,6);
        QTest::qWait(450);
        QWheelEvent wheel({40,40},p.mapToGlobal(QPoint(40,40)),{},{0,-360},Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        t.restart();QApplication::sendEvent(&p,&wheel);REQUIRE(p.offset==288);
        const auto scroll=waitFor(3,6);
        qInfo()<<"PREVIEW ms delay"<<delay<<"first"<<first<<"six"<<page<<"reopen"<<again<<"scroll3"<<scroll;
    }
    return 0;
}
static int navigationBenchmark(QTemporaryDir &temp){
    QImage image(6000,4000,QImage::Format_RGB32);
    for(int y=0;y<image.height();++y){
        auto row=reinterpret_cast<QRgb*>(image.scanLine(y));
        for(int x=0;x<image.width();++x)row[x]=qRgb(x/24,y/16,(x+y)/40);
    }
    const auto file=[&](int i){return temp.filePath(QString::number(i)+(i%2?".jpg":".png"));};
    for(int i=0;i<5;++i){
        image.setPixelColor(0,0,QColor(i*40,30,100));
        REQUIRE(image.save(file(i)));
    }
    image={};
    for(int i:{0,1}){
        QElapsedTimer t;t.start();
        QFile f(file(i));REQUIRE(f.open(QIODevice::ReadOnly));
        auto bytes=f.readAll();auto io=t.nsecsElapsed();
        auto decoded=QImage::fromData(bytes);auto decode=t.nsecsElapsed();
        auto scaled=decoded.scaled(900,600,Qt::KeepAspectRatio,Qt::SmoothTransformation);
        REQUIRE(!scaled.isNull());
        qInfo()<<"STAGES"<<(i?"JPEG":"PNG")<<"read"<<io/1e6<<"decode"<<(decode-io)/1e6<<"fit"<<(t.nsecsElapsed()-decode)/1e6;
    }
    Viewer v(temp.filePath("nav.ini"));v.show();v.hoverTimer.stop();
    REQUIRE(v.load(file(2)));v.resize(900,600);v.reset();
    for(int index:{3,4,3,2,1,0,1,2}){
        QTest::qWait(1200);
        const int dir=index-v.position;
        v.syncHover(v.rect().center());
        QElapsedTimer timer;timer.start();
        if(index%2)QTest::keyClick(&v,dir>0?Qt::Key_Right:Qt::Key_Left);
        else (dir>0?v.nextBtn:v.prevBtn)->click();
        const auto returned=timer.nsecsElapsed();
        REQUIRE(QTest::qWaitFor([&]{return v.position==index;},8000));
        REQUIRE(v.filePath==file(index)&&v.cache.size()==QSize(900,600));
        qInfo()<<"NAV ms"<<index<<"handler"<<returned/1e6<<"ready"<<timer.nsecsElapsed()/1e6;
    }
    return 0;
}
static void awaitImage(Viewer &v,int index){
    REQUIRE(QTest::qWaitFor([&]{return v.wanted<0&&v.position==index;},5000));
}
static void checkNeighbors(Viewer &v,const QTemporaryDir &temp){
    const QString dir=temp.filePath("navigation");
    REQUIRE(QDir().mkpath(dir));
    auto path=[&](int i){return dir+QString("/frame %1.png").arg(i);};
    auto write=[&](int i,QColor color,QSize size){
        QImage img(size,QImage::Format_RGB32);img.fill(color);
        REQUIRE(img.save(path(i)));
    };
    for(int i=0;i<7;++i)write(i,QColor(20*i,110,200),{1280,720});
    QFile corrupt(path(7));REQUIRE(corrupt.open(QIODevice::WriteOnly));
    corrupt.write("invalid");corrupt.close();
    write(8,Qt::blue,{720,1280});
    REQUIRE(v.load(path(2)));
    auto waitPair=[&]{
        REQUIRE(QTest::qWaitFor([&]{return v.workers==0&&!v.fitTimer.isActive()&&v.nearby.size()==2;},5000));
        REQUIRE(v.nearby.contains(v.position-1)&&v.nearby.contains(v.position+1));
    };
    waitPair();
    const auto frame=v.geometry();
    const auto before=v.picture.cacheKey(),after=v.nearby.value(3).original.cacheKey();
    const auto fitted=v.nearby.value(3).fitted.cacheKey();
    v.syncHover(v.rect().center());QTest::mouseClick(v.nextBtn,Qt::LeftButton);
    REQUIRE(v.position==3&&v.picture.cacheKey()==after&&v.cache.cacheKey()==fitted);
    REQUIRE(v.imageName=="frame 3.png");
    REQUIRE(v.picture.pixelColor(0,0)==QColor(60,110,200)&&v.geometry()==frame);
    QTest::keyClick(&v,Qt::Key_Left);
    REQUIRE(v.position==2&&v.picture.cacheKey()==before&&v.zoom==v.fit());
    REQUIRE(v.imageName=="frame 2.png");
    waitPair();
    write(3,Qt::red,{800,600});
    v.step(1);awaitImage(v,3);
    REQUIRE(v.picture.size()==QSize(800,600)&&v.picture.pixelColor(0,0)==Qt::red);
    v.clearNavigation();v.step(1);v.step(1);v.step(1);v.step(-1);
    REQUIRE(v.position==3&&v.wanted==5&&v.workers<=2);
    awaitImage(v,5);waitPair();
    REQUIRE(v.picture.pixelColor(0,0)==QColor(100,110,200));
    v.step(1);awaitImage(v,6);v.step(1);awaitImage(v,7);
    REQUIRE(v.filePath==path(8)&&v.picture.size()==QSize(720,1280)&&!v.nextBtn->isEnabled());
    v.clearNavigation();v.step(-1);
    REQUIRE(v.load(temp.filePath("图1.PNG")));
    REQUIRE(QTest::qWaitFor([&]{return v.workers==0;},5000));
    REQUIRE(v.filePath.endsWith("图1.PNG")&&v.position==0&&v.nearby.size()==1);
    v.hide();REQUIRE(v.nearby.isEmpty()&&v.wanted<0);
    v.show();v.hoverTimer.stop();v.activateWindow();v.setFocus();QTest::qWait(90);
    qInfo()<<"PASS adjacent originals and fitted frames, instant button/key hits, replacement, bursts, damaged files and stale results";
}
static void checkQualityEncoding(const QDir &folder){
    QImage image(189,116,QImage::Format_RGB32);
    for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x)
        image.setPixel(x,y,qRgb((13*x+7*y)%256,(x*y)%256,(y*23+x)%256));
    QSettings settings(folder.filePath("quality.ini"),QSettings::IniFormat);
    REQUIRE(imageQuality(nullptr)==90&&imageQuality(&settings)==90);
    for(int invalid:{-1,0,101}){
        settings.setValue(imageQualityKey,invalid);
        REQUIRE(imageQuality(&settings)==90);
    }
    for(auto fmt:CopyFormat::available({})){
        QByteArray previous;
        for(int value:{1,45,90,100}){
            fmt.quality=value;
            const auto path=folder.filePath("quality."+fmt.extensions.first());
            REQUIRE(writeImageCopy(path,{},image,fmt).isEmpty());
            QFile file(path);REQUIRE(file.open(QIODevice::ReadOnly));
            const auto bytes=file.readAll();
            if(fmt.codec=="jpeg"||fmt.codec=="webp"){
                QBuffer encoded;REQUIRE(encoded.open(QIODevice::WriteOnly));
                REQUIRE(image.save(&encoded,fmt.codec.constData(),value));
                REQUIRE(bytes==encoded.data()&&bytes!=previous);
            }else if(!previous.isEmpty()&&fmt.codec!="tiff")REQUIRE(bytes==previous);
            previous=bytes;
        }
    }
    qInfo()<<"PASS quality: actual JPG/WebP encoder output at 1, 45, 90 and 100 percent";
}
static void checkCopyFormats(Viewer &v,const QTemporaryDir &temp,const QImage &expected){
    const QDir folder(temp.filePath("navigation/copies"));
    REQUIRE(QDir().mkpath(folder.path()));
    checkQualityEncoding(folder);
    const auto formats=CopyFormat::available("png");
    REQUIRE(formats.size()>=5);
    for(const auto &fmt:formats){
        const QString ext=fmt.extensions.first();
        const QString path=folder.filePath("导出."+ext);
        REQUIRE(v.writeTransformedCopy(path,v.filePath,v.picture,v.rotation.imageTransform(),fmt).isEmpty());
        QImageReader reader(path);
        reader.setDecideFormatFromContent(true);
        REQUIRE(CopyFormat::canonical(reader.format())==fmt.codec);
        const auto saved=reader.read();
        REQUIRE(!saved.isNull()&&saved.size()==expected.size());
        const auto corner=saved.pixelColor(0,0);
        if(fmt.whiteBackground())REQUIRE(corner.alpha()==255&&corner.red()>245&&corner.green()>245&&corner.blue()>245);
        else REQUIRE(corner.alpha()==0);
        CopyPicker picker(&v,folder,QFileInfo(path),QString::fromLatin1(reader.format()).toUpper());
        REQUIRE(picker.outputFormat().codec==fmt.codec);
        REQUIRE(picker.selectedFiles().first().endsWith(uiText("-副本.","-copy.")+ext));
    }
    CopyPicker fallback(&v,folder,QFileInfo(folder.filePath("原图.svg")),"SVG");
    REQUIRE(fallback.outputFormat().codec=="png"&&fallback.selectedFiles().first().endsWith(".png"));
    CopyPicker jpeg(&v,folder,QFileInfo(folder.filePath("样图.1.JPEG")),"JPEG");
    REQUIRE(jpeg.outputFormat().codec=="jpeg"&&jpeg.selectedFiles().first().endsWith(".JPEG"));
    REQUIRE(!v.writeTransformedCopy(folder.filePath("wrong.jpg"),v.filePath,v.picture,{},formats.first()).isEmpty());
    REQUIRE(!QFileInfo::exists(folder.filePath("wrong.jpg")));
    qInfo()<<"PASS copy formats, encoder signatures, original format, SVG fallback, alpha and white backgrounds";
}
static void checkRotation(Viewer &v,const QTemporaryDir &temp){
    const auto dir=temp.filePath("navigation/rotate");
    REQUIRE(QDir().mkpath(dir));
    const auto source=dir+"/样图 1.png",copy=dir+"/rotated.png";
    QImage image(240,120,QImage::Format_ARGB32);
    image.fill(QColor("#624bc9"));
    {QPainter p(&image);p.fillRect(0,0,60,60,QColor("#ffe7a0"));}
    REQUIRE(image.save(source)&&v.load(source));
    v.resize(640,360);v.reset();
    auto &bar=v.rotation;
    auto hover=[&]{v.syncHover(v.rect().center());};
    hover();
    REQUIRE(v.imageCounter()==uiText("（1/1）"," (1/1)")&&bar.isVisible()&&bar.slider->isVisible());
    REQUIRE(bar.left->toolTip()==uiText("向左旋转 90°","Rotate left 90°"));
    REQUIRE(bar.save->toolTip()==uiText("图片另存为","Save image as"));
    REQUIRE(bar.horizontal->toolTip()==uiText("水平翻转","Flip horizontally"));
    REQUIRE(bar.vertical->toolTip()==uiText("垂直翻转","Flip vertically"));
    REQUIRE(bar.restore->toolTip()==uiText("复位角度和方向","Reset rotation and flips"));
    auto click=[&](Button *b){hover();QTest::mouseClick(b,Qt::LeftButton);};
    auto result=[&]{return v.transformedImage(v.picture,bar.imageTransform());};
    auto angle=[&]{return bar.degrees->value();};
    const auto originalKey=v.picture.cacheKey();
    const auto marker=image.pixelColor(2,2);
    click(bar.horizontal);
    REQUIRE(bar.horizontal->isChecked()&&result().pixelColor(237,2)==marker);
    REQUIRE(v.grab().toImage().pixelColor((QPoint(540,85)*v.devicePixelRatioF()))==marker);
    click(bar.vertical);
    REQUIRE(result().pixelColor(237,117)==marker);
    click(bar.horizontal);
    REQUIRE(!bar.horizontal->isChecked()&&result().pixelColor(2,117)==marker);
    click(bar.vertical);
    REQUIRE(bar.imageTransform().isIdentity()&&result().cacheKey()==originalKey);
    click(bar.horizontal);click(bar.right);
    REQUIRE(result().pixelColor(117,237)==marker);
    click(bar.vertical);click(bar.restore);
    REQUIRE(!bar.horizontal->isChecked()&&!bar.vertical->isChecked()&&bar.imageTransform().isIdentity());
    REQUIRE(angle()==0&&bar.slider->value()==0&&result().cacheKey()==originalKey);
    hover(); // Reset refits the canvas and recomputes hover from the system pointer.
    auto field=bar.degrees->findChild<QLineEdit*>();
    REQUIRE(field&&field->isVisible()&&field->width()>=field->fontMetrics().horizontalAdvance("-359.9°")+6);
    QTest::mouseClick(bar.left,Qt::LeftButton);
    REQUIRE(angle()==-90&&v.rotatedSize()==QSizeF(120,240)&&v.imageBounds().height()==360);
    REQUIRE(result().pixelColor(2,237)==marker);
    hover();QTest::mouseClick(bar.right,Qt::LeftButton);
    REQUIRE(angle()==0&&v.rotatedSize()==image.size());
    hover();QTest::mouseClick(bar.right,Qt::LeftButton);
    REQUIRE(angle()==90&&result().pixelColor(117,2)==marker);
    click(bar.horizontal);REQUIRE(result().pixelColor(2,2)==marker);
    click(bar.vertical);REQUIRE(result().pixelColor(2,237)==marker);
    REQUIRE(!v.writeTransformedCopy(source,source,v.picture,bar.imageTransform(),CopyFormat::available("png").first()).isEmpty());
    click(bar.restore);
    hover();bar.slider->setSliderDown(true);bar.slider->setValue(37);
    REQUIRE(angle()==37&&bar.slider->value()==37);
    bar.slider->setSliderDown(false);
    hover();bar.degrees->setFocus();bar.degrees->selectAll();
    QTest::keyClicks(bar.degrees,"21.5");QTest::keyClick(bar.degrees,Qt::Key_Return);
    REQUIRE(angle()==21.5&&v.zoom==v.fit()&&v.imageBounds().width()<=641&&v.imageBounds().height()<=361);
    REQUIRE(field->text()=="21.5°"&&field->width()>=field->fontMetrics().horizontalAdvance(field->text())+6);
    click(bar.horizontal);
    REQUIRE(angle()==-21.5&&bar.horizontal->isChecked()&&!bar.vertical->isChecked());
    hover();snapshot(v,english?"rotate-en":"rotate-zh");
    const auto expected=result();
    REQUIRE(expected.hasAlphaChannel()&&expected.pixelColor(0,0).alpha()==0);
    checkCopyFormats(v,temp,expected);
    v.setZoom(v.fit()*2,v.rect().center());hover();
    QTimer::singleShot(120,&v,[&]{
        auto f=dynamic_cast<CopyPicker*>(QApplication::activeModalWidget());
        REQUIRE(f&&f->windowTitle()==uiText("图片另存为","Save image as"));
        auto entry=f->findChild<QLineEdit*>("fileNameEdit");REQUIRE(entry);
        auto types=f->findChild<QComboBox*>("fileTypeCombo");
        REQUIRE(types&&types->count()>=5&&f->outputFormat().codec=="png");
        auto quality=f->findChild<QSlider*>();
        REQUIRE(quality&&!quality->isVisible()&&quality->value()==90);
        REQUIRE(types->accessibleName()==uiText("图片格式","Image format"));
        const QString base="样图.1"+uiText("-副本","-copy");
        entry->setText(base+".png");
        QTest::keyClick(types,Qt::Key_Down);
        REQUIRE(f->outputFormat().codec=="jpeg"&&entry->text()==base+".jpg");
        REQUIRE(quality->isVisible()&&quality->accessibleName()==uiText("图片保存质量","Image quality"));
        REQUIRE(quality->mapTo(f,QPoint()).y()>types->mapTo(f,types->rect().bottomLeft()).y());
        snapshot(*f,english?"format-en":"format-zh");
        quality->setValue(62);
        REQUIRE(f->outputFormat().quality==62);
        QTest::keyClick(types,Qt::Key_Down);
        REQUIRE(f->outputFormat().codec=="bmp"&&entry->text()==base+".bmp");
        REQUIRE(!quality->isVisible());
        QTest::keyClick(types,Qt::Key_Down);
        REQUIRE(f->outputFormat().codec=="webp"&&entry->text()==base+".webp");
        REQUIRE(quality->isVisible()&&f->outputFormat().quality==62);
        snapshot(*f,english?"webp-en":"webp-zh");
        types->setCurrentIndex(0);
        entry->setText(copy.chopped(4));f->accept();
        REQUIRE(f->result()==QDialog::Accepted&&f->selectedFiles()==QStringList{copy});
    });
    QTest::mouseClick(bar.save,Qt::LeftButton);
    REQUIRE(QImage(source).convertToFormat(image.format())==image);
    REQUIRE(QImage(copy).convertToFormat(QImage::Format_ARGB32)==expected.convertToFormat(QImage::Format_ARGB32));
    REQUIRE(QTest::qWaitFor([&]{return v.neighbors.size()==2;},3000));
    REQUIRE(angle()==-21.5&&bar.horizontal->isChecked()&&v.imageCounter().contains("/2"));
    v.syncHover({-1,-1});REQUIRE(!bar.isVisible());
    const int target=1-v.position;
    v.navigate(target,0);awaitImage(v,target);
    REQUIRE(bar.imageTransform().isIdentity()&&angle()==0&&bar.slider->value()==0&&v.filePath==copy);
    REQUIRE(!bar.horizontal->isChecked()&&!bar.vertical->isChecked());
    qInfo()<<"PASS horizontal and vertical flips, visible axes, combined rotation, one-click reset and exported pixels";
    REQUIRE(v.imageCounter().contains(QString::number(target+1)+"/2"));
    qInfo()<<"PASS folder counter, left/right rotation, slider, typed angle, PNG copy, source and reset";
}
static void checkPreviews(Viewer &v,const QTemporaryDir &temp){
    const auto dir=temp.filePath("preview 图片");
    REQUIRE(QDir().mkpath(dir));
    auto file=[&](int i){return dir+QString("/样图 %1.png").arg(i);};
    for(int i=1;i<=20;++i){
        QImage frame(i%3?QSize(600,408):QSize(220,410),QImage::Format_ARGB32);
        frame.fill(Qt::transparent);
        QPainter p(&frame);
        QLinearGradient sky(0,0,0,frame.height());
        sky.setColorAt(0,QColor::fromHsv((205+31*i)%360,156,152));
        sky.setColorAt(1,QColor::fromHsv((265+31*i)%360,75,248));
        p.fillRect(frame.rect(),sky);p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(QColor("#ffe6af"));p.setPen(Qt::NoPen);
        p.drawEllipse(QPoint(frame.width()*2/3,124),53,53);
        for(int j=0;j<3;++j){
            p.setBrush(QColor(31,22,75,60+32*j));
            p.drawEllipse(QPoint(frame.width()*(j%2),445+j*66),frame.width()*5/4,255+i%4*18);
        }
        p.end();REQUIRE(frame.save(file(i)));
    }
    const auto previous=v.geometry();
    REQUIRE(v.load(file(1))&&v.geometry()==previous);
    v.resize(600,408);v.reset();v.syncHover(v.rect().center());
    auto &panel=v.previews;
    REQUIRE(!panel.isVisible()&&v.previewBtn->isVisible()&&!v.previewBtn->isChecked());
    REQUIRE(v.previewBtn->toolTip()==uiText("显示预览","Show previews"));
    auto enter=[](QWidget *w,QPoint pt){
        QEnterEvent ev(pt,w->mapTo(w->window(),pt),w->mapToGlobal(pt));
        QApplication::sendEvent(w,&ev);
    };
    auto leave=[](QWidget *w){QEvent ev(QEvent::Leave);QApplication::sendEvent(w,&ev);};
    auto hoverButton=[&]{
        v.syncHover(v.previewBtn->geometry().center());
        enter(v.previewBtn,v.previewBtn->rect().center());
        REQUIRE(v.previewHint&&v.previewBtn->x()>v.width()/2);
        REQUIRE(v.previewBtn->geometry().right()+7==v.minus->x());
        REQUIRE(v.previewBtn->y()==v.closeBtn->y());
        REQUIRE(captionText(v.previewBtn->text(),v.previewHintArea().width())==v.previewBtn->text());
        REQUIRE(!v.previewHintArea().intersects(v.imageNameArea()));
        REQUIRE(!v.imageNameArea().intersects(v.previewBtn->geometry()));
        REQUIRE(v.imageName==QFileInfo(v.filePath).fileName());
    };
    leave(v.previewBtn);
    const QRect hintArea(8,12,v.previewBtn->x()-16,v.previewBtn->height());
    const auto plain=v.grab(hintArea).toImage();
    hoverButton();
    REQUIRE(v.grab(hintArea).toImage()!=plain);
    snapshot(v,english?"show-en":"show-zh");
    leave(v.previewBtn);REQUIRE(!v.previewHint&&v.grab(hintArea).toImage()==plain);
    auto toggle=[&]{v.syncHover(v.rect().center());QTest::mouseClick(v.previewBtn,Qt::LeftButton);};
    auto ready=[&](int i){
        for(int n=0;n<200&&panel.imageRect(i).isEmpty();++n)QTest::qWait(10);
        REQUIRE(!panel.imageRect(i).isEmpty());
    };
    // Before opening the strip only its first screen should warm up.
    REQUIRE(!panel.imageRect(0).isEmpty());
    for(int i=1;i<=4;++i)ready(i);
    REQUIRE(!panel.isVisible()&&panel.imageRect(5).isEmpty()&&panel.imageRect(19).isEmpty());
    auto aligned=[&]{
        REQUIRE(panel.height()==v.height()&&panel.y()==v.y());
        REQUIRE(panel.x()==v.geometry().right()+1+Previews::gap);
    };
    v.move(v.screen()->availableGeometry().right()+1-v.width(),v.y());
    const auto rightEdge=v.geometry();
    toggle();REQUIRE(v.geometry()==rightEdge);
    REQUIRE(panel.isVisible()&&panel.testAttribute(Qt::WA_TranslucentBackground));
    REQUIRE(panel.geometry().right()<=v.screen()->availableGeometry().right());
    REQUIRE(!panel.geometry().intersects(v.nextBtn->geometry().translated(v.pos())));
    for(auto size:{QSize(280,156),QSize(600,408)}){
        QRect bounds=rightEdge;
        bounds.setLeft(bounds.right()+1-size.width());bounds.setHeight(size.height());
        v.setGeometry(bounds);v.reset();hoverButton();
        REQUIRE(v.geometry()==bounds&&panel.geometry().top()>v.y()+v.previewBtn->geometry().bottom());
        REQUIRE(!panel.geometry().intersects(v.previewHintArea().translated(v.pos())));
        REQUIRE(!panel.geometry().intersects(v.rotation.geometry().translated(v.pos())));
        REQUIRE(!v.rotation.geometry().intersects(v.grip->geometry()));
        QRect last;
        auto &bar=v.rotation;
        const QList<QWidget*> controls{bar.left,bar.degrees,bar.right,bar.horizontal,bar.vertical,bar.restore,bar.save};
        for(auto control:controls){
            REQUIRE(control->isVisible()&&bar.rect().contains(control->geometry()));
            REQUIRE(!last.intersects(control->geometry()));
            last=control->geometry();
        }
        REQUIRE(v.rotation.degrees->findChild<QLineEdit*>()->width()>=60);
        if(size.width()==280)snapshot(v,english?"narrow-en":"narrow-zh");
        for(auto b:{v.prevBtn,v.nextBtn,v.previewBtn,v.minus,v.closeBtn})
            REQUIRE(!panel.geometry().intersects(b->geometry().translated(v.pos())));
        REQUIRE(!panel.geometry().intersects(v.grip->geometry().translated(v.pos())));
        leave(v.previewBtn);
    }
    v.move(v.screen()->availableGeometry().center()-v.rect().center()-QPoint(70,0));
    aligned();
    REQUIRE(v.previewBtn->toolTip()==uiText("隐藏预览","Hide previews"));
    REQUIRE(v.neighbors.size()==20&&panel.maximum()>0&&panel.offset==0);
    // Parallel decodes can finish out of order. Establish that all ten
    // thumbnails are present before testing instant reuse on reopen.
    for(int i=0;i<=9;++i)ready(i);
    REQUIRE(panel.imageRect(10).isEmpty()&&panel.imageRect(19).isEmpty());
    toggle();REQUIRE(!panel.isVisible());toggle();
    for(int i=0;i<=9;++i)REQUIRE(!panel.imageRect(i).isEmpty());
    REQUIRE(panel.grab().toImage().pixelColor(1,1).alpha()<=1);
    REQUIRE(panel.imageRect(2).width()<panel.imageRect(2).height());
    REQUIRE(panel.imageRect(0).bottom()<panel.imageRect(1).top());
    const int lang=languageMode;
    hoverButton();
    setLanguage(english?Chinese:English);
    REQUIRE(v.previewBtn->accessibleName()==uiText("隐藏预览","Hide previews"));
    REQUIRE(v.previewHint&&v.previewBtn->text()==uiText("隐藏预览","Hide previews"));
    REQUIRE(panel.windowTitle()==uiText("文件夹预览","Folder previews"));
    setLanguage(lang);
    hoverButton();
    QPixmap combined(v.width()+Previews::panelWidth+Previews::gap,v.height());
    combined.fill(Qt::transparent);
    {QPainter p(&combined);p.drawPixmap(0,0,v.grab());p.drawPixmap(v.width()+Previews::gap,0,panel.grab());}
    REQUIRE(combined.save(english?"preview-en.png":"preview-zh.png"));
    leave(v.previewBtn);leave(&panel);
    const auto noName=panel.grab().toImage();
    enter(&panel,panel.imageRect(1).center());
    REQUIRE(panel.grab().toImage()!=noName);
    snapshot(panel,english?"name-en":"name-zh");
    leave(&panel);REQUIRE(panel.grab().toImage()==noName);
    qInfo()<<"PASS right-side preview hints, filename, language switch and minimum window";
    const double zoom=v.zoom;
    auto wheel=[&](QWidget &w,int ticks,int pixels=0){
        auto c=w.rect().center();
        QWheelEvent e(c,w.mapToGlobal(c),QPoint(0,pixels),QPoint(0,ticks*120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QApplication::sendEvent(&w,&e);
    };
    wheel(panel,0,-13);REQUIRE(panel.offset==13);
    wheel(panel,-2);REQUIRE(panel.offset==13+panel.rowHeight()*2&&zoom==v.zoom);
    REQUIRE(!panel.imageRect(6).isEmpty());
    ready(11);REQUIRE(panel.imageRect(19).isEmpty());
    wheel(panel,-100);REQUIRE(panel.offset==panel.maximum()&&zoom==v.zoom);
    ready(19);
    wheel(panel,1);ready(14);ready(13);
    wheel(panel,-1);
    qInfo()<<"PASS first-screen warmup, cached reopen, bounded forward and reverse prefetch";
    const auto before=v.geometry();
    QTest::mouseClick(&panel,Qt::LeftButton,Qt::NoModifier,panel.imageRect(19).center());
    awaitImage(v,19);
    REQUIRE(v.filePath==file(20)&&v.position==19&&panel.selected==19&&!v.nextBtn->isEnabled());
    REQUIRE(v.geometry()==before);aligned();
    ready(17);
    QTest::mouseClick(&panel,Qt::LeftButton,Qt::NoModifier,panel.imageRect(17).center());
    awaitImage(v,17);
    REQUIRE(v.filePath==file(18)&&v.geometry()==before);
    v.syncHover(v.rect().center());v.syncHover({80,64});
    REQUIRE(!v.imageBounds().contains(QPoint(80,64))&&v.previewBtn->isVisible());
    QTest::mouseClick(&panel,Qt::LeftButton,Qt::NoModifier,panel.imageRect(19).center());
    awaitImage(v,19);
    REQUIRE(v.position==19);
    wheel(panel,100);REQUIRE(panel.offset==0);
    QTest::keyClick(&v,Qt::Key_Left);
    awaitImage(v,18);
    REQUIRE(v.position==18&&panel.selected==18&&panel.offset>0);
    wheel(v,1);REQUIRE(v.zoom>v.fit());
    v.move(v.pos()-QPoint(20,8));aligned();
    v.resize(420,205);v.reset();aligned();
    v.hide();REQUIRE(!panel.isVisible());
    v.show();QTest::qWait(40);v.hoverTimer.stop();REQUIRE(panel.isVisible());aligned();
    REQUIRE(QFile::remove(file(1)));
    for(int n=0;n<60&&v.neighbors.size()!=19;++n)QTest::qWait(20);
    REQUIRE(v.neighbors.size()==19&&panel.selected==17);
    const auto resized=v.geometry();
    wheel(panel,-100);
    REQUIRE(v.load(temp.filePath("图1.PNG"))&&v.geometry()==resized);
    ready(0);REQUIRE(panel.maximum()==0&&panel.offset==0&&v.neighbors.size()==2);
    ready(1);QTest::qWait(50);
    REQUIRE(panel.imageRect(2).isEmpty()&&panel.imageRect(18).isEmpty());
    toggle();REQUIRE(!panel.isVisible()&&!v.previewBtn->isChecked()&&v.geometry()==resized);
    v.syncHover({-1,-1});REQUIRE(!v.previewBtn->isVisible());
    qInfo()<<"PASS transparent previews, toggle, wheel isolation, click, navigation, folder changes, move, resize and hide";
}
static void checkViewerEdges(Viewer &v){
    const QRect available=v.screen()->availableGeometry();
    QRect base(QPoint(),QSize(464,252));
    base.moveCenter(available.center());
    v.setGeometry(base);v.reset();
    auto drag=[&](QPoint local,QPoint distance){
        auto global=v.mapToGlobal(local);
        auto send=[&](QEvent::Type type,QPoint where){
            QMouseEvent e(type,v.mapFromGlobal(where),where,type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                          type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(&v,&e);
        };
        send(QEvent::MouseButtonPress,global);
        REQUIRE(v.resizeEdges&&!v.dragging&&!v.panning);
        send(QEvent::MouseMove,global+distance/2);
        send(QEvent::MouseMove,global+distance);
        send(QEvent::MouseButtonRelease,global+distance);
        REQUIRE(!v.resizeEdges&&v.customFrame);
        const auto drawn=v.imageBounds().size();
        REQUIRE(qAbs(drawn.width()/drawn.height()-v.picture.width()/double(v.picture.height()))<1e-7);
    };
    for(bool magnified:{false,true}){
        for(QPoint delta:{QPoint(-28,0),QPoint(28,0),QPoint(0,-24),QPoint(0,24),
                          QPoint(-28,-24),QPoint(28,-24),QPoint(-28,24),QPoint(28,24)}){
            v.setGeometry(base);v.reset();
            if(magnified)v.setZoom(v.fit()*2.2,v.rect().center());
            const auto original=v.imageBounds().translated(v.pos());
            auto point=[&]{
                return QPoint(delta.x()==0?v.width()/2:delta.x()<0?2:v.width()-3,
                              delta.y()==0?v.height()/2:delta.y()<0?2:v.height()-3);
            };
            v.syncHover(point());
            if(!delta.x())REQUIRE(v.cursor().shape()==Qt::SizeVerCursor);
            if(!delta.y())REQUIRE(v.cursor().shape()==Qt::SizeHorCursor);
            drag(point(),delta);
            REQUIRE(v.geometry()==base.adjusted(qMin(0,delta.x()),qMin(0,delta.y()),qMax(0,delta.x()),qMax(0,delta.y())));
            if(magnified)REQUIRE(v.imageBounds().translated(v.pos())==original);
            else REQUIRE(qAbs(v.zoom-v.fit())<1e-7&&v.pan.isNull());
            drag(point(),-delta);REQUIRE(v.geometry()==base);
        }
    }
    v.reset();drag({2,2},{2000,2000});
    REQUIRE(v.size()==QSize(280,156)&&v.geometry().bottomRight()==base.bottomRight());
    drag({v.width()-2,v.height()-2},{20000,20000});
    REQUIRE(v.geometry().bottomRight()==available.bottomRight());
    v.setGeometry(base);v.reset();
    drag({v.width()-2,v.height()/2},{64,0});
    const auto expanded=v.geometry();
    v.step(1);awaitImage(v,1);REQUIRE(v.geometry()==expanded);
    v.step(-1);awaitImage(v,0);REQUIRE(v.geometry()==expanded);
    v.syncHover({v.width()-2,v.height()/2});snapshot(v,"edge-drag");
    v.syncHover({-1,-1});REQUIRE(!v.frameHover&&!v.hotEdges&&!v.grip->isVisible()&&!v.closeBtn->isVisible());
    REQUIRE(v.cursor().shape()==Qt::ArrowCursor);
    const auto path=v.filePath;
    REQUIRE(v.load(path)&&v.customFrame&&v.geometry()==expanded);
    qInfo()<<"PASS viewer four sides, four corners, fixed opposite edge, anchored zoom, fit, limits, navigation and hover";
}
static void chooseOutput(QWidget *owner,const QByteArray &initial,int index,const QString &output,const QString &shot={}){
    QTimer::singleShot(150,owner,[=]{
        auto picker=dynamic_cast<CopyPicker*>(QApplication::activeModalWidget());
        REQUIRE(picker&&picker->outputFormat().codec==initial);
        auto types=picker->findChild<QComboBox*>("fileTypeCombo");
        auto entry=picker->findChild<QLineEdit*>("fileNameEdit");
        REQUIRE(types&&entry&&types->count()>=5);
        auto quality=picker->findChild<QSlider*>();REQUIRE(quality);
        REQUIRE(quality->isVisible()==picker->outputFormat().adjustableQuality());
        REQUIRE(picker->outputFormat().accepts(QFileInfo(entry->text()).suffix()));
        types->setCurrentIndex(index);
        REQUIRE(quality->isVisible()==picker->outputFormat().adjustableQuality());
        if(shot=="capture-save"){
            REQUIRE(quality->value()==76);
            quality->setValue(53);
            REQUIRE(picker->outputFormat().quality==53);
        }
        REQUIRE(picker->outputFormat().accepts(QFileInfo(entry->text()).suffix()));
        REQUIRE(picker->outputFormat().accepts(QFileInfo(output).suffix()));
        if(!shot.isEmpty())snapshot(*picker,shot+(english?"-en":"-zh"));
        entry->setText(output);
        picker->accept();
    });
}
static void checkEditor(Viewer &v,QTemporaryDir &temp,QApplication &app){
    {
        QTemporaryDir dir;REQUIRE(dir.isValid());
        auto source=dir.filePath("sky.jpeg"),copy=dir.filePath("sky.webp");
        QImage image(500,300,QImage::Format_RGB32);image.fill(Qt::blue);
        REQUIRE(image.save(source));
        QSettings prefs(dir.filePath("capture.ini"),QSettings::IniFormat);
        prefs.setValue(captureFormatKey,"bmp");
        Editor photo(&v,source,QImage(source),nullptr,&prefs,"jpeg");
        photo.show();app.processEvents();
        chooseOutput(&photo,"jpeg",3,copy,"editor-save");
        REQUIRE(photo.save());
        REQUIRE(QImageReader(copy).format()=="webp"&&QImage(copy).size()==image.size());
        REQUIRE(QImageReader(source).format()=="jpeg");
        photo.reject();
        qInfo()<<"PASS editor formats: JPEG to WebP";
    }
    // Closing the modal picker may have moved hover focus outside the viewer.
    v.syncHover(v.rect().center());
    REQUIRE(v.grip->isVisible());
    const QSize original=v.size();
    const QPoint pt=v.grip->rect().center();
    QTest::mousePress(v.grip,Qt::LeftButton,Qt::NoModifier,pt);
    QTest::mouseMove(v.grip,pt-QPoint(125,64));
    QTest::mouseRelease(v.grip,Qt::LeftButton,Qt::NoModifier,pt);
    REQUIRE(!v.grip->moving&&v.width()<original.width()&&qAbs(v.zoom-v.fit())<.0001);
    REQUIRE(qAbs(v.width()*double(original.height())/original.width()-v.height())<1.6);
    const auto manual=v.geometry();
    REQUIRE(v.load(v.filePath)&&v.geometry()==manual);
    v.syncHover({-1,-1});REQUIRE(!v.grip->isVisible());
    QContextMenuEvent right(QContextMenuEvent::Mouse,v.rect().center(),v.geometry().center());
    QApplication::sendEvent(&v,&right);app.processEvents();
    REQUIRE(v.imageMenu.isVisible()&&v.imageMenu.items.size()==3);snapshot(v.imageMenu,"image-menu");
    bool openedInfo=false;
    QTimer::singleShot(70,&v,[&]{
        auto info=dynamic_cast<ImageInfo*>(QApplication::activeModalWidget());REQUIRE(info&&info->rows.size()==8);
        REQUIRE(info->scaleText.contains("%")&&info->name==QFileInfo(v.filePath).fileName());
        openedInfo=true;
        snapshot(*info,"image-info");info->accept();
    });
    QTest::mouseClick(v.imageMenu.items.first(),Qt::LeftButton);
    QTest::qWait(110);REQUIRE(openedInfo&&!v.inDialog);
    QTimer::singleShot(90,&v,[]{
        auto ed=dynamic_cast<Editor*>(QApplication::activeModalWidget());REQUIRE(ed);
        auto c=ed->canvas;
        auto r=c->target();auto p=[&](double x,double y){return (r.topLeft()+QPointF(x*r.width(),y*r.height())).toPoint();};
        ed->tools.button(BoxTool)->click();
        QTest::mousePress(c,Qt::LeftButton,Qt::NoModifier,p(.079,.498));
        QTest::mouseRelease(c,Qt::LeftButton,Qt::NoModifier,p(.193,.655));
        ed->tools.button(NumberMark)->click();
        QTest::mouseClick(c,Qt::LeftButton,Qt::NoModifier,p(.221,.426));
        QTest::mouseClick(c,Qt::LeftButton,Qt::NoModifier,p(.465,.426));
        REQUIRE(c->history[1].text=="1"&&c->history[2].text=="2");
        ed->tools.button(PointerTool)->click();
        QTest::mousePress(c,Qt::LeftButton,Qt::NoModifier,p(.215,.449));
        QTest::mouseRelease(c,Qt::LeftButton,Qt::NoModifier,p(.191,.505));
        QTest::mousePress(c,Qt::LeftButton,Qt::NoModifier,p(.459,.449));
        QTest::mouseRelease(c,Qt::LeftButton,Qt::NoModifier,p(.429,.518));
        REQUIRE(c->used==5);
        REQUIRE(ed->rect().contains(ed->bar->geometry())&&!ed->imageRect().intersects(ed->bar->geometry()));
        REQUIRE(ed->bar->width()<=560&&ed->bar->height()<=60);
        ed->hideHint();
        auto frame=ed->imageRect().united(ed->bar->geometry()).adjusted(-18,-39,18,8);
        REQUIRE(ed->grab(frame).save("editor.png"));
        snapshot(*ed->bar,"strip");
        ed->paletteKey->click();
        REQUIRE(ed->panel->isVisible()&&ed->rect().contains(ed->panel->geometry()));
        REQUIRE(ed->grab(frame.united(ed->panel->geometry())).save("expanded.png"));
        auto out=c->result();REQUIRE(out.size()==c->original.size()&&out.pixelColor(0,0).alpha()==0);
        ed->accept();
    });
    v.edit();
    REQUIRE(v.windowOpacity()>.99);
    QImage src(640,340,QImage::Format_ARGB32);src.fill(Qt::transparent);
    auto orig=temp.filePath("sample.png");REQUIRE(src.save(orig));
    Editor e(&v,orig,src);e.show();app.processEvents();
    auto c=e.canvas;
    auto loc=[&](int x,int y){return (c->target().topLeft()+(QPointF(x,y)-c->area.topLeft())*c->ratio()).toPoint();};
    auto draw=[&](Glyph g,QPoint a,QPoint b,Qt::KeyboardModifiers mods=Qt::NoModifier){
        e.tools.button(g)->click();
        QTest::mousePress(c,Qt::LeftButton,mods,a);QTest::mouseMove(c,(a+b)/2);QTest::mouseRelease(c,Qt::LeftButton,mods,b);
    };
    e.colors.buttons().at(6)->click();e.slider->setValue(6);
    draw(Pencil,loc(10,20),loc(110,20));
    REQUIRE(c->used==1&&c->result().pixelColor(55,20)==QColor("#1681ff"));
    draw(BoxTool,loc(50,60),loc(150,130));
    draw(Oval,loc(170,60),loc(280,140),Qt::ShiftModifier);
    auto oval=c->history.last().points;REQUIRE(qAbs((oval[1]-oval[0]).x()-(oval[1]-oval[0]).y())<.01);
    draw(PointerTool,loc(300,210),loc(330,150));
    e.tools.button(TypeTool)->click();
    auto annotate=[&](QString s){
        QTimer::singleShot(50,c,[s]{
            auto entry=dynamic_cast<TextEntry*>(QApplication::activeModalWidget());REQUIRE(entry);
            entry->field->setPlainText(s);snapshot(*entry,"entry");entry->accept();
        });
        QTest::mouseClick(c,Qt::LeftButton,Qt::NoModifier,loc(305,80));
    };
    annotate("通道 1");annotate("测试通道 2");
    REQUIRE(c->used==6&&c->history.last().replaces==4);
    snapshot(e,"tools");
    draw(Snip,loc(5,5),loc(530,275));
    REQUIRE(c->used==7&&qAbs(c->area.width()-525)<=2&&qAbs(c->area.height()-270)<=2);
    REQUIRE(c->result().pixelColor(50,20-c->area.y())==QColor("#1681ff"));
    auto crop=c->area;
    e.back->click();REQUIRE(c->area==src.rect());e.forward->click();REQUIRE(c->area==crop);
    snapshot(e,"snip");
    const CopyFormat png{"png",{"png"}};
    REQUIRE(!e.saveTo(orig,png));REQUIRE(QImage(orig).pixelColor(55,20).alpha()==0);
    auto out=temp.filePath("edited.png");REQUIRE(e.saveTo(out,png));
    REQUIRE(QImage(out).size()==crop.size()&&QImage(out).pixelColor(0,0).alpha()==0);
    draw(Highlight,loc(28,210),loc(85,210));auto alpha=c->result().pixelColor(45,210-c->area.y()).alpha();
    REQUIRE(alpha>0&&alpha<200);
    draw(LineMark,loc(30,240),loc(160,240));
    draw(SelectMark,loc(80,240),loc(80,230));REQUIRE(c->selected==c->used-1);
    REQUIRE(qAbs(c->history.last().points.first().y()-230)<1);
    int n=c->used;e.erase->click();REQUIRE(c->used==n+1&&c->selected==-1);
    REQUIRE(c->result().pixelColor(70,230-c->area.y()).alpha()==0);
    c->undo();REQUIRE(c->result().pixelColor(70,230-c->area.y()).alpha()>0);
    draw(Pixelate,loc(16,10),loc(115,36));
    REQUIRE(!c->history.last().tiles.isNull()&&c->history.last().tiles.width()<80);
    REQUIRE(c->result().pixelColor(55,20-c->area.y()).alpha()<255);
    REQUIRE(c->result().pixelColor(55,20-c->area.y()).alpha()>0);
    REQUIRE(e.saveTo(out,png));
    QPoint handle(21,28),old=e.bar->pos();
    QTest::mousePress(e.bar,Qt::LeftButton,Qt::NoModifier,handle);
    QTest::mouseMove(e.bar,handle-QPoint(34,42));QTest::mouseRelease(e.bar,Qt::LeftButton,Qt::NoModifier,handle);
    REQUIRE(e.bar->pos()!=old&&e.rect().contains(e.bar->geometry()));
    if(app.platformName()=="offscreen"){
        e.finish->click();REQUIRE(!e.isVisible()&&QApplication::clipboard()->image().size()==crop.size());
    }
    e.reject();REQUIRE(!e.isVisible());
    REQUIRE(QFile::remove(orig)&&QFile::remove(out));
    qInfo()<<"PASS resize, context, image info, drawing, text, crop, PNG and original protection";
}
// Dedicated local Win32 target for checking mouse hit testing through
// the actual selection. No user windows receive synthetic input.
struct WheelFixture{
    HWND handle=nullptr;
    QPoint center;
    int offset=0;
    QImage pixels;
    std::function<QImage(int)> render;
    static LRESULT CALLBACK proc(HWND w,UINT message,WPARAM wp,LPARAM lp){
        auto self=reinterpret_cast<WheelFixture*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        if(self&&message==WM_MOUSEWHEEL){
            self->offset-=GET_WHEEL_DELTA_WPARAM(wp);
            self->pixels=self->render(self->offset);
            InvalidateRect(w,nullptr,FALSE);UpdateWindow(w);return 0;
        }
        if(self&&message==WM_PAINT){
            PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);RECT bounds{};GetClientRect(w,&bounds);
            auto &img=self->pixels;
            BITMAPINFO spec{};auto &b=spec.bmiHeader;b.biSize=sizeof(b);
            b.biWidth=img.width();b.biHeight=-img.height();b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
            StretchDIBits(dc,0,0,bounds.right,bounds.bottom,0,0,img.width(),img.height(),img.constBits(),
                          &spec,DIB_RGB_COLORS,SRCCOPY);
            EndPaint(w,&ps);return 0;
        }
        return DefWindowProcW(w,message,wp,lp);
    }
    void show(QWidget &editor,QRect area){
        auto scale=editor.devicePixelRatioF();
        auto native=reinterpret_cast<HWND>(editor.winId());
        POINT pt{};ClientToScreen(native,&pt);
        QRect r(QPoint(pt.x,pt.y)+area.topLeft()*scale,area.size()*scale);
        center=r.center();
        WNDCLASSW wc{};wc.lpfnWndProc=&proc;wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpszClassName=L"LightViewScrollTest";RegisterClassW(&wc);
        handle=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"轻览滚动测试页",
                               WS_POPUP,r.x(),r.y(),r.width(),r.height(),nullptr,nullptr,wc.hInstance,nullptr);
        REQUIRE(handle);SetWindowLongPtrW(handle,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        pixels=render(0);ShowWindow(handle,SW_SHOWNOACTIVATE);UpdateWindow(handle);
    }
    void roll(int y){
        if(handle){
            const auto target=WindowFromPoint(POINT{center.x(),center.y()});
            REQUIRE(target==handle);
            SendMessageW(handle,WM_MOUSEWHEEL,MAKEWPARAM(0,offset-y),MAKELPARAM(center.x(),center.y()));
            REQUIRE(offset==y);
        }else{
            offset=y;pixels=render(y);
        }
    }
    ~WheelFixture(){if(handle)DestroyWindow(handle);}
};
static void checkScrolling(QApplication &app,QTemporaryDir &temp,QSettings &prefs){
    auto s=QGuiApplication::screenAt(QCursor::pos());if(!s)s=app.primaryScreen();
    const int w=460,h=360,top=48,bottom=27,content=h-top-bottom;
    QImage document(w,2600,QImage::Format_RGB32);document.fill(Qt::white);
    {
        QPainter p(&document);p.setRenderHint(QPainter::Antialiasing);
        QRandomGenerator rng(12345);
        for(int i=0;i<32;++i){
            int y=3+i*81;
            box(p,{14.,qreal(y),432,74},12,i%2?pale:lilac);
            auto color=QColor::fromHsl(rng.bounded(360),141,132);
            box(p,{26.,qreal(y+10),54,54},13,color);
            label(p,{26,y+10,54,54},QString::number(1+i),19,Qt::white,600,Qt::AlignCenter);
            label(p,{96,y+6,330,24},QStringList{"图片浏览","保存与分享","标注工具","桌面贴图","滚动截图"}[i%5],14,ink,600);
            for(int j=0;j<3;++j)
                box(p,{96.,qreal(y+33+11*j),qreal(90+rng.bounded(230)),6},3,QColor("#b3afcf"));
        }
    }
    auto frame=[&](int offset,int extra=0){
        QImage f(w,h+extra,QImage::Format_RGB32);
        f.fill(Qt::white);
        QPainter painter(&f);
        painter.drawImage(0,top,document,0,offset,w,content+extra);
        label(painter,{18,0,423,top},"轻览    /    功能目录",18,purple,600);
        painter.fillRect(0,h+extra-bottom,w,bottom,ink);
        label(painter,{16,h+extra-bottom,420,bottom},"LightView     1.7",12,Qt::white,500);
        return f;
    };
    VerticalJoin join(frame(0));
    REQUIRE(join.append(frame(0))==VerticalJoin::Still);
    for(int y:{36,126,241,326,395,508,608,715,811,991,1076}){
        auto state=join.append(frame(y));
        if(state!=VerticalJoin::Appended||join.result()!=frame(0,y))qInfo()<<"Join mismatch"<<y<<state<<join.height();
        REQUIRE(state==VerticalJoin::Appended&&join.result()==frame(0,y));
        REQUIRE(join.append(frame(y))==VerticalJoin::Still);
    }
    REQUIRE(join.append(frame(990))!=VerticalJoin::Appended);
    REQUIRE(join.append(frame(1800))!=VerticalJoin::Appended);
    REQUIRE(join.result()==frame(0,1076));
    REQUIRE(join.append(frame(1182))==VerticalJoin::Appended&&join.result()==frame(0,1182));
    QImage desktop(s->geometry().size(),QImage::Format_RGB32);desktop.fill(QColor("#e9ecf6"));
    const QPoint origin(48,65);
    {QPainter p(&desktop);p.drawImage(origin,frame(0));}
    Editor editor(nullptr,{},desktop,s,&prefs);
    editor.setModal(true);editor.setWindowState(Qt::WindowFullScreen);editor.show();
    editor.raise();editor.activateWindow();QTest::qWait(55);
    auto c=editor.canvas;
    QTest::mousePress(c,Qt::LeftButton,Qt::NoModifier,origin);
    QTest::mouseRelease(c,Qt::LeftButton,Qt::NoModifier,origin+QPoint(w,h));
    REQUIRE(c->area==QRect(origin,QSize(w,h))&&editor.longBtn->isVisible());
    snapshot(*editor.bar,"long-toolbar");
    WheelFixture fixture;
    fixture.render=[&](int offset){return frame(offset);};
    fixture.pixels=frame(0);
    if(app.platformName()=="windows")fixture.show(editor,c->area);
    auto run=[&](bool scroll){
        bool invoked=false;
        QTimer::singleShot(150,&editor,[&]{
            auto dialog=dynamic_cast<ScrollCapture*>(QApplication::activeModalWidget());
            REQUIRE(dialog&&dialog->opening==c->area);
            REQUIRE(!dialog->mask().contains(c->area.center()));
            dialog->sampleForTest=[&]{return fixture.pixels;};
            if(scroll){
                for(int y:{92,193,292,380,481,574,675,731}){
                    fixture.roll(y);dialog->sample();
                    REQUIRE(dialog->join.result()==frame(0,y));
                }
                QImage example=desktop.copy(0,0,730,540);
                QPainter p(&example);
                p.drawImage(origin,fixture.pixels);p.drawPixmap(0,0,dialog->grab(example.rect()));p.end();
                REQUIRE(example.save("long-overlay.png"));
            }
            invoked=true;QTest::keyClick(dialog,Qt::Key_Escape);
        });
        QTest::mouseClick(editor.longBtn,Qt::LeftButton);
        REQUIRE(invoked&&editor.isVisible()&&editor.windowOpacity()>.99);
    };
    run(false);REQUIRE(!c->stitched&&c->result()==frame(0));
    editor.tools.button(BoxTool)->click();
    QTest::mousePress(c,Qt::LeftButton,Qt::NoModifier,origin+QPoint(15,18));
    QTest::mouseRelease(c,Qt::LeftButton,Qt::NoModifier,origin+QPoint(240,63));
    const auto annotated=c->result();
    run(true);
    REQUIRE(c->stitched&&editor.bar->isVisible()&&!editor.longBtn->isEnabled());
    REQUIRE(c->result().copy(0,0,w,100)==annotated.copy(0,0,w,100));
    c->undo();REQUIRE(c->result()==frame(0,731));
    chooseOutput(&editor,"bmp",2,temp.filePath("long.bmp"),"long-save");
    REQUIRE(editor.save()&&QImageReader(temp.filePath("long.bmp")).format()=="bmp");
    REQUIRE(QImage(temp.filePath("long.bmp")).convertToFormat(QImage::Format_RGB32)==frame(0,731));
    REQUIRE(editor.grab(editor.imageRect().united(editor.bar->geometry()).adjusted(-7,-43,7,5)).save("long-result.png"));
    editor.accept();
    qInfo()<<"PASS long capture: fixed header/footer, overlap, idle frames, reverse, jump, recovery, Esc, marks and BMP";
}
static void checkSettingsDrag(QDialog &d,QWidget *target){
    REQUIRE(target&&target->window()==&d&&d.isVisible());
    const auto bounds=d.screen()->availableGeometry().adjusted(3,3,-3,-3);
    auto parent=d.parentWidget();
    const auto parentPos=parent?parent->pos():QPoint();
    auto initial=d.pos();
    const QPoint step(d.geometry().center().x()>bounds.center().x()?-18:18,
                      d.geometry().center().y()>bounds.center().y()?-14:14);
    const auto start=target->mapToGlobal(target==&d?QPoint(144,48):target->rect().center());
    auto emitMouse=[](QWidget *receiver,QEvent::Type type,QPoint screenPos,Qt::MouseButton key){
        QMouseEvent event(type,receiver->mapFromGlobal(screenPos),screenPos,
                          type==QEvent::MouseMove?Qt::NoButton:key,
                          type==QEvent::MouseButtonRelease?Qt::NoButton:key,Qt::NoModifier);
        QApplication::sendEvent(receiver,&event);
    };
    if(target==&d){
        emitMouse(target,QEvent::MouseButtonPress,start,Qt::RightButton);
        emitMouse(target,QEvent::MouseMove,start+step,Qt::RightButton);
        emitMouse(target,QEvent::MouseButtonRelease,start+step,Qt::RightButton);
        REQUIRE(d.pos()==initial&&QWidget::mouseGrabber()!=&d);
    }
    emitMouse(target,QEvent::MouseButtonPress,start,Qt::LeftButton);
    emitMouse(target,QEvent::MouseMove,start+QPoint(1,1),Qt::LeftButton);
    REQUIRE(d.pos()==initial);
    emitMouse(target,QEvent::MouseMove,start+step/2,Qt::LeftButton);
    REQUIRE(QWidget::mouseGrabber()==&d);
    emitMouse(&d,QEvent::MouseMove,start+step,Qt::LeftButton);
    REQUIRE(d.pos()==initial+step);
    emitMouse(&d,QEvent::MouseButtonRelease,start+step,Qt::LeftButton);
    REQUIRE(QWidget::mouseGrabber()!=&d);
    REQUIRE(!QApplication::activePopupWidget());
    emitMouse(target,QEvent::MouseMove,start+2*step,Qt::NoButton);
    REQUIRE(d.isVisible()&&d.pos()==initial+step&&(!parent||parent->pos()==parentPos));
    d.move(initial);
}
static void checkSelectionGesture(QDialog &dialog,QWidget *field){
    REQUIRE(field);
    const auto original=dialog.pos();
    const auto start=field->rect().center();
    QTest::mousePress(field,Qt::LeftButton,Qt::NoModifier,start);
    QMouseEvent move(QEvent::MouseMove,start+QPoint(22,0),field->mapToGlobal(start+QPoint(22,0)),
                     Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(field,&move);
    QTest::mouseRelease(field,Qt::LeftButton,Qt::NoModifier,start+QPoint(22,0));
    REQUIRE(dialog.pos()==original&&QWidget::mouseGrabber()!=&dialog);
}
static QStringList displayedPlaces(QListView *side){
    auto delegate=dynamic_cast<PlaceDelegate*>(side->itemDelegate());
    REQUIRE(delegate);
    QStringList results;
    for(int i=0;i<side->model()->rowCount();++i){
        QStyleOptionViewItem option;
        delegate->initStyleOption(&option,side->model()->index(i,0));
        results<<option.text;
    }
    return results;
}
static void checkPickerLabels(QFileDialog *picker){
    auto side=picker->findChild<QListView*>("sidebar");
    REQUIRE(side);
    const auto places=displayedPlaces(side);
    REQUIRE(places==(english?QStringList{"My Computer","Desktop","Pictures","Documents"}:QStringList{"我的电脑","桌面","图片","文档"}));
    REQUIRE(picker->labelText(QFileDialog::LookIn)==(english?"Look in":"位置"));
    const auto label=dynamic_cast<CopyPicker*>(picker)?uiText("图片格式","Image format"):uiText("类型","Type");
    REQUIRE(picker->labelText(QFileDialog::FileType)==label);
}
static void checkCapture(Viewer &v,QApplication &app,QTemporaryDir &temp){
    const auto destination=temp.filePath("贴图存档");
    REQUIRE(QDir().mkpath(destination));
    v.prefs.setValue("capture/saveDirectory",temp.path());
    REQUIRE(captureFormat(nullptr)=="png"&&captureFormat(&v.prefs)=="png");
    v.prefs.setValue(captureFormatKey,"unsupported");
    REQUIRE(captureFormat(&v.prefs)=="png");
    QTimer::singleShot(60,&v,[&]{
        auto s=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
        REQUIRE(s&&s->folderButton);
        REQUIRE(s->saveFormats.checkedId()==0&&s->saveFormats.buttons().size()==5);
        auto quality=s->quality->slider;
        REQUIRE(!quality->isEnabled()&&quality->value()==90);
        const auto formats=CopyFormat::available({});
        checkSettingsDrag(*s,s->saveFormats.button(1));
        REQUIRE(s->saveFormats.checkedId()==0);
        for(int i:{1,3,4,0,2}){
            auto b=s->saveFormats.button(i);
            REQUIRE(b&&b->text()==formats.at(i).shortName());
            QTest::mouseClick(b,Qt::LeftButton);
            REQUIRE(s->saveFormats.checkedId()==i&&captureFormat(&v.prefs).toLatin1()==formats[i].codec);
            REQUIRE(quality->isEnabled()==(i==1||i==3));
            if(i==1){
                snapshot(*s,english?"quality-en":"quality-zh");
                const auto initial=s->pos();
                QTest::keyClick(quality,Qt::Key_End);
                REQUIRE(quality->value()==100);
                const QPoint handle(quality->width()-8,quality->height()/2);
                QTest::mousePress(quality,Qt::LeftButton,Qt::NoModifier,handle);
                REQUIRE(quality->isSliderDown());
                QTest::mouseMove(quality,quality->rect().center());
                QTest::mouseRelease(quality,Qt::LeftButton,Qt::NoModifier,quality->rect().center());
                REQUIRE(s->pos()==initial&&qAbs(quality->value()-50)<=2);
                quality->setValue(76);
                REQUIRE(imageQuality(&v.prefs)==76);
            }
            if(i==3){
                REQUIRE(quality->value()==76);
                snapshot(*s,english?"quality-webp-en":"quality-webp-zh");
            }
        }
        snapshot(*s,english?"default-format-en":"default-format-zh");
        checkSettingsDrag(*s,s);
        checkSettingsDrag(*s,s->folderButton);
        auto action=s->closeOptions.checkedId();
        checkSettingsDrag(*s,s->closeOptions.button((action+1)%3));
        REQUIRE(s->closeOptions.checkedId()==action);
        QTimer::singleShot(130,s,[&]{
            auto f=dynamic_cast<QFileDialog*>(QApplication::activeModalWidget());
            REQUIRE(f&&f->fileMode()==QFileDialog::Directory&&f->testOption(QFileDialog::DontUseNativeDialog));
            auto entry=f->findChild<QLineEdit*>("fileNameEdit");REQUIRE(entry);
            auto list=f->findChild<QListView*>("listView");REQUIRE(list);
            const auto prev=f->selectedFiles();
            checkSettingsDrag(*f,f);checkSelectionGesture(*f,entry);checkSelectionGesture(*f,list->viewport());
            REQUIRE(f->selectedFiles()==prev);
            snapshot(*f,"folder-picker");
            entry->setText(destination);
            REQUIRE(f->selectedFiles()==QStringList{destination});
            static_cast<QDialog*>(f)->accept();
            REQUIRE(f->result()==QDialog::Accepted);
        });
        s->folderButton->click();
        REQUIRE(saveDirectory(&v.prefs)==destination);
        snapshot(*s,"pin-settings");s->reject();
    });
    v.settings();
    QSettings config(v.prefs.fileName(),QSettings::IniFormat);
    REQUIRE(saveDirectory(&config)==destination);
    REQUIRE(config.value(captureFormatKey).toString()=="bmp");
    REQUIRE(config.value(imageQualityKey).toInt()==76);
    QTimer::singleShot(60,&v,[]{
        auto s=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
        REQUIRE(s&&s->saveFormats.checkedButton()&&s->saveFormats.checkedButton()->text()=="BMP");
        REQUIRE(s->quality->slider->value()==76&&!s->quality->isEnabled());
        s->reject();
    });
    v.settings();
    qInfo()<<"PASS default format: five choices, fallback, persistence and reopening";
    qInfo()<<"PASS persistent default folder";
    {
        KeySettings keys(&v,v.captureKey);
        constrain(&keys,v.screen()->availableGeometry().center()-keys.rect().center(),v.screen());
        keys.show();app.processEvents();
        auto original=keys.input->keySequence();
        checkSettingsDrag(keys,&keys);
        checkSelectionGesture(keys,keys.input->findChild<QLineEdit*>());
        checkSettingsDrag(keys,keys.applyBtn);
        REQUIRE(keys.input->keySequence()==original);
        keys.reject();
    }
    qInfo()<<"PASS left drag in settings, right drag ignored, fields and file views keep selection gestures";
    REQUIRE(v.captureKey.current==QKeySequence("Ctrl+Shift+A"));
    const bool native=app.platformName()=="windows";
    if(native){
        v.captureKey.start();
        qInfo()<<"Active screen shortcut"<<v.captureKey.description();
        if(!v.captureKey.ready())REQUIRE(v.captureKey.apply(QKeySequence("Ctrl+Alt+Shift+F8")).isEmpty());
        if(v.captureKey.temporary)REQUIRE(v.captureKey.current==QKeySequence("Ctrl+Shift+Alt+A")&&!v.prefs.contains("capture/hotkey"));
        CaptureKey another;
        REQUIRE(!another.apply(v.captureKey.current).isEmpty());
        if(v.captureKey.current==QKeySequence("Ctrl+Shift+A")){
            auto notice=another.start();
            qInfo()<<"Conflict handling"<<another.description()<<notice;
            REQUIRE(notice.contains("Ctrl+Shift+Alt+A"));
            if(another.ready()){
                REQUIRE(another.temporary&&another.current==QKeySequence("Ctrl+Shift+Alt+A"));
                CaptureKey third;
                REQUIRE(!third.start().isEmpty()&&!third.ready());
            }
        }
        REQUIRE(!v.captureKey.apply(QKeySequence("X")).isEmpty()&&v.captureKey.ready());
        REQUIRE(another.apply(QKeySequence("Ctrl+Shift+Alt+F11")).isEmpty());
        auto existing=v.captureKey.current;
        REQUIRE(!v.captureKey.apply(another.current).isEmpty()&&v.captureKey.current==existing&&v.captureKey.ready());
        Sheet settings(Settings,nullptr);
        v.setupSaveFormats(settings);
        settings.keyButton->detail=v.captureKey.description();snapshot(settings,"hotkey-settings");
        QTimer::singleShot(50,&v,[]{
            auto d=dynamic_cast<KeySettings*>(QApplication::activeModalWidget());REQUIRE(d);
            snapshot(*d,"capture-key");
            d->input->setKeySequence(QKeySequence("Ctrl+Alt+Shift+F10"));
            d->applyBtn->click();
            REQUIRE(d->result()==QDialog::Accepted);
        });
        v.editHotkey(settings);
        REQUIRE(v.captureKey.current==QKeySequence("Ctrl+Alt+Shift+F10"));
        REQUIRE(QKeySequence(v.prefs.value("capture/hotkey").toString())==v.captureKey.current);
        REQUIRE(another.apply(existing).isEmpty());
    }
    auto screen=QGuiApplication::screenAt(QCursor::pos());if(!screen)screen=app.primaryScreen();
    v.testDesktop=QImage(screen->geometry().size()*2,QImage::Format_RGB32);
    v.testDesktop.fill(QColor("#e2e5f1"));
    auto expectCapture=[&](bool fromTray){
        auto before=QApplication::activeModalWidget();
        REQUIRE(v.canCapture());
        bool seen=false;
        QTimer::singleShot(300,&v,[&]{
            auto shot=dynamic_cast<Editor*>(QApplication::activeModalWidget());
            REQUIRE(shot&&shot->canvas->desktop&&!v.menu.isVisible()&&!v.canCapture());
            REQUIRE(!before||before->isVisible());
            seen=true;
            QTest::keyClick(shot,Qt::Key_Escape);
        });
        if(fromTray){
            v.tray.activated(QSystemTrayIcon::Context);
            REQUIRE(v.menu.isVisible());
            snapshot(v.menu,english?"tray-en":"tray-zh");
            QTest::mouseClick(v.menu.items.first(),Qt::LeftButton);
        }else if(native)v.captureKey.postTestEvent();
        else QTimer::singleShot(0,&v,&Viewer::startCapture);
        QTest::qWait(400);
        REQUIRE(seen&&QApplication::activeModalWidget()==before&&v.inDialog==(before!=nullptr));
        REQUIRE(!v.isVisible()||v.isMinimized());
    };
    expectCapture(true);
    QTimer::singleShot(80,&v,[&]{
        auto settings=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
        REQUIRE(settings&&settings->page==Settings);
        const auto pos=settings->pos();
        expectCapture(false);
        REQUIRE(settings->pos()==pos);
        QTimer::singleShot(80,settings,[&]{
            auto keys=dynamic_cast<KeySettings*>(QApplication::activeModalWidget());
            REQUIRE(keys);
            keys->input->setKeySequence(QKeySequence("Ctrl+Alt+Y"));
            expectCapture(false);
            REQUIRE(keys->input->keySequence()==QKeySequence("Ctrl+Alt+Y"));
            keys->reject();
        });
        settings->keyButton->click();
        settings->reject();
    });
    v.settings();
    qInfo()<<"PASS capture from tray, hotkey over Settings and nested dialog, no reentry";
    {
        QPainter p(&v.testDesktop);p.setRenderHint(QPainter::Antialiasing);p.scale(2,2);
        auto center=QRect(QPoint(),screen->geometry().size()).center();
        p.translate(center-QPoint(314,186));
        box(p,{0,0,628,372},22,Qt::white);
        label(p,{32,20,560,40},"轻览   /   屏幕截图",19,ink,600);
        for(int i=0;i<3;++i){
            int y=85+88*i;
            box(p,{32.,qreal(y),564,70},14,pale);
            label(p,{51,y,114,70},QStringList{"单向箭头","双向箭头","细尾粗头"}[i],15,ink,500);
        }
    }
    QPointer<DesktopPin> pin;
    QImage pinnedPixels;
    QRect pinnedBounds;
    bool passed=false;
    QTimer::singleShot(280,&v,[&]{
        auto d=dynamic_cast<Editor*>(QApplication::activeModalWidget());
        REQUIRE(v.inDialog);REQUIRE(d);REQUIRE(d->canvas->desktop);REQUIRE(d->canvas->picking);REQUIRE(!d->bar->isVisible());
        auto c=d->canvas;
        auto drag=[&](QPoint a,QPoint b,Qt::KeyboardModifiers mods=Qt::NoModifier){
            QTest::mousePress(c,Qt::LeftButton,mods,a);QTest::mouseMove(c,(a+b)/2);
            QTest::mouseRelease(c,Qt::LeftButton,mods,b);
        };
        QPoint a=c->rect().center()-QPoint(314,186),b=a+QPoint(628,372);
        drag(b,a);
        REQUIRE(!c->picking&&d->bar->isVisible()&&c->area.size()==QSize(1256,744));
        const auto start=c->area;
        REQUIRE(c->result()==v.testDesktop.copy(start));
        auto center=(a+b)/2;
        for(QPoint loc:{a,b,QPoint(a.x(),b.y()),QPoint(b.x(),a.y()),QPoint(a.x(),center.y()),QPoint(center.x(),a.y()),QPoint(b.x(),center.y()),QPoint(center.x(),b.y())}){
            QPoint shift(loc.x()==center.x()?0:loc.x()==a.x()?-9:9,loc.y()==center.y()?0:loc.y()==a.y()?-11:11);
            drag(loc,loc+shift);
            REQUIRE(c->area.width()==start.width()+2*qAbs(shift.x())&&c->area.height()==start.height()+2*qAbs(shift.y()));
            REQUIRE(c->result()==v.testDesktop.copy(c->area));
            c->undo();REQUIRE(c->area==start);
        }
        drag(center,center+QPoint(12,16));REQUIRE(c->area==start.translated(24,32));c->undo();
        d->tools.button(BoxTool)->click();
        drag(a+QPoint(302,140),a+QPoint(216,110),Qt::ShiftModifier);
        auto rect=c->history.last().points.boundingRect();REQUIRE(rect.width()==rect.height()&&rect.width()==60);
        c->undo();d->tools.button(Oval)->click();
        drag(a+QPoint(198,163),a+QPoint(318,220),Qt::ShiftModifier);
        auto ellipse=c->history.last().points.boundingRect();REQUIRE(ellipse.width()==ellipse.height()&&ellipse.width()==114);
        c->undo();d->tools.button(PointerTool)->click();d->slider->setValue(10);
        for(int i=0;i<3;++i){
            d->arrowChoices.button(i)->click();
            int y=120+i*88;
            drag(a+QPoint(184,y),a+QPoint(540,y));
            REQUIRE(c->history.at(i).arrow==ArrowKind(i));
        }
        auto out=c->result();
        REQUIRE(out.pixelColor(640,240)==c->color&&out.pixelColor(640,416)==c->color);
        REQUIRE(out.pixelColor(400,416-8)==c->color&&out.pixelColor(400,240-8)!=c->color);
        REQUIRE(out.pixelColor(970,592-6)==c->color&&out.pixelColor(400,592-6)!=c->color);
        drag(a,a-QPoint(10,10));REQUIRE(c->result().pixelColor(660,260)==c->color);
        c->undo();REQUIRE(c->result()==out);
        auto r=d->imageRect().united(d->bar->geometry()).adjusted(-26,-47,26,12);
        REQUIRE(d->grab(r).save("capture.png"));
        chooseOutput(d,"bmp",1,temp.filePath("capture.jpg"),"capture-save");
        REQUIRE(d->save()&&QImageReader(temp.filePath("capture.jpg")).format()=="jpeg");
        REQUIRE(imageQuality(&v.prefs)==76);
        REQUIRE(captureFormat(&v.prefs)=="bmp");
        qInfo()<<"PASS capture formats: BMP default, one-time JPEG override";
        REQUIRE(QImage(temp.filePath("capture.jpg")).size()==start.size());
        d->paletteKey->click();REQUIRE(d->panel->isVisible()&&d->rect().contains(d->panel->geometry()));
        snapshot(*d->panel,"arrows");
        d->dismissPanel();
        pinnedPixels=out;
        pinnedBounds=QRect(c->mapToGlobal(a),QSize(628,372));
        QTest::mouseClick(d->pinBtn,Qt::LeftButton);
        REQUIRE(!d->isVisible()&&d->result()==QDialog::Accepted);
        for(auto w:app.topLevelWidgets())if(auto p=dynamic_cast<DesktopPin*>(w))pin=p;
        passed=true;
    });
    if(native)v.captureKey.postTestEvent();else QTimer::singleShot(0,&v,[&]{v.startCapture();});
    QTest::qWait(400);
    REQUIRE(passed&&!v.inDialog&&(!v.isVisible()||v.isMinimized()));
    REQUIRE(pin&&pin->isVisible()&&!pin->parentWidget());
    REQUIRE(pin->windowFlags().testFlag(Qt::WindowStaysOnTopHint));
    REQUIRE(pin->geometry()==pinnedBounds&&pin->image==pinnedPixels);
    snapshot(*pin,"pin");
    auto local=QPoint(119,83),step=QPoint(23,18);
    QTest::mousePress(pin,Qt::LeftButton,Qt::NoModifier,local);
    QMouseEvent moveEvent(QEvent::MouseMove,local+step,pin->mapToGlobal(local+step),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(pin,&moveEvent);
    QTest::mouseRelease(pin,Qt::LeftButton,Qt::NoModifier,local);
    REQUIRE(pin->pos()==pinnedBounds.topLeft()+step);
    const QPoint fixed=pin->mapToGlobal(local);
    auto wheel=[&](int dy){
        QWheelEvent event(pin->mapFromGlobal(fixed),fixed,{},QPoint(0,dy),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
        QApplication::sendEvent(pin,&event);
    };
    wheel(120);
    REQUIRE(pin->size()==pinnedBounds.size()*1.15);
    REQUIRE((pin->mapFromGlobal(fixed)-local*1.15).manhattanLength()<=1);
    const auto bounds=pin->geometry();
    auto invoke=[&](int index){
        QContextMenuEvent event(QContextMenuEvent::Mouse,local,pin->mapToGlobal(local));
        QApplication::sendEvent(pin,&event);
        REQUIRE(pin->menu.isVisible()&&pin->menu.items.size()==4);
        if(index==0)snapshot(pin->menu,"pin-menu");
        QTest::mouseClick(pin->menu.items.at(index),Qt::LeftButton);
        QTest::qWait(55);
    };
    REQUIRE(pin->prefs==&v.prefs&&pin->marks.size()==3);
    QTimer::singleShot(150,&v,[&]{
        auto picker=dynamic_cast<CopyPicker*>(QApplication::activeModalWidget());
        REQUIRE(picker&&picker->outputFormat().codec=="bmp");
        REQUIRE(picker->windowTitle()==uiText("保存贴图","Save pin"));
        REQUIRE(picker->selectedFiles().first().endsWith(".bmp"));
        picker->accept();
    });
    invoke(0);
    const auto first=pin->savedPath;
    REQUIRE(QImageReader(first).format()=="bmp");
    REQUIRE(QFileInfo(first).absolutePath()==destination);
    REQUIRE(QImage(first).convertToFormat(pinnedPixels.format())==pinnedPixels);
    QTimer::singleShot(140,&v,[&]{
        auto ed=dynamic_cast<Editor*>(QApplication::activeModalWidget());
        REQUIRE(ed&&ed->editingPin==pin&&ed->canvas->result()==pinnedPixels);
        REQUIRE(ed->canvas->used==3&&ed->canvas->original.size()==pinnedPixels.size());
        ed->canvas->selected=1;ed->canvas->removeSelected();
        REQUIRE(ed->canvas->result()!=pinnedPixels);
        ed->finish->click();
    });
    invoke(2);
    REQUIRE(pin->geometry()==bounds&&pin->image!=pinnedPixels&&pin->marks.size()==2);
    REQUIRE(QImage(first).convertToFormat(pinnedPixels.format())==pinnedPixels);
    QTimer::singleShot(150,&v,[&]{
        auto picker=dynamic_cast<CopyPicker*>(QApplication::activeModalWidget());
        REQUIRE(picker&&picker->selectedFiles()==QStringList{first});
        picker->QDialog::done(QDialog::Accepted);
    });
    invoke(0);
    REQUIRE(pin->savedPath==first&&QImage(first).convertToFormat(pin->image.format())==pin->image);
    const auto second=temp.filePath("单独保存.tif");
    QTimer::singleShot(160,&v,[&]{
        auto f=dynamic_cast<QFileDialog*>(QApplication::activeModalWidget());
        REQUIRE(f&&f->directory().absolutePath()==destination);
        auto entry=f->findChild<QLineEdit*>("fileNameEdit");REQUIRE(entry);
        REQUIRE(f->windowTitle()==(english?"Save pin as":"贴图另存为"));
        REQUIRE(entry->text().endsWith(".bmp"));
        f->findChild<QComboBox*>("fileTypeCombo")->setCurrentIndex(4);
        REQUIRE(entry->text().endsWith(".tif"));
        snapshot(*f,english?"save-en":"save-zh");
        checkPickerLabels(f);
        entry->setText(second);
        REQUIRE(f->selectedFiles()==QStringList{second});
        f->QDialog::done(QDialog::Accepted);
    });
    invoke(1);
    REQUIRE(CopyFormat::canonical(QImageReader(second).format())=="tiff");
    REQUIRE(pin->savedPath==second&&QImage(second).convertToFormat(pin->image.format())==pin->image);
    REQUIRE(captureFormat(&v.prefs)=="bmp");
    v.prefs.setValue(captureFormatKey,"webp");
    const auto edited=pin->image;
    QTimer::singleShot(150,&v,[&]{
        auto ed=dynamic_cast<Editor*>(QApplication::activeModalWidget());
        REQUIRE(ed&&ed->canvas->result()==edited);
        chooseOutput(ed,"webp",0,temp.filePath("pin-edit.png"));
        REQUIRE(ed->save()&&QImageReader(temp.filePath("pin-edit.png")).format()=="png");
        ed->reject();
    });
    invoke(2);REQUIRE(pin->image==edited&&pin->geometry()==bounds);
    QTimer::singleShot(150,&v,[&]{
        auto f=dynamic_cast<QFileDialog*>(QApplication::activeModalWidget());
        REQUIRE(f);static_cast<QDialog*>(f)->reject();
    });
    invoke(1);REQUIRE(pin->savedPath==second);
    QTimer::singleShot(150,&v,[&]{
        auto picker=dynamic_cast<CopyPicker*>(QApplication::activeModalWidget());
        REQUIRE(picker&&picker->outputFormat().codec=="webp");
        REQUIRE(picker->outputFormat().quality==76);
        picker->findChild<QSlider*>()->setValue(33);
        REQUIRE(picker->outputFormat().quality==33);
        REQUIRE(picker->selectedFiles()==QStringList{temp.filePath("单独保存.webp")});
        picker->findChild<QComboBox*>("fileTypeCombo")->setCurrentIndex(0);
        static_cast<QDialog*>(picker)->reject();
    });
    invoke(0);REQUIRE(pin->savedPath==second&&captureFormat(&v.prefs)=="webp");
    REQUIRE(imageQuality(&v.prefs)==76);
    qInfo()<<"PASS quality slider drag, persistence, format switching, override and cancellation";
    REQUIRE(!QFileInfo::exists(temp.filePath("单独保存.webp")));
    v.prefs.setValue(captureFormatKey,"bmp");
    qInfo()<<"PASS pin menu: save, overwrite, TIFF copy and cancellation";
    wheel(-120);
    REQUIRE(pin->size()==pinnedBounds.size()&&pin->image==edited);
    QPointer<DesktopPin> other=new DesktopPin(pinnedPixels,pinnedBounds,screen);
    other->show();
    invoke(3);
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    REQUIRE(!pin&&other->isVisible()&&QFile::exists(first)&&QFile::exists(second));
    QTest::mouseDClick(other,Qt::LeftButton,Qt::NoModifier,local);
    QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
    REQUIRE(!other);
    qInfo()<<"PASS pin menu, quick save, editable marks, update, save as, cancel, destroy without file deletion";
    qInfo()<<"PASS pin, independent lifetime, content, position, drag, cursor zoom and double click close";
    if(app.platformName()=="offscreen"){
        for(auto tool:{SelectMark,NumberMark,Pencil,TypeTool,PointerTool}){
            Editor shot(nullptr,{},v.testDesktop,screen);
            shot.setModal(true);shot.show();app.processEvents();
            auto c=shot.canvas;
            QPoint mid=c->rect().center();
            QTest::mousePress(c,Qt::LeftButton,Qt::NoModifier,mid-QPoint(120,80));
            QTest::mouseRelease(c,Qt::LeftButton,Qt::NoModifier,mid+QPoint(120,80));
            REQUIRE(!c->picking);
            shot.tools.button(PointerTool)->click();
            QTest::mousePress(c,Qt::LeftButton,Qt::NoModifier,mid-QPoint(60,30));
            QTest::mouseRelease(c,Qt::LeftButton,Qt::NoModifier,mid+QPoint(60,30));
            shot.tools.button(tool)->click();
            const auto expected=c->result();
            QApplication::clipboard()->clear();
            QTest::mouseDClick(c,Qt::LeftButton,Qt::NoModifier,mid+QPoint(160,10));
            REQUIRE(shot.isVisible()&&QApplication::clipboard()->image().isNull());
            QTest::mouseClick(c,Qt::LeftButton,Qt::NoModifier,mid);
            QTest::mouseDClick(c,Qt::LeftButton,Qt::NoModifier,mid);
            REQUIRE(!shot.isVisible()&&shot.result()==QDialog::Accepted);
            REQUIRE(QApplication::clipboard()->image()==expected);
        }
        qInfo()<<"PASS double click selection, clipboard pixels with five tools, outside ignored";
    }
    v.testDesktop={};
    qInfo()<<"PASS screenshot, tray trigger, all eight handles, Shift constraints, three arrow styles, output pixels";
}
// The public test suite has no dependency on private sample photos. Keep the
// large resolutions so that the downsampling and transparency tests still run.
static QStringList makeFixtures(const QTemporaryDir &temp){
    const auto dir=temp.filePath("fixtures");
    REQUIRE(QDir().mkpath(dir));
    QStringList paths{QCoreApplication::applicationFilePath()};
    const QList<QSize> sizes{{7584,3752},{1840,2904},{7680,3464}};
    for(int i=0;i<sizes.size();++i){
        QImage frame(sizes[i],i==2?QImage::Format_RGB32:QImage::Format_ARGB32_Premultiplied);
        REQUIRE(!frame.isNull());
        frame.fill(i==2?Qt::white:Qt::transparent);
        {
            QPainter p(&frame);
            p.setRenderHint(QPainter::Antialiasing);
            QLinearGradient sky(0,0,frame.width(),frame.height());
            sky.setColorAt(0,QColor("#292451"));sky.setColorAt(1,QColor("#9988ff"));
            p.setBrush(sky);p.setPen(Qt::NoPen);
            p.drawRoundedRect(frame.rect(),120,120);
            p.setBrush(QColor("#ffe6af"));
            const int radius=qMin(frame.width(),frame.height())/8;
            p.drawEllipse(QPoint(frame.width()*3/4,frame.height()/3),radius,radius);
            for(int k=0;k<3;++k){
                QPainterPath hill;
                const int w=frame.width(),h=frame.height();
                hill.moveTo(0,h*(.47+.17*k));
                hill.cubicTo(w*.32,h*(.95+.1*k),w*.69,h*(.24+.14*k),w,h*(.65+.11*k));
                hill.lineTo(w,h);hill.lineTo(0,h);hill.closeSubpath();
                p.fillPath(hill,QColor("#f5f3ff").lighter(100-14*k));
            }
        }
        auto path=QDir(dir).filePath(QString("example-%1").arg(i)+(i==2?".jpg":".png"));
        REQUIRE(frame.save(path));paths.append(path);
    }
    return paths;
}
static void checkLanguages(Viewer &v,QApplication &app,QTemporaryDir &temp){
    const auto root=temp.filePath("样例 Sample");
    REQUIRE(QDir().mkpath(root+"/Desktop"));
    const auto saved=v.filePath;
    const int initial=languageMode;
    DesktopPin pin(QImage(24,24,QImage::Format_RGB32),QRect(10,10,24,24),v.screen());
    QTimer::singleShot(50,&v,[&]{
        auto d=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
        REQUIRE(d&&d->languages.checkedId()==initial);
        const auto before=d->folderButton->detail;
        QTest::mouseClick(d->languages.button(SystemLanguage),Qt::LeftButton);
        REQUIRE(languageMode==SystemLanguage);
        qInfo()<<"System language"<<QLocale::system().uiLanguages().value(0)<<qApp->applicationDisplayName();
        for(int mode:{English,Chinese}){
            QTest::mouseClick(d->languages.button(mode),Qt::LeftButton);
            app.processEvents();
            bool en=mode==English;
            REQUIRE(english==en&&v.prefs.value("ui/language").toInt()==mode);
            REQUIRE(d->windowTitle()==(en?"Settings":"设置"));
            REQUIRE(d->updateButton->text()==(en?"Check for updates":"检查更新"));
            REQUIRE(d->startupUpdates->text()==(en?"Check for updates on startup":"启动时自动检查更新"));
            REQUIRE(d->startupUpdates->isChecked());
            REQUIRE(d->autoDownload->text()==(en?"Download updates in the background":"自动后台下载更新"));
            REQUIRE(!d->autoDownload->isChecked()&&!d->autoDownload->geometry().intersects(d->startupUpdates->geometry()));
            REQUIRE(!d->autoDownload->geometry().intersects(d->loginStartup->geometry()));
            REQUIRE(d->loginStartup->text()==(en?"Start in the tray when I sign in":"开机自动启动并隐藏到托盘"));
            REQUIRE(!d->loginStartup->isChecked()&&!d->loginStartup->geometry().intersects(d->startupUpdates->geometry()));
            REQUIRE(LoginStartup::command("C:/有 空格/LightView.exe")=="\"C:\\有 空格\\LightView.exe\" --tray");
            QTest::mouseClick(d->loginStartup,Qt::LeftButton);
            REQUIRE(d->loginStartup->isChecked()&&LoginStartup(v.prefs.fileName()).enabled());
            snapshot(*d,en?"login-en":"login-zh");
            QTest::mouseClick(d->loginStartup,Qt::LeftButton);
            REQUIRE(!d->loginStartup->isChecked()&&!LoginStartup(v.prefs.fileName()).enabled());
            QTest::mouseClick(d->startupUpdates,Qt::LeftButton);
            REQUIRE(!v.startupChecksEnabled());
            QTest::mouseClick(d->startupUpdates,Qt::LeftButton);
            REQUIRE(QSettings(v.prefs.fileName(),QSettings::IniFormat).value("updates/checkOnStartup").toBool());
            REQUIRE(d->folderButton->text()==(en?"Default save folder":"默认保存位置"));
            REQUIRE(d->folderButton->detail==before);
            REQUIRE(d->saveFormats.checkedButton()->accessibleName()==(en?"Default image format PNG":"默认保存图片格式 PNG"));
            REQUIRE(d->quality->slider->accessibleName()==(en?"Image quality":"图片保存质量"));
            REQUIRE(v.filePath==saved&&v.windowTitle()==QFileInfo(saved).fileName()+(en?"  ·  LightView":"  ·  轻览"));
            REQUIRE(v.menu.items[0]->text()==(en?"Capture screen":"截图"));
            REQUIRE(v.menu.items[1]->text()==(en?"Download progress":"查看下载进度"));
            REQUIRE(v.menu.items[4]->text()==(en?"Quit":"退出"));
            REQUIRE(v.imageMenu.items[2]->text()==(en?"Edit":"编辑"));
            REQUIRE(pin.menu.items[0]->text()==(en?"Save":"保存"));
            REQUIRE(v.openBtn->accessibleName()==(en?"Open image":"打开图片"));
            snapshot(*d,en?"settings-en":"settings-zh");
            SaveDirectoryPicker picker(d,root);
            picker.show();QTest::qWait(150);
            auto side=picker.findChild<QListView*>("sidebar");
            auto combo=picker.findChild<QComboBox*>("lookInCombo");
            REQUIRE(side&&combo);
            const auto places=displayedPlaces(side);
            qInfo()<<"Places"<<places;
            snapshot(picker,en?"folder-en":"folder-zh");
            REQUIRE(places==(en?QStringList{"My Computer","Desktop","Pictures","Documents"}:QStringList{"我的电脑","桌面","图片","文档"}));
            REQUIRE(picker.directory().absolutePath()==root);
            REQUIRE(picker.sidebarUrls().value(1).toLocalFile()==QStandardPaths::writableLocation(QStandardPaths::DesktopLocation));
            QTest::mouseClick(side->viewport(),Qt::LeftButton,Qt::NoModifier,side->visualRect(side->model()->index(0,0)).center());
            QTest::qWait(80);
            qInfo()<<"Computer label"<<combo->currentText();
            REQUIRE(combo->currentText()==places[0]);
            snapshot(*combo,en?"root-en":"root-zh");
            picker.setDirectory(root+"/Desktop");
            QTest::qWait(50);
            REQUIRE(picker.directory().absolutePath()==root+"/Desktop");
            picker.reject();
        }
        QTest::mouseClick(d->languages.button(initial),Qt::LeftButton);
        d->reject();
    });
    v.settings();
    REQUIRE(languageMode==initial);
    QTimer::singleShot(150,&v,[&]{
        auto picker=dynamic_cast<QFileDialog*>(QApplication::activeModalWidget());
        REQUIRE(picker&&picker->windowTitle()==(english?"Open image":"打开图片"));
        snapshot(*picker,english?"open-en":"open-zh");
        checkPickerLabels(picker);
        picker->reject();
    });
    v.choose();
    REQUIRE(v.filePath==saved);
    qInfo()<<"PASS bilingual settings, live menus, folder shortcuts, location bar and unchanged paths";
}
static void checkStartupUpdates(Viewer &v){
    const QString zh="• 启动时自动检查新版本。\n• 支持稍后提醒或跳过指定版本。\n• 更新后自动恢复设置和桌面贴图。";
    const QString en="• Check for new versions at startup.\n• Remind me later or skip a specific release.\n• Restore settings and pins after updating.";
    const QString version="1.10.20";
    int requests=0;
    QString offered=version;
    bool offline=false;
    UpdateDialog::simulateRequest=[&](UpdateDialog &d,const QUrl &url){
        ++requests;
        REQUIRE(url.toString()==Release::base()+"latest/download/LightView-update.json");
        if(offline){d.fail("offline");return;}
        d.manifest=QJsonDocument(QJsonObject{{"version",offered},{"size",17817179},
            {"sha256",QString(64,'a')},{"notes",QJsonObject{{"zh_CN",zh},{"en",en}}}}).toJson();
        d.readManifest();
    };
    auto launch=[&]{
        v.startupCheckHandled=false;
        v.checkAtStartup();v.checkAtStartup();
    };
    v.prefs.setValue("updates/checkOnStartup",false);
    launch();REQUIRE(!requests&&!v.startupProbe);
    v.prefs.setValue("updates/checkOnStartup",true);
    offline=true;launch();offline=false;
    REQUIRE(requests==1&&!v.startupProbe&&v.pendingUpdate.version.isEmpty());
    offered=qApp->applicationVersion();launch();
    REQUIRE(requests==2&&v.pendingUpdate.version.isEmpty());
    offered=version;
    auto expectOffer=[&](bool suppress){
        bool shown=false;
        QTimer::singleShot(80,&v,[&]{
            auto d=dynamic_cast<UpdateDialog*>(QApplication::activeModalWidget());
            REQUIRE(d&&d->state==UpdateDialog::Available&&d->headline.contains(offered));
            REQUIRE(d->changes->toPlainText()==(english?en:zh));
            REQUIRE(d->primary->text()==(english?"Update now":"立即更新"));
            REQUIRE(d->secondary->text()==(english?"Remind me later":"稍后提醒"));
            REQUIRE(!d->skip->isChecked());
            if(suppress)QTest::mouseClick(d->skip,Qt::LeftButton);
            if(offered==version)snapshot(*d,QString(suppress?"skip-":"startup-")+(english?"en":"zh"));
            shown=true;QTest::mouseClick(d->secondary,Qt::LeftButton);
        });
        launch();QTest::qWait(150);
        REQUIRE(shown&&!v.inDialog&&v.pendingUpdate.version.isEmpty());
    };
    expectOffer(false);
    REQUIRE(!v.prefs.contains("updates/skippedVersion"));
    expectOffer(true);
    REQUIRE(QSettings(v.prefs.fileName(),QSettings::IniFormat).value("updates/skippedVersion").toString()==version);
    launch();QTest::qWait(50);
    REQUIRE(!QApplication::activeModalWidget()&&v.pendingUpdate.version.isEmpty());
    UpdateDialog manual(&v,&v.prefs);manual.check();
    REQUIRE(manual.state==UpdateDialog::Available&&manual.skip->isChecked());
    offered="1.11.0";expectOffer(false);
    QTimer::singleShot(60,&v,[&]{
        auto sheet=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
        REQUIRE(sheet&&sheet->startupUpdates->isChecked());
        QTimer::singleShot(60,sheet,[&]{
            auto &d=v.updateTask;
            REQUIRE(d.state==UpdateDialog::Available&&d.manualOnly->isVisible()&&!d.manualOnly->isChecked());
            REQUIRE(d.manualOnly->text()==(english?"Only check for updates manually":"不再提示更新，仅手动检查"));
            QTest::mouseClick(d.manualOnly,Qt::LeftButton);
            REQUIRE(!d.skip->isEnabled()&&!v.startupChecksEnabled());
            REQUIRE(d.secondary->text()==(english?"Close":"关闭"));
            snapshot(d,english?"manual-only-en":"manual-only-zh");
            d.secondary->click();
        });
        sheet->updateButton->click();
        REQUIRE(!sheet->startupUpdates->isChecked());sheet->reject();
    });
    v.settings();
    REQUIRE(!QSettings(v.prefs.fileName(),QSettings::IniFormat).value("updates/checkOnStartup",true).toBool());
    const auto count=requests;
    offered="3.0.0";launch();QTest::qWait(50);REQUIRE(count==requests&&v.pendingUpdate.version.isEmpty());
    QTimer::singleShot(60,&v,[&]{
        auto &d=v.updateTask;
        REQUIRE(d.state==UpdateDialog::Available&&d.manualOnly->isChecked()&&d.latest.version==offered);
        d.manualOnly->click();REQUIRE(v.startupChecksEnabled()&&d.skip->isEnabled());d.reject();
    });
    v.openUpdate();REQUIRE(requests==count+1);
    qInfo()<<"PASS manual-only preference persists, suppresses future releases and still allows manual checks";
    v.inDialog=true;launch();QTest::qWait(30);
    REQUIRE(!v.pendingUpdate.version.isEmpty()&&!QApplication::activeModalWidget());
    v.cancelStartupCheck();v.inDialog=false;
    v.prefs.remove("updates/skippedVersion");v.prefs.sync();
    UpdateDialog::simulateRequest=nullptr;
    qInfo()<<"PASS startup check, offline, current, localized notes, remind later, skip version, manual check and deferred prompt";
}
static void checkAutomaticUpdate(QTemporaryDir &temp){
    const auto ini=temp.filePath("auto.ini");
    const auto destination=temp.filePath("auto downloads");
    const auto mode=languageMode;
    QSettings config(ini,QSettings::IniFormat);
    config.setValue("ui/language",int(mode));config.sync();
    const QByteArray payload(60000,'A');
    const auto hash=QCryptographicHash::hash(payload,QCryptographicHash::Sha256);
    const QString version="1.10.20";
    const QString zh="• 更新包会在后台下载。\n• 可从托盘查看下载进度。\n• 校验完成后由你选择安装时间。";
    const QString en="• Downloads run in the background.\n• View progress from the tray.\n• Choose when to install after verification.";
    int checks=0,downloads=0,installs=0;
    UpdateDialog::simulateRequest=[&](UpdateDialog &task,const QUrl &url){
        if(task.state==UpdateDialog::Checking){
            ++checks;
            QTimer::singleShot(20,&task,[&,d=&task]{
                d->manifest=QJsonDocument(QJsonObject{{"version",version},{"size",payload.size()},
                    {"sha256",QString::fromLatin1(hash.toHex())},{"notes",QJsonObject{{"zh_CN",zh},{"en",en}}}}).toJson();
                d->readManifest();
            });
        }else{
            REQUIRE(!task.isVisible()&&task.state==UpdateDialog::Downloading&&task.automatic);
            REQUIRE(url==task.latest.archive()&&task.destination==destination);
            ++downloads;task.receive(payload.left(20000));
        }
    };
    {
        Viewer first(ini);
        QTimer::singleShot(60,&first,[&]{
            auto s=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
            REQUIRE(s&&s->autoDownload&&!s->autoDownload->isChecked());
            QTest::mouseClick(s->autoDownload,Qt::LeftButton);
            REQUIRE(s->autoDownload->isChecked()&&s->startupUpdates->isChecked());
            snapshot(*s,english?"auto-setting-en":"auto-setting-zh");s->reject();
        });
        first.settings();
    }
    REQUIRE(QSettings(ini,QSettings::IniFormat).value("updates/autoDownload").toBool());
    {
        Viewer v(ini);
        auto &task=v.updateTask;
        task.destination=destination;
        task.installRequested=[&](UpdateDialog&){++installs;};
        v.prefs.setValue("updates/skippedVersion",version);
        v.checkAtStartup();
        // The mock response and processing the pending release are separate
        // event-loop turns. Wait for both, even on a busy Windows desktop.
        REQUIRE(QTest::qWaitFor([&]{return !v.startupProbe&&v.pendingUpdate.version.isEmpty();},2000));
        REQUIRE(checks==1&&downloads==0&&v.pendingUpdate.version.isEmpty());
        v.prefs.remove("updates/skippedVersion");
        v.prefs.setValue("updates/checkOnStartup",false);
        v.startupCheckHandled=false;v.checkAtStartup();REQUIRE(checks==1);
        v.prefs.setValue("updates/checkOnStartup",true);
        v.startupCheckHandled=false;v.checkAtStartup();
        REQUIRE(QTest::qWaitFor([&]{return downloads==1;},2000));
        REQUIRE(!v.isVisible()&&!task.isVisible()&&task.received==20000&&v.progressItem->isEnabled());
        REQUIRE(v.canCapture()&&downloads==1&&checks==2&&!QApplication::activeModalWidget());
        v.inDialog=true;
        task.receive(payload.mid(20000));task.finishFile();QTest::qWait(70);
        REQUIRE(!task.isVisible()&&task.state==UpdateDialog::Ready&&installs==0);
        v.inDialog=false;QTest::qWait(650);
        REQUIRE(!v.isVisible()&&task.isVisible()&&!task.isModal()&&task.headline.contains(version));
        REQUIRE(task.changes->isVisible()&&task.changes->toPlainText()==(english?en:zh));
        REQUIRE(task.primary->text()==(english?"Install now":"立即安装"));
        snapshot(task,english?"auto-ready-en":"auto-ready-zh");
        task.secondary->click();REQUIRE(installs==0&&QFileInfo(task.filePath).size()==payload.size());
    }
    {
        Viewer manual(ini);
        auto &task=manual.updateTask;
        task.destination=destination;
        manual.prefs.setValue("updates/checkOnStartup",false);
        manual.checkAtStartup();REQUIRE(checks==2);
        QTimer::singleShot(1500,&task,[&]{if(task.isVisible())task.reject();});
        manual.openUpdate();QTest::qWait(80);
        REQUIRE(checks==3&&downloads==1&&task.isVisible()&&task.state==UpdateDialog::Ready);
        REQUIRE(task.manualOnly->isChecked()&&task.changes->isVisible()&&!task.isModal());
        task.reject();
    }
    UpdateDialog::simulateRequest=nullptr;
    qInfo()<<"PASS automatic background download, tray startup, skip, manual-only, deferred localized confirmation, reuse without install";
}
static void checkBackgroundDownload(Viewer &v,QTemporaryDir &temp){
    auto &d=v.updateTask;
    const auto originalDir=d.destination;
    const auto installer=d.installRequested;
    d.destination=temp.filePath("background updates");
    const QByteArray payload(300000,'a');
    int installs=0,requests=0;
    d.installRequested=[&](UpdateDialog &task){
        REQUIRE(task.state==UpdateDialog::Preparing);
        ++installs;task.setState(UpdateDialog::Current);task.accept();
    };
    UpdateDialog::simulateRequest=[&](UpdateDialog &task,const QUrl &url){
        ++requests;
        if(task.state==UpdateDialog::Checking){
            task.latest={"1.10.20",payload.size(),QCryptographicHash::hash(payload,QCryptographicHash::Sha256),{},{}};
            task.setState(UpdateDialog::Available);
        }else{
            REQUIRE(url==task.latest.archive()&&task.state==UpdateDialog::Downloading);
            task.receive(payload.left(100000));
        }
    };
    REQUIRE(!v.progressItem->isEnabled());
    QTimer::singleShot(60,&v,[&]{
        auto sheet=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
        REQUIRE(sheet&&sheet->page==Settings);
        QTimer::singleShot(70,&v,[&]{
            REQUIRE(QApplication::activeModalWidget()==&d);
            d.primary->click();
            REQUIRE(d.state==UpdateDialog::Downloading&&d.primary->isEnabled());
            REQUIRE(d.primary->text()==(english?"Run in background":"后台下载"));
            snapshot(d,english?"background-en":"background-zh");
            d.primary->click();
        });
        sheet->updateButton->click();
        REQUIRE(!sheet->isVisible());
    });
    v.settings();
    REQUIRE(!d.isVisible()&&!v.inDialog&&v.canCapture()&&v.progressItem->isEnabled());
    REQUIRE(d.statsTimer.isActive()&&d.temp&&d.temp->isOpen()&&requests==2);
    auto originalLanguage=languageMode;
    setLanguage(english?Chinese:English);
    REQUIRE(d.primary->text()==(english?"Run in background":"后台下载"));
    setLanguage(originalLanguage);
    const auto before=v.filePath;
    REQUIRE(v.load(before)&&v.isVisible());
    d.receive(payload.mid(100000,100000));
    v.tray.activated(QSystemTrayIcon::Context);
    REQUIRE(v.menu.isVisible());
    snapshot(v.menu,english?"progress-menu-en":"progress-menu-zh");
    QTimer::singleShot(100,&v,[&]{
        REQUIRE(QApplication::activeModalWidget()==&d&&d.received==200000&&requests==2);
        d.primary->click();
    });
    v.progressItem->click();QTest::qWait(180);
    REQUIRE(!d.isVisible()&&v.canCapture());
    v.testDesktop=QImage(v.screen()->size(),QImage::Format_RGB32);v.testDesktop.fill(Qt::white);
    QTimer::singleShot(100,&v,[&]{
        auto shot=dynamic_cast<Editor*>(QApplication::activeModalWidget());
        REQUIRE(shot&&shot->canvas->desktop);
        d.receive(payload.mid(200000));d.finishFile();QTest::qWait(60);
        REQUIRE(d.state==UpdateDialog::Ready&&!d.isVisible()&&installs==0);
        REQUIRE(QApplication::activeModalWidget()==shot);
        shot->reject();
    });
    v.startCapture();
    QTest::qWait(650);
    REQUIRE(d.isVisible()&&!d.isModal()&&d.testAttribute(Qt::WA_ShowWithoutActivating));
    REQUIRE(d.primary->text()==(english?"Install now":"立即安装"));
    REQUIRE(d.secondary->text()==(english?"Later":"稍后安装"));
    snapshot(d,english?"ready-en":"ready-zh");
    d.secondary->click();
    REQUIRE(!d.isVisible()&&installs==0&&QFileInfo(d.filePath).size()==payload.size());
    QTimer::singleShot(80,&v,[&]{
        REQUIRE(QApplication::activeModalWidget()==&d&&d.state==UpdateDialog::Ready);
        d.primary->click();
    });
    v.openUpdate();
    REQUIRE(installs==1&&requests==2&&!v.inDialog&&!v.progressItem->isEnabled());
    UpdateDialog::simulateRequest=nullptr;d.installRequested=installer;d.destination=originalDir;
    qInfo()<<"PASS background download, tray reopen, image viewing, capture deferral, language change, later and explicit install";
}
static void checkResume(QTemporaryDir &temp){
    const QByteArray bytes(80000,'x');
    Release rel{"1.10.20",bytes.size(),QCryptographicHash::hash(bytes,QCryptographicHash::Sha256),{},{}};
    const auto dir=temp.filePath("portable app/updates");
    const auto name="LightView-"+rel.version+"-"+QString::fromLatin1(rel.sha256.toHex())+".part";
    const auto part=dir+"/"+name;
    REQUIRE(install::put(dir+"/user.part","keep"));
    REQUIRE(install::put(dir+"/LightView-1.10.2-"+QString(64,'b')+".part","obsolete"));
    QTcpServer server;
    REQUIRE(server.listen(QHostAddress::LocalHost));
    const QUrl url("http://127.0.0.1:"+QString::number(server.serverPort())+"/test");
    QList<QByteArray> requests;
    QList<QByteArray> responses;
    QObject::connect(&server,&QTcpServer::newConnection,&server,[&]{
        auto socket=server.nextPendingConnection();REQUIRE(socket);
        QObject::connect(socket,&QTcpSocket::readyRead,socket,[&,socket]{
            if(!socket->peek(16384).contains("\r\n\r\n"))return;
            requests<<socket->readAll().toLower();
            REQUIRE(!responses.isEmpty());
            socket->write(responses.takeFirst());socket->disconnectFromHost();
        });
    });
    auto setup=[&](UpdateDialog &d){
        d.destination=dir;d.latest=rel;d.testArchive=url;
        d.network.setProxy(QNetworkProxy::NoProxy);
        d.setState(UpdateDialog::Available);
    };
    auto wait=[](auto condition){
        QElapsedTimer t;t.start();
        while(!condition()&&t.elapsed()<7000)QTest::qWait(20);
        REQUIRE(condition());
    };
    const QByteArray full="HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Length: 80000\r\n\r\n";
    const QByteArray tail="HTTP/1.1 206 Partial Content\r\nConnection: close\r\nContent-Range: bytes 32000-79999/80000\r\nContent-Length: 48000\r\n\r\n";
    const QByteArray busy="HTTP/1.1 503 Busy\r\nConnection: close\r\nContent-Length: 0\r\n\r\n";
    {
        UpdateDialog d(nullptr);setup(d);d.show();
        responses<<full+bytes.left(32000)<<tail+bytes.mid(32000);
        d.download();
        wait([&]{return d.retryTimer.isActive()||d.state==UpdateDialog::Failed;});
        REQUIRE(d.received==32000&&d.retries==1&&d.retryTimer.isActive());
        REQUIRE(d.statusLine().contains(english?"Retrying":"秒后重试"));
        REQUIRE(d.secondary->text()==(english?"Pause download":"暂停下载"));
        snapshot(d,english?"retry-en":"retry-zh");
        wait([&]{return d.state!=UpdateDialog::Downloading;});
        REQUIRE(d.state==UpdateDialog::Ready&&requests.size()==2);
        REQUIRE(!requests.first().contains("range:")&&requests.last().contains("range: bytes=32000-"));
        REQUIRE(QFileInfo(d.filePath).size()==bytes.size());
    }
    REQUIRE(QFileInfo(part).size()==bytes.size());
    REQUIRE(QFile::remove(part)&&QDir(dir).entryList(QDir::Files)==QStringList{"user.part"});
    {
        UpdateDialog d(nullptr);setup(d);
        REQUIRE(d.startFile());d.receive(bytes.left(32000));
        d.interrupted();d.secondary->click();
        REQUIRE(!d.retryTimer.isActive()&&!d.statsTimer.isActive()&&QFileInfo(part).size()==32000);
    }
    install::cleanDownloads(dir);
    REQUIRE(QFile::exists(part));
    {
        UpdateDialog d(nullptr);setup(d);
        responses<<QByteArray(tail).replace("32000-","34000-")+bytes.mid(32000);
        d.download();wait([&]{return d.state==UpdateDialog::Failed;});
        REQUIRE(requests.last().contains("range: bytes=32000-")&&QFileInfo(part).size()==32000);
    }
    {
        UpdateDialog d(nullptr);setup(d);
        responses<<full+bytes;
        d.download();wait([&]{return d.state==UpdateDialog::Ready;});
        REQUIRE(requests.last().contains("range: bytes=32000-")&&d.received==bytes.size());
    }
    {
        UpdateDialog d(nullptr);setup(d);
        REQUIRE(install::put(part,bytes.left(32000)));
        responses<<"HTTP/1.1 416 Range Not Satisfiable\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"<<full+bytes;
        d.download();wait([&]{return d.retryTimer.isActive();});
        REQUIRE(!d.received);d.retryTimer.start(1);
        wait([&]{return d.state==UpdateDialog::Ready;});
        REQUIRE(!requests.last().contains("range:"));
    }
    {
        UpdateDialog d(nullptr);setup(d);
        REQUIRE(install::put(part,bytes.left(32000)));
        for(int i=0;i<=d.maxRetries;++i)responses<<busy;
        d.download();
        for(int i=1;i<=d.maxRetries;++i){
            wait([&]{return d.retries>=i&&d.retryTimer.isActive();});
            REQUIRE(d.retries==i&&d.received==32000&&d.retryTimer.interval()==(1000<<i));
            d.retryTimer.start(1);
        }
        wait([&]{return d.state==UpdateDialog::Failed;});
        REQUIRE(!d.active&&d.retryDownload&&QFileInfo(part).size()==32000);
        responses<<tail+bytes.mid(32000);
        d.primary->click();wait([&]{return d.state==UpdateDialog::Ready;});
        REQUIRE(requests.last().contains("range: bytes=32000-")&&responses.isEmpty());
    }
    {
        UpdateDialog d(nullptr);setup(d);
        d.destination=temp.filePath("speed sample");
        d.latest.size=17827138;d.show();
        REQUIRE(d.startFile());d.receive(QByteArray(6754321,'y'));
        d.samples={{-4000,5454321}};d.refreshStats();
        REQUIRE(d.speed>200000&&d.speed<=325000&&d.timeLeft().contains(english?" s":" 秒"));
        REQUIRE(d.progressText().endsWith("37%"));
        snapshot(d,english?"speed-en":"speed-zh");
        d.discardFile();
    }
    REQUIRE(QFile::exists(dir+"/user.part"));
    qInfo()<<"PASS HTTP drop, Range resume, pause, cache cleanup, invalid range, 200 fallback, 416, five retries, manual resume, speed and ETA";
}
static void checkUpdateDialog(Viewer &viewer,QTemporaryDir &temp){
    UpdateDialog d(&viewer);
    d.destination=temp.filePath("updates");
    d.current="1.9.9";
    const QByteArray payload="example archive contents";
    d.manifest=QJsonDocument(QJsonObject{{"version","1.10.0"},{"size",int(payload.size())},
        {"sha256",QString::fromLatin1(QCryptographicHash::hash(payload,QCryptographicHash::Sha256).toHex())}}).toJson();
    d.readManifest();
    REQUIRE(d.state==UpdateDialog::Available);
    REQUIRE(!d.latest.newerThan("1.10.0")&&!d.latest.newerThan("1.11.0"));
    REQUIRE(Release::parse(QByteArray(d.manifest).replace("1.10.0","1.10.0-test")).version.isEmpty());
    REQUIRE(!Release::trusted(QUrl("http://github.com/"))&&!Release::trusted(QUrl("https://github.com.invalid/")));
    REQUIRE(Release::trusted(d.latest.archive()));
    REQUIRE(d.primary->text()==(english?"Update now":"立即更新"));
    d.show();QTest::qWait(60);
    auto shot=[&](QString name){snapshot(d,name+(english?"-en":"-zh"));};
    shot("available");checkSettingsDrag(d,&d);
    REQUIRE(d.startFile());d.receive(payload.left(12));shot("transfer");
    auto part=d.temp->fileName();
    d.secondary->click();REQUIRE(QFileInfo(part).size()==12&&!d.active);
    REQUIRE(d.startFile()&&d.received==12);d.receive(QByteArray(payload.size()-12,'x'));d.finishFile();
    REQUIRE(d.state==UpdateDialog::Failed&&!d.temp);shot("mismatch");
    REQUIRE(d.startFile());d.receive(payload+"x");REQUIRE(d.state==UpdateDialog::Failed&&!d.temp);
    REQUIRE(d.startFile());d.receive(payload);d.finishFile();
    REQUIRE(d.state==UpdateDialog::Ready&&QFileInfo::exists(d.filePath));
    REQUIRE(!install::extract(d.filePath,d.latest.sha256,d.latest.version,temp.filePath("invalid")));
    d.setState(UpdateDialog::Preparing);shot("prepare");d.setState(UpdateDialog::Restarting);shot("restart");
    const auto archive=d.filePath;d.stop();REQUIRE(!QFileInfo::exists(archive));
    REQUIRE(!install::stageName("../unsafe")&&!install::stageName(".LightView-update-XXXXXX/.."));
    REQUIRE(install::stageName(".LightView-update-a1b2c3"));
    d.current=qApp->applicationVersion();d.readManifest();REQUIRE(d.state==UpdateDialog::Current);shot("current");
    d.manifest="invalid";d.readManifest();REQUIRE(d.state==UpdateDialog::Failed);
    qInfo()<<"PASS update manifest, version order, cancellation, integrity, invalid archives and bilingual dialogs";
}
static int checkLiveUpdate(QTemporaryDir &temp,const QString &seed){
    UpdateDialog d(nullptr);
    d.current="1.9.0";d.destination=temp.filePath("updates");
    QObject::connect(&d.network,&QNetworkAccessManager::finished,&d,[](QNetworkReply *r){
        qInfo()<<r->url().host()<<r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()
               <<r->request().rawHeader("Range")<<r->rawHeader("Content-Range");
    });
    QElapsedTimer timer;timer.start();
    d.check();
    auto wait=[&]{
        qint64 reportAt=timer.elapsed()+15000;
        while((d.active||d.retryTimer.isActive())&&timer.elapsed()<600000){
            QTest::qWait(60);
            if(timer.elapsed()>=reportAt){
                qInfo()<<"Progress"<<d.received<<"of"<<d.latest.size;
                reportAt+=15000;
            }
        }
        qInfo()<<"State"<<d.state<<d.latest.version<<d.received<<d.detail;
    };
    wait();
    if(d.state!=UpdateDialog::Available)return 1;
    if(!seed.isEmpty()){
        QFile file(seed);
        REQUIRE(file.open(QIODevice::ReadOnly)&&file.size()==d.latest.size&&file.size()>131072);
        const QByteArray bytes=file.readAll();
        REQUIRE(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256)==d.latest.sha256);
        UpdateDialog previous(nullptr);
        previous.latest=d.latest;previous.destination=d.destination;
        REQUIRE(previous.startFile());
        previous.receive(bytes.chopped(131072));previous.reject();
    }
    d.primary->click();wait();
    if(d.state!=UpdateDialog::Ready)return 2;
    if(!install::extract(d.filePath,d.latest.sha256,d.latest.version,temp.filePath("unpacked")))return 5;
    QFile file(d.filePath);
    if(!file.open(QIODevice::ReadOnly)||file.read(2)!="PK")return 3;
    qInfo()<<"PASS GitHub update download"<<d.latest.version<<d.latest.sha256.toHex();
    if(d.latest.version==qApp->applicationVersion()){
        d.current=qApp->applicationVersion();d.readManifest();
        if(d.state!=UpdateDialog::Current)return 4;
        qInfo()<<"PASS current version";
    }
    return 0;
}
// Only compiled in ViewerChecks. These subprocesses use a temporary profile
// and offscreen widgets. Never point a fixture at an existing installation.
static void recordFixture(const QString &message){
    QFile log(qEnvironmentVariable("LIGHTVIEW_TEST_PROFILE")+"/events.txt");
    REQUIRE(log.open(QIODevice::Append));
    log.write(message.toUtf8()+'\n');
}
static void startFixture(Viewer &viewer,const QStringList &args,bool restarting){
    recordFixture("primary "+install::processId()+" "+args.value(1));
    if(restarting){
        bool found=false;
        for(auto w:QApplication::topLevelWidgets())if(auto pin=dynamic_cast<DesktopPin*>(w)){
            found=pin->marks.size()==1&&pin->marks[0].text=="中文 Test"&&pin->image.pixelColor(0,0)==Qt::red;
        }
        recordFixture(args[1]+(found?" restored":" missing"));
        QTimer::singleShot(100,qApp,[]{QCoreApplication::exit(0);});
    }else if(args.value(1)==trayArgument){
        REQUIRE(!viewer.isVisible()&&viewer.tray.isVisible());
        recordFixture("tray ready");
        QTimer::singleShot(3500,&viewer,[&viewer]{
            REQUIRE(!viewer.isVisible()&&viewer.tray.isVisible());
            recordFixture("still hidden");
            QCoreApplication::exit(0);
        });
    }else if(args.value(1)=="--fixture-race"){
        QTimer::singleShot(6500,qApp,[&viewer]{
            QCoreApplication::exit(viewer.picture.isNull()?12:0);
        });
    }else if(args.value(1)=="--fixture-update"){
        QTimer::singleShot(100,&viewer,[&viewer,args]{
            QImage pixels(50,40,QImage::Format_ARGB32);pixels.fill(Qt::red);
            auto pin=new DesktopPin(pixels,QRect(30,30,50,40),viewer.screen(),&viewer.prefs);
            Mark m;m.type=TypeTool;m.text="中文 Test";pin->marks<<m;pin->show();
            UpdateDialog d(&viewer);
            d.latest.size=QFileInfo(args.at(2)).size();d.latest.sha256=QByteArray::fromHex(args.at(3).toLatin1());
            d.latest.version=qApp->applicationVersion();d.setState(UpdateDialog::Available);
            UpdateDialog::simulateRequest=[&](UpdateDialog &dialog,const QUrl &url){
                REQUIRE(url==d.latest.archive()&&dialog.state==UpdateDialog::Downloading);
                QFile file(args.at(2));REQUIRE(file.open(QIODevice::ReadOnly));
                while(!file.atEnd())dialog.receive(file.read(256*1024));
                dialog.finishFile();
            };
            d.installRequested=[&](UpdateDialog &dialog){viewer.installUpdate(dialog);};
            QTimer::singleShot(10,&d,[&]{
                d.primary->click();
                REQUIRE(d.state==UpdateDialog::Ready&&!viewer.leaving);
                d.primary->click();if(!viewer.leaving)d.reject();
            });
            d.exec();
            if(!viewer.leaving){recordFixture(d.detail);QCoreApplication::exit(10);}
        });
    }else QTimer::singleShot(0,qApp,[]{QCoreApplication::exit(11);});
}
// Exercise the Windows platform plugin. QTest's widget-level input would
// bypass its session-manager gate and pass even with input still blocked.
static void checkSessionInput(Viewer &v,QApplication &app){
    const auto window=reinterpret_cast<HWND>(v.winId());
    v.hide();app.processEvents();
    REQUIRE(SendMessageW(window,WM_QUERYENDSESSION,0,ENDSESSION_LOGOFF)==TRUE);
    // Intentionally leave the query pending through both tray and file restore.
    v.tray.activated(QSystemTrayIcon::Context);
    REQUIRE(v.menu.isVisible());
    const auto popup=reinterpret_cast<HWND>(v.menu.winId());
    SendMessageW(popup,WM_KEYDOWN,VK_ESCAPE,1);
    SendMessageW(popup,WM_KEYUP,VK_ESCAPE,0xc0000001);
    app.processEvents();
    REQUIRE(!v.menu.isVisible());
    v.restore();QTest::qWait(100);v.hoverTimer.stop();
    const auto point=v.previewBtn->geometry().center()*v.devicePixelRatioF();
    const auto pos=MAKELPARAM(point.x(),point.y());
    for(bool checked:{true,false}){
        // Native capture checks the actual pointer position. A synthetic
        // click alone can trigger Leave and hide the target before release.
        QTest::mouseMove(&v,v.previewBtn->geometry().center());
        v.syncHover(v.previewBtn->geometry().center());
        REQUIRE(v.childAt(v.previewBtn->geometry().center())==v.previewBtn);
        SendMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,pos);
        SendMessageW(window,WM_LBUTTONUP,0,pos);
        app.processEvents();
        REQUIRE(v.previewBtn->isChecked()==checked);
    }
    SendMessageW(window,WM_ENDSESSION,FALSE,ENDSESSION_LOGOFF);
    REQUIRE(!v.leaving&&v.isVisible());
    qInfo()<<"PASS Windows session query, tray keyboard and viewer mouse input before cancellation";
}
int runTests(QApplication &app,const QStringList &input){
    if(input.value(1)=="--unpack-test"){
        QTemporaryDir stage;
        const auto path=input.at(2);
        QFile zip(path);REQUIRE(zip.open(QIODevice::ReadOnly));
        const auto digest=QCryptographicHash::hash(zip.readAll(),QCryptographicHash::Sha256);
        if(!install::extract(path,digest,input.at(3),stage.path()+"/files")){
            QZipReader archive(path);
            qInfo()<<"Cannot extract"<<archive.count()<<archive.status();
            for(auto entry:archive.fileInfoList())if(!entry.isFile||!install::files().contains(entry.filePath))
                qInfo()<<"Unexpected entry"<<entry.filePath<<entry.isFile;
            return 8;
        }
        qInfo()<<"PASS archive"<<input.at(3);return 0;
    }
    QTemporaryDir temp;REQUIRE(temp.isValid());
    if(input.contains("--preview-benchmark")){setLanguage(English);return previewBenchmark(temp);}
    if(input.contains("--navigation-benchmark")){setLanguage(English);return navigationBenchmark(temp);}
    if(input.contains("--live-update")){setLanguage(English);return checkLiveUpdate(temp,input.value(2));}
    auto args=input;
    const bool useEnglish=args.removeAll("--english")>0;
    if(args.size()==1)args=makeFixtures(temp);
    REQUIRE(args.size()==4);
    const auto pref=temp.filePath("pref.ini");
    QSettings(pref,QSettings::IniFormat).setValue("display/pinned",true);
    QSettings(pref,QSettings::IniFormat).setValue("ui/language",int(useEnglish?English:Chinese));
    Viewer v(pref);
    const bool native=app.platformName()=="windows";
    qInfo()<<"Platform"<<app.platformName()<<"tray available"<<QSystemTrayIcon::isSystemTrayAvailable();
    v.show();app.processEvents();v.hoverTimer.stop();snapshot(v,"start");
    REQUIRE(v.openBtn->isVisible()&&v.closeAction()==AskOnClose);
    REQUIRE(v.load(args.at(1)));app.processEvents();v.hoverTimer.stop();
    REQUIRE(v.picture.size()==QSize(7584,3752));
    if(native)checkSessionInput(v,app);
    REQUIRE(v.size()==(v.screen()->availableGeometry().size()*(2./3.)).expandedTo({280,156}));
    const auto initialFrame=v.geometry();
    const auto buttons=[&]{return QList<QRect>{v.previewBtn->geometry(),v.prevBtn->geometry(),v.nextBtn->geometry(),
        v.closeBtn->geometry(),v.minus->geometry(),v.grip->geometry()};};
    const auto initialButtons=buttons();
    REQUIRE(v.load(args.at(2))&&v.geometry()==initialFrame&&buttons()==initialButtons);
    REQUIRE(v.picture.height()>v.picture.width()&&v.zoom==v.fit());
    REQUIRE(v.load(args.at(3))&&v.geometry()==initialFrame&&buttons()==initialButtons);
    REQUIRE(v.load(args.at(1))&&v.geometry()==initialFrame&&buttons()==initialButtons);
    qInfo()<<"PASS two-thirds canvas, portrait/landscape switching and fixed controls";
    checkLanguages(v,app,temp);
    checkStartupUpdates(v);
    checkUpdateDialog(v,temp);
    checkResume(temp);
    checkBackgroundDownload(v,temp);
    checkAutomaticUpdate(temp);
    // The standalone transfer windows temporarily own keyboard focus.
    v.raise();v.activateWindow();v.setFocus();QTest::qWait(120);
    auto leave=[&]{QEvent ev(QEvent::Leave);QApplication::sendEvent(&v,&ev);};
    leave();const QRect corner(12,12,qMin(212,v.width()-172),56);
    const auto pixels=v.grab(corner).toImage();
    v.syncHover(v.rect().center());REQUIRE(v.closeBtn->isVisible()&&v.minus->isVisible()&&!v.openBtn->isVisible());
    REQUIRE(v.grab(corner).toImage()!=pixels);
    REQUIRE(v.imageName==QFileInfo(v.filePath).fileName());
    REQUIRE(captionText(v.imageName,v.imageNameArea().width())==v.imageName);
    leave();REQUIRE(v.grab(corner).toImage()==pixels);
    v.syncHover(v.rect().center());
    REQUIRE(v.previewBtn->isVisible()&&!v.previews.isVisible());
    qInfo()<<"PASS upper-left filename appears and disappears with controls";
    snapshot(v,"hover");
    checkEditor(v,temp,app);
    v.activateWindow();v.setFocus();QTest::qWait(80);
    REQUIRE(v.load(args.at(1)));app.processEvents();
    leave();REQUIRE(!v.closeBtn->isVisible()&&!v.minus->isVisible());
    snapshot(v,"clean");
    REQUIRE(!v.prevBtn->isVisible()&&!v.nextBtn->isVisible());
    auto hover=[&]{v.syncHover(v.rect().center());};
    QImage sample(640,340,QImage::Format_RGB32);
    sample.fill(QColor("#f1f3ff"));
    REQUIRE(sample.save(temp.filePath("图1.PNG")));
    REQUIRE(v.load(temp.filePath("图1.PNG")));hover();
    REQUIRE(v.imageName=="图1.PNG");
    REQUIRE(v.imageCounter()==uiText("（1/1）"," (1/1)"));
    const QString longName="截图 & Test."+QString(80,'A')+".01.JpEg";
    const auto shortened=captionText(longName,140);
    REQUIRE(shortened.startsWith("截")&&shortened.contains(QChar(0x2026))&&shortened.endsWith(".JpEg"));
    REQUIRE(QFontMetrics(lvFont(13,500)).horizontalAdvance(shortened)<=140-18);
    REQUIRE(!v.prevBtn->isEnabled()&&!v.nextBtn->isEnabled());
    REQUIRE(sample.save(temp.filePath("图10.png")));
    REQUIRE(sample.save(temp.filePath("图2.jpg")));
    auto awaitCount=[&](int target){
        for(int i=0;i<40&&v.neighbors.size()!=target;++i)QTest::qWait(50);
        REQUIRE(v.neighbors.size()==target);
    };
    awaitCount(3);
    REQUIRE(v.imageCounter()==uiText("（1/3）"," (1/3)"));
    checkViewerEdges(v);
    REQUIRE(v.position==0&&!v.prevBtn->isEnabled()&&v.nextBtn->isEnabled());
    v.step(-1);REQUIRE(v.position==0);
    hover();snapshot(v,"first");
    QTest::mouseClick(v.nextBtn,Qt::LeftButton);
    awaitImage(v,1);
    REQUIRE(v.position==1&&v.filePath.endsWith("图2.jpg")&&v.prevBtn->isEnabled()&&v.nextBtn->isEnabled());
    REQUIRE(v.imageCounter()==uiText("（2/3）"," (2/3)"));
    hover();QTest::mouseClick(v.nextBtn,Qt::LeftButton);
    awaitImage(v,2);
    REQUIRE(v.position==2&&v.filePath.endsWith("图10.png")&&!v.nextBtn->isEnabled());
    QTest::keyClick(&v,Qt::Key_Right);REQUIRE(v.position==2);
    hover();QTest::mouseClick(v.prevBtn,Qt::LeftButton);
    awaitImage(v,1);
    REQUIRE(v.position==1);
    REQUIRE(QFile::remove(temp.filePath("图10.png")));awaitCount(2);
    REQUIRE(v.imageCounter()==uiText("（2/2）"," (2/2)"));
    REQUIRE(!v.nextBtn->isEnabled());
    QTest::keyClick(&v,Qt::Key_Left);awaitImage(v,0);
    qInfo()<<"PASS navigation and watcher";
    checkNeighbors(v,temp);
    checkRotation(v,temp);
    checkPreviews(v,temp);
    {
        FormatDialog f(&v,temp.filePath("association.ini"));
        qInfo()<<"Types"<<association::types();
        bool confirmed=false,opened=false;
        f.query=[&](QString ext){return confirmed&&ext=="jpg";};
        f.launch=[&]{opened=true;return true;};
        f.show();app.processEvents();
        constrain(&f,v.screen()->availableGeometry().center()-f.rect().center(),v.screen());
        checkSettingsDrag(f,&f);checkSettingsDrag(f,f.options.first());checkSettingsDrag(f,f.selectButton);
        REQUIRE(!opened);
        REQUIRE(f.selected().isEmpty()&&!f.applyButton->isEnabled());
        QTest::mouseClick(f.selectButton,Qt::LeftButton);REQUIRE(f.allChecked());
        QTest::mouseClick(f.selectButton,Qt::LeftButton);REQUIRE(f.selected().isEmpty());
        for(auto item:f.options)if(item->text()=="jpg"||item->text()=="png")QTest::mouseClick(item,Qt::LeftButton);
        REQUIRE(f.selected().size()==2);snapshot(f,"formats");
        QTest::mouseClick(f.applyButton,Qt::LeftButton);
        REQUIRE(association::registered(f.registry)==f.selected()&&opened&&!f.failure);
        REQUIRE(f.registry.value("Classes/LightView.Image.png/shell/open/command/.").toString().endsWith("\"%1\""));
        for(auto key:f.registry.allKeys())REQUIRE(!key.contains("UserChoice")&&!key.contains("jpeg"));
        confirmed=true;f.refresh();snapshot(f,"confirmed");
        REQUIRE(f.options.first()->active&&!f.options.first()->isEnabled());
        for(auto item:f.options)if(item->text()=="png")QTest::mouseClick(item,Qt::LeftButton);
        opened=false;QTest::mouseClick(f.applyButton,Qt::LeftButton);
        REQUIRE(association::registered(f.registry)==QStringList{"jpg"}&&!opened);
        f.reject();
    }
    qInfo()<<"PASS association selection and registration (isolated)";
    REQUIRE(v.load(args.at(1)));app.processEvents();v.hoverTimer.stop();
    auto choose=[&](Page kind,QString target,QString name,bool remember=false){
        QTimer::singleShot(60,&v,[=]{
            Sheet *dialog=dynamic_cast<Sheet*>(QApplication::activeModalWidget());REQUIRE(dialog&&dialog->page==kind);
            if(kind==Confirm){
                REQUIRE(dialog->remember&&!dialog->remember->isChecked());
                if(remember)QTest::mouseClick(dialog->remember,Qt::LeftButton);
                REQUIRE(dialog->remember->isChecked()==remember);
            }
            snapshot(*dialog,name);
            for(auto b:dialog->findChildren<QAbstractButton*>())if(b->text()==target){QTest::mouseClick(b,Qt::LeftButton);return;}
            qFatal("Missing dialog action");
        });
    };
    auto changeClose=[&](CloseAction from,CloseAction to){
        QTimer::singleShot(50,&v,[=]{
            auto d=dynamic_cast<Sheet*>(QApplication::activeModalWidget());
            REQUIRE(d&&d->page==Settings&&d->closeOptions.checkedId()==from);
            QTest::mouseClick(d->closeOptions.button(to),Qt::LeftButton);
            REQUIRE(d->isVisible()&&d->closeOptions.checkedId()==to);
            snapshot(*d,"settings-"+QString::number(to));d->reject();
        });
        v.settings();REQUIRE(v.closeAction()==to);
    };
    changeClose(AskOnClose,ExitApp);changeClose(ExitApp,ToTray);changeClose(ToTray,AskOnClose);
    choose(Settings,uiText("关闭","Close"),"settings");v.settings();leave();
    choose(About,uiText("知道了","OK"),"about");v.sheet(About);
    v.menu.popup(v.geometry().center());app.processEvents();snapshot(v.menu,"tray");REQUIRE(v.menu.items.size()==5);v.menu.hide();
    REQUIRE(v.load(args.at(2)));app.processEvents();REQUIRE(v.picture.size()==QSize(1840,2904));
    v.syncHover(v.rect().center());snapshot(v,"portrait");
    QTimer::singleShot(90,&v,[]{
        auto ed=dynamic_cast<Editor*>(QApplication::activeModalWidget());REQUIRE(ed);
        REQUIRE(ed->rect().contains(ed->bar->geometry())&&!ed->imageRect().intersects(ed->bar->geometry()));
        ed->paletteKey->click();
        REQUIRE(ed->rect().contains(ed->panel->geometry()));
        auto frame=ed->imageRect().united(ed->bar->geometry()).united(ed->panel->geometry());
        REQUIRE(ed->grab(frame.adjusted(-8,-38,8,3)).save("editor-portrait.png"));
        ed->accept();
    });
    v.edit();
    v.setZoom(1,v.rect().center());REQUIRE(v.zoom==1);v.reset();
    REQUIRE(v.load(args.at(3)));REQUIRE(v.picture.size()==QSize(7680,3464));
    choose(Error,uiText("知道了","OK"),"error");REQUIRE(!v.load(temp.filePath("missing")));
    v.syncHover(v.rect().center());QTest::mouseClick(v.minus,Qt::LeftButton);app.processEvents();REQUIRE(v.isMinimized());
    v.restore();app.processEvents();v.syncHover(v.rect().center());
    choose(Confirm,uiText("关闭","Close"),"cancel",true);QTest::mouseClick(v.closeBtn,Qt::LeftButton);
    REQUIRE(v.isVisible()&&v.closeAction()==AskOnClose);
    choose(Confirm,uiText("隐藏到托盘","Hide to tray"),"confirm");v.close();app.processEvents();
    REQUIRE(v.closeAction()==AskOnClose);
    v.restore();app.processEvents();
    choose(Confirm,uiText("隐藏到托盘","Hide to tray"),"remember",true);v.close();app.processEvents();
    REQUIRE(v.closeAction()==ToTray);
    REQUIRE(QSettings(pref,QSettings::IniFormat).value("window/closeAction").toString()=="tray");
    v.restore();app.processEvents();v.close();app.processEvents();
    if(QSystemTrayIcon::isSystemTrayAvailable()) REQUIRE(!v.isVisible()&&v.tray.isVisible());
    else REQUIRE(v.isMinimized());
    checkCapture(v,app,temp);
    checkScrolling(app,temp,v.prefs);
    changeClose(ToTray,AskOnClose);REQUIRE(!v.isVisible()||v.isMinimized());
    v.tray.activated(QSystemTrayIcon::Trigger);app.processEvents();REQUIRE(v.isVisible()&&!v.isMinimized());
    choose(Confirm,uiText("关闭","Close"),"ask-again");v.close();REQUIRE(v.isVisible());
    v.tray.activated(QSystemTrayIcon::Context);app.processEvents();REQUIRE(v.menu.isVisible());
    QTest::mouseClick(v.menu.items.last(),Qt::LeftButton);app.processEvents();REQUIRE(v.leaving&&!v.tray.isVisible());
    QSettings(temp.filePath("other.ini"),QSettings::IniFormat).setValue("ui/language",int(useEnglish?English:Chinese));
    Viewer second(temp.filePath("other.ini"));second.show();app.processEvents();
    choose(Confirm,uiText("退出软件","Quit"),"quit",true);second.close();REQUIRE(second.leaving&&!second.isVisible()&&!second.tray.isVisible());
    Viewer reopened(temp.filePath("other.ini"));REQUIRE(reopened.closeAction()==ExitApp&&english==useEnglish);
    reopened.show();app.processEvents();reopened.close();
    REQUIRE(reopened.leaving&&!reopened.isVisible()&&!reopened.tray.isVisible());
    qInfo()<<"PASS cancel, unchecked, remembered tray, reset to ask, remembered exit after reopen";
    if(native)qInfo()<<"Native smoke checks passed";
    qInfo()<<"PASS";return 0;
}

