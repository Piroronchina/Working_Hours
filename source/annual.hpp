#pragma once
#include "paint.hpp"

namespace z {
// Draw the chart and the figures from the same totals. Each currency has a separate
// monetary scale. All hours use the same scale.
struct YearLayout {
    int w,h,n;
    int barStart() const {return 199;}
    double row() const {return (h-2.)/(n+1);}
    int top(int n)const {return 1+int(std::round(n*row()));}
    int hit(double y) const{
        for(int i=0;i<n;i++)
            if(y>=top(i+1)&&y<top(i+2))return i;
        return -1;
    }
};
inline void drawYearSummary(Painter&p,int width,int height,const Breakdown& all,const string&fallback){
    auto c=p.c;cairo_save(c);
    p.round(0,0,width,height,15);cairo_clip(c);
    W bg=cairo_pattern_create_linear(10,0,width,height);
    if(darkMode){
        cairo_pattern_add_color_stop_rgb(bg,0,.088,.15,.265);
        cairo_pattern_add_color_stop_rgb(bg,1,.128,.202,.355);
    }else{
        cairo_pattern_add_color_stop_rgb(bg,0,.10,.176,.394);
        cairo_pattern_add_color_stop_rgb(bg,1,.19,.301,.662);
    }
    cairo_set_source(c,bg);cairo_paint(c);cairo_pattern_destroy(bg);
    for(int i=0;i<9;i++)p.ring(width-24+i*6,7-i*4,42+i*8,1.15,"#a6cfff",.115);
    const array<double,6> cols={0,.256,.474,.586,.779,1.0};
    const array<string,5> labels={msg::yearEarnings(),msg::workHours(),msg::shifts(),msg::paid(),msg::outstanding()};
    for(int i=0;i<5;i++){
        int x=int(width*cols[i]),len=int(width*cols[i+1])-x;
        if(i)p.line(x+.5,14,x+.5,height-14,"#d4e4ff",1,.2);
        p.txt(labels[i],x+21,all.mixed()?16:23,13,600,"#d0defa",len-32);
        if(i==1||i==2){
            p.txt(i==1?hours(all.mins):to_string(all.shifts),x+20,all.mixed()?(std::min(height,123)+25)/2:55,22,750,"#f5f8ff",len-34);
            if(i==1&&all.otMins)
                p.txt(string(msg::overtimeIncluded())+"  "+hours(all.otMins),x+20,std::min(height,123)-16,13,600,"#99ebd9",len-34);
            continue;
        }
        auto draw=[&](const Total&t,int row){
            auto v=i==0?t.total():i==3?t.paid:t.total()-t.paid;
            string display=amount(v,t.currency,true);
            if(i==0&&all.mixed())display=t.currency+"    "+labeledAmount(v,t.currency);
            p.txt(display,x+20,all.mixed()?40+row*23:55,all.mixed()?16:(i==0?27:22),730,i==3?"#94f4d4":"#f5f8ff",len-34);
        };
        if(all.mixed()){
            int row=0;
            for(const auto &[code,t]:all.groups)draw(t,row++);
        }else{
            auto t=all.single(fallback);draw(t,0);
            if(i==0&&t.otMins)
                p.txt(string(msg::overtimeIncluded())+"  "+amount(t.otPay,t.currency,true),x+20,height-16,13,600,"#99ebd9",len-34);
        }
    }
    cairo_restore(c);
}
inline void drawAnnual(Painter&p,const YearLayout&g,const vector<ReportLine>&lines,bool useTime,int activeRow){
    const int w=g.w,h=g.h;
    const auto c=p.c;
    const string panel=tone("#ffffff","#161e2b"),header=tone("#f8fafd","#1b2535"),edge=tone("#dfe6f2","#303c52"),
        ruleColor=tone("#ebeff5","#273247"),title=tone("#5c6e8a","#adbcd6"),strong=tone("#1b2c4b","#e0e9fa"),
        body=tone("#3d506e","#bdcce1"),empty=tone("#9aa9be","#71829e"),accent=tone("#2d53c6","#a7c3ff"),
        red=tone("#b43c55","#ff93a8"),green=tone("#16795a","#71dfbf"),active=tone("#eff4ff","#253552");
    int available=w-38;
    array<double,7> right{};
    array<double,7> rel={.37,.49,.596,.685,.782,.89,1.0};
    for(int j=0;j<7;j++)right[j]=19+std::round(rel[j]*available);
    double trackStart=g.barStart(),trackEnd=right[0]-63,trackWidth=trackEnd-trackStart;
    auto value=[&](const Total&t)->Money{return useTime?Money(t.mins):t.total();};
    std::map<string,std::pair<Money,Money>> scales;
    for(const auto&line:lines)if(line.month<12){
        auto &t=line.data;
        auto&bounds=scales[useTime?"":t.currency];
        bounds.first=std::min(bounds.first,value(t));bounds.second=std::max(bounds.second,value(t));
    }
    cairo_save(c);p.round(.5,.5,w-1,h-1,14);cairo_clip(c);
    p.rect(0,0,w,h,0,panel);
    p.rect(0,0,w,g.top(1),0,header);
    auto mid=[&](int i){return (g.top(i)+g.top(i+1))*.5;};
    array<string,7> headings={msg::shifts(),msg::workHours(),msg::wages(),msg::bonuses(),msg::deducted(),msg::paid(),msg::sum()};
    p.txt(msg::month(),19,mid(0),13,700,title);
    p.txt(msg::currency(),119,mid(0),13,700,title);
    p.txt(useTime?msg::hours():msg::earnings(),trackStart,mid(0),12,600,title,trackWidth);
    for(int j=0;j<7;j++)
        p.txt(headings[j],right[j],mid(0),13,700,title,j?right[j]-right[j-1]-8:50,1);
    for(int i=0;i<g.n;++i){
        const auto&line=lines[i];
        const bool all=line.month==12,selected=i==activeRow&&!all;
        const Total&t=line.data;
        auto&code=t.currency;
        const int row=i+1;
        double y=mid(row);
        int start=g.top(row),end=g.top(row+1);
        if(all||selected)p.rect(0,start,w,end-start,0,all?tone("#edf2ff","#1c2b43"):active);
        if(selected)p.rect(0,start,4,end-start,1,tone("#5279ed","#8aaeff"));
        p.line(0,start+.5,w,start+.5,all?edge:ruleColor);
        p.txt(all?msg::yearTotal():months[line.month],19,y,14,all||selected?750:600,selected||all?accent:t.count?strong:title,94);
        p.txt(code.empty()?"—":caption(code),119,y,12,650,t.count?(all?accent:body):empty,75);
        if(!all){
            auto [low,high]=scales[useTime?"":code];
            double step=trackWidth/double(std::max<Money>(1,high-low)),zero=trackStart-low*step;
            double x=zero+value(t)*step;
            const auto barColor=value(t)<0?tone("#df6372","#f68a99"):useTime?tone("#208e81","#4fcbb7"):tone("#527bef","#82a7ff");
            p.rect(trackStart,y-4,trackWidth,8,4,tone("#edf1f8","#283548"));
            if(value(t))p.rect(std::min(x,zero),y-4,std::max(1.,std::abs(x-zero)),8,4,barColor);
            if(low<0)p.line(zero,y-6,zero,y+6,tone("#9aacc8","#95a7c5"),1);
        }
        auto moneyText=[&](Money v){return code.empty()?string("—"):decimal(v,code);};
        array<string,7> vals={to_string(t.shifts),hours(t.mins),moneyText(t.wages),moneyText(t.bonuses),moneyText(-t.deductions),moneyText(t.paid),moneyText(t.total())};
        for(int j=0;j<7;j++){
            auto color=body;
            if(all||j==6)color=strong;
            if(j==3&&t.bonuses)color=green;
            if((j==4&&t.deductions)||(j==6&&t.total()<0))color=red;
            if(all&&j==6&&t.total()>=0)color=accent;
            if(!all&&!t.count){vals[j]="—";color=empty;}
            else if(!all&&((j==3&&!t.bonuses)||(j==4&&!t.deductions))){vals[j]="—";color=empty;}
            p.txt(vals[j],right[j],y,all||j==6?14:13,all||j==6?700:500,color,j?right[j]-right[j-1]-12:52,1);
        }
    }
    cairo_restore(c);
    p.round(.5,.5,w-1,h-1,14);p.color(edge);cairo_set_line_width(c,1);cairo_stroke(c);
}
} // namespace z
