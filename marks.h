#pragma once
#include "design.h"

namespace ui {
enum class ArrowKind { Single, Both, Taper };
inline void drawArrow(QPainter &p,QPointF a,QPointF b,double width,QColor c,ArrowKind style){
    double length=QLineF(a,b).length();
    if(length<.1)return;
    p.save();
    auto u=(b-a)/length,normal=QPointF(-u.y(),u.x());
    bool both=style==ArrowKind::Both,taper=style==ArrowKind::Taper;
    double head=qMin(length*(both?.38:.74),width*(taper?5.4:4.5));
    QPointF base=b-u*head,tail=both?a+u*head:a;
    p.setBrush(c);p.setPen(Qt::NoPen);
    auto wing=normal*head*.49;
    auto w=normal*qMin(width*.5,head*.24);
    if(taper){
        p.drawPolygon(QPolygonF{a-w*.12,base-w*2.1,base-wing,b,base+wing,base+w*2.1,a+w*.12});
    }else{
        QPolygonF polygon{tail-w,base-w,base-wing,b,base+wing,base+w,tail+w};
        if(both)polygon<<tail+wing<<a<<tail-wing;
        p.drawPolygon(polygon);
    }
    p.restore();
}
struct Mark {
    Glyph type=Pencil;
    ArrowKind arrow=ArrowKind::Single;
    QColor color;
    int size=1;
    QPolygonF points;
    QString text;
    int replaces=-1;
    QRect crop;
    QImage tiles;
    QRectF bounds()const{
        if(points.isEmpty())return {};
        if(type==TypeTool)return textArea();
        if(type==NumberMark)return QRectF(points.first()-QPointF(size,size)*.5,QSizeF(size,size));
        if(type==Pixelate)return points.boundingRect();
        if(type==PointerTool)return points.boundingRect().adjusted(-2*size,-2*size,2*size,2*size);
        return points.boundingRect().adjusted(-size*.5,-size*.5,size*.5,size*.5);
    }
    bool hit(QPointF q,double delta)const{
        auto b=bounds().adjusted(-delta,-delta,delta,delta);
        if(!b.contains(q))return false;
        if(type==Pencil||type==Highlight||type==LineMark||type==PointerTool){
            QPainterPath path;path.addPolygon(points);
            QPainterPathStroker s;s.setWidth(size+2*delta);s.setCapStyle(Qt::RoundCap);
            return points.size()==1||s.createStroke(path).contains(q);
        }
        return true;
    }
    QRectF textArea()const{
        auto fm=QFontMetricsF(lvFont(size,600));
        auto lines=text.split('\n');
        double wide=0;
        for(const auto &s:lines)wide=qMax(wide,fm.horizontalAdvance(s));
        return {points.first(),QSizeF(wide,lines.size()*fm.lineSpacing())};
    }
    void paint(QPainter &p)const{
        if(points.isEmpty()||type==Snip)return;
        auto a=points.first(),b=points.last();
        p.setPen(QPen(color,size,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        if(type==Pixelate){
            if(tiles.isNull()){
                p.fillRect(bounds(),QColor(40,35,53,80));p.setPen(QPen(color,1,Qt::DashLine));p.drawRect(bounds());
            }else{
                p.save();p.setRenderHint(QPainter::SmoothPixmapTransform,false);
                p.setRenderHint(QPainter::Antialiasing,false);
                p.setCompositionMode(QPainter::CompositionMode_Source);
                p.drawImage(bounds(),tiles);p.restore();
            }
        }else if(type==NumberMark){
            auto r=bounds();
            p.setPen(Qt::NoPen);p.setBrush(color);p.drawEllipse(r);
            p.setFont(lvFont(qMax(1,qRound(size*(text.size()<3?.59:.44))),700));
            p.setPen(color.red()*299+color.green()*587+color.blue()*114>153000?ink:Qt::white);
            p.drawText(r,Qt::AlignCenter,text);
        }else if(type==LineMark)p.drawLine(a,b);
        else if(type==Pencil||type==Highlight){
            if(type==Highlight){
                QColor translucent=color;translucent.setAlpha(99);
                p.setPen(QPen(translucent,size,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            }
            if(points.size()==1)p.drawPoint(a);
            else p.drawPolyline(points);
        }else if(type==BoxTool)p.drawRect(QRectF(a,b).normalized());
        else if(type==Oval)p.drawEllipse(QRectF(a,b).normalized());
        else if(type==PointerTool)drawArrow(p,a,b,size,color,arrow);
        else if(type==TypeTool){
            p.setPen(color);p.setFont(lvFont(size,600));
            QFontMetricsF fm(p.font());a.ry()+=fm.ascent();
            for(auto line:text.split('\n')){p.drawText(a,line);a.ry()+=fm.lineSpacing();}
        }
    }
};
} // namespace ui
