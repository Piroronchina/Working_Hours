#pragma once
#include "ui.hpp"
#include <cmath>

namespace z {
constexpr double pi=3.141592653589793;
struct Painter {
    W c,layout,font;
    Painter(W cr):c(cr),layout(pango_cairo_create_layout(cr)),font(pango_font_description_new()){
        pango_font_description_set_family(font,"Noto Sans,DejaVu Sans,sans-serif");
    }
    ~Painter(){g_object_unref(layout);pango_font_description_free(font);}
    void color(const string&s,double a=1){
        unsigned x=0;
        for(size_t i=1;i<s.size();++i){ char ch=s[i]; x=x*16+(ch<='9'?ch-'0':10+((ch|32)-'a')); }
        cairo_set_source_rgba(c,((x>>16)&255)/255.,((x>>8)&255)/255.,(x&255)/255.,a);
    }
    void round(double x,double y,double w,double h,double r){
        r=std::max(0.,std::min({w/2,h/2,r}));
        cairo_new_path(c);
        cairo_arc(c,x+w-r,y+r,r,-pi/2,0);
        cairo_arc(c,x+w-r,y+h-r,r,0,pi/2);
        cairo_arc(c,x+r,y+h-r,r,pi/2,pi);
        cairo_arc(c,x+r,y+r,r,pi,1.5*pi);
        cairo_close_path(c);
    }
    void rect(double x,double y,double w,double h,double r,const string&s,double a=1){
        round(x,y,w,h,r);color(s,a);cairo_fill(c);
    }
    void line(double x,double y,double u,double v,const string&s,double width=1,double a=1){
        color(s,a);cairo_set_line_width(c,width);cairo_move_to(c,x,y);cairo_line_to(c,u,v);cairo_stroke(c);
    }
    void ring(double x,double y,double r,double sw,const string&s,double a=1){
        color(s,a);cairo_set_line_width(c,sw);cairo_arc(c,x,y,r,0,pi*2);cairo_stroke(c);
    }
    int measure(const string&s,double px,int weight,int &h){
        pango_font_description_set_weight(font,weight);
        pango_font_description_set_absolute_size(font,px*1024.);
        pango_layout_set_font_description(layout,font);
        pango_layout_set_text(layout,s.c_str(),-1);
        int w=0;pango_layout_get_pixel_size(layout,&w,&h);return w;
    }
    void txt(const string&s,double x,double cy,double px,int weight,const string&ink,double limit=0,double align=0){
        int h=0,w=measure(s,px,weight,h);
        if(limit>0 && w>limit){
            px=px*(limit-1)/w;w=measure(s,px,weight,h);
        }
        color(ink);cairo_move_to(c,std::round(x-w*align),std::round(cy-h*.5));pango_cairo_show_layout(c,layout);
    }
    void smallMark(int style,double x,double y,const string&clr){
        cairo_save(c);cairo_translate(c,x,y);
        cairo_set_line_cap(c,1);cairo_set_line_join(c,1);
        color(clr);cairo_set_line_width(c,1.4);
        if(style==0){
            cairo_arc(c,0,2,3.8,pi,2*pi);cairo_stroke(c);
            line(-6,2.4,6,2.4,clr,1.4);line(-3.2,5,3.2,5,clr,1.4);
            line(0,-4,0,-6,clr,1.3);line(-4,-2,-5.5,-3.5,clr,1.3);line(4,-2,5.5,-3.5,clr,1.3);
        }else if(style==1){
            ring(0,0,3,1.4,clr);
            for(int i=0;i<8;i++){double a=i*pi/4;line(5*cos(a),5*sin(a),6.2*cos(a),6.2*sin(a),clr,1.35);}
        }else if(style==2){
            cairo_move_to(c,-1.7,-5.7);
            cairo_curve_to(c,-9,-3,-5,9,3,4.7);cairo_line_to(c,5.4,2.3);
            cairo_curve_to(c,-.2,3.4,-3.2,-1.5,-1.7,-5.7);cairo_fill(c);
            line(2,-3.5,5,-3.5,clr,1.1);line(3.5,-5,3.5,-2,clr,1.1);
        }else if(style==5||style==6){
            round(-6,-3.6,12,8.5,1.8);cairo_stroke(c);
            round(-2,-5.7,4,2,1);cairo_stroke(c);
            if(style==5){
                line(-2,0.6,2,0.6,clr,1.5);line(0,-1.4,0,2.6,clr,1.5);
            }else{
                line(-3,-3,-3,4,clr,1.3);line(3,-3,3,4,clr,1.3);
            }
        }else{
            ring(0,0,5.5,1.4,clr);line(-2.2,0,2.2,0,clr,1.4);
            if(style==3)line(0,-2.2,0,2.2,clr,1.4);
        }
        cairo_restore(c);
    }
};
struct MonthGrid {
    Day focus,start;int rows,w,h;
    static constexpr int head=37;
    MonthGrid(Day current,int width,int height):focus(current),start(monday(first(focus))),
        rows((month(first(focus),1)-start+6)/7),w(width),h(height){}
    int left(int x) const{return 1+int(std::round(x*(w-2.)/7));}
    int top(int y) const{return head+int(std::round(y*(h-1.-head)/rows));}
    Day hit(int x,int y)const{
        if(x<1||y<head||x>=w-1||y>=h-1)return -1000000;
        int i=0,j=0;
        while(i<6&&x>=left(i+1))++i;
        while(j<rows-1&&y>=top(j+1))++j;
        return start+j*7+i;
    }
};
inline void drawMonth(Painter&p,const MonthGrid&g,Day hover,const vector<Event>& data){
    int w=g.w,h=g.h;auto c=p.c;
    cairo_save(c);
    p.round(.5,.5,w-1,h-1,15);cairo_clip(c);
    p.color(tone("#ffffff","#161e2b"));cairo_paint(c);
    p.rect(0,0,w,g.head,0,tone("#fafbfd","#1b2435"));
    Day current=today();
    std::map<int,vector<const Event*>> days;
    for(const auto&e:data)if(e.day>=g.start&&e.day<g.start+7*g.rows)days[e.day].push_back(&e);
    for(int i=0;i<7;i++){
        p.txt(dow[i],(g.left(i)+g.left(i+1))*.5,18,13,700,i==6?tone("#ca5067","#ff94a5"):i==5?tone("#4469ba","#91bcff"):tone("#61718c","#b4c3db"),0,.5);
    }
    for(int row=0;row<g.rows;row++){
        for(int col=0;col<7;col++){
            int d=g.start+row*7+col;
            int x=g.left(col),y=g.top(row),a=g.left(col+1)-x,b=g.top(row+1)-y;
            bool outside=first(d)!=first(g.focus),sel=d==g.focus;
            if(outside||col>=5)p.rect(x,y,a,b,0,outside?tone("#f7f9fc","#111822"):col==6?tone("#fffbfc","#211c2b"):tone("#f9fbff","#172234"));
            if(sel||d==hover)p.rect(x+1,y+1,a-2,b-2,7,sel?tone("#eef3ff","#203456"):tone("#f3f6fe","#212d41"));
            int top=y+(b>=78?17:14);
            if(d==current)p.rect(x+7,top-12,24,24,12,tone("#355de7","#385fdb"));
            p.txt(to_string(date(d).d),x+19,top,14,sel||d==current?800:600,d==current?"#ffffff":outside?tone("#a8b3c5","#73839f"):sel?tone("#2350d0","#a7c7ff"):col==6?tone("#c8465e","#ff91a4"):col==5?tone("#3563ba","#8fbaff"):tone("#293956","#d5def0"),0,.5);
            auto it=days.find(d);
            if(it==days.end()){
                if(d==hover&&validDay(d))p.txt("+",x+a-17,top,19,500,tone("#5676de","#8faaff"),0,.5);
                continue;
            }
            auto &events=it->second;
            Breakdown total;for(auto e:events)total.add(*e);
            bool more=events.size()>1;
            bool twoRows=more&&b>=77;
            int slots=twoRows?2:1,show=std::min(slots,total.count);
            if(total.count>slots)p.txt("+"+to_string(total.count-slots),x+a-10,top,12,700,tone("#586aa1","#a1bafc"),a-43,1.);
            else if(total.paidCount==total.count){
                p.line(x+a-22,top,x+a-19,top+3,tone("#23967a","#6dd8b9"),1.9);
                p.line(x+a-19,top+3,x+a-13,top-4,tone("#23967a","#6dd8b9"),1.9);
            }else if(!total.otMins&&events[0]->kind==Work&&events[0]->mult!=factorScale)
                p.txt(factor(events[0]->mult),x+a-9,top,11,600,outside?tone("#a7b2c4","#7f8eab"):tone("#697a96","#a9b8d2"),a-40,1);
            if(total.otMins){
                int reserved=total.count>slots||total.paidCount==total.count?32:10;
                string extra="+"+hours(total.otMins);
                int h=0;
                if(p.measure(extra,11,600,h)>a-40-reserved)
                    extra="+"+to_string(total.otMins/60)+":"+two(total.otMins%60);
                p.txt(extra,x+a-reserved,top,11,600,tone("#2456b8","#a7c7ff"),a-37-reserved,1);
            }
            double center=x+a*.5;
            int barh=std::clamp((b-36)/2,18,26);
            int y0=top+(b>=78?15:13);
            if(b>104)y0+=(b-104)/4;
            int inner=a-14;
            for(int n=0;n<show;n++){
                auto &e=*events[n];int st=e.style();
                auto clr=outside?tone("#8e9bb1","#889ab8"):(darkMode?darkInk:ink)[st];
                int ty=y0+(barh+3)*n;
                p.rect(x+7,ty,inner,barh,6,outside?tone("#edf0f6","#1e2736"):(darkMode?darkPale:pale)[st]);
                string str=e.kind==Work?e.times(a<148):(e.kind==Bonus?"+":"")+amount(e.pay(),e.currency);
                if(isLeave(e.kind))str=kindNames[e.kind];
                bool mark=inner>71 && (e.kind!=Work||inner>=104||!((e.start%60)&&(e.endTime()%60)));
                if(isLeave(e.kind)&&inner<102)mark=false;
                if(mark)p.smallMark(st,x+19,ty+barh*.5,clr);
                p.txt(str,center+(mark?8:0),ty+barh*.5,13,700,clr,inner-(mark?26:6),.5);
            }
            if(!twoRows&&b>=71&&(events[0]->kind==Work||isLeave(events[0]->kind)||more)){
                int ty=y0+barh+std::max(11,(y+b-y0-barh)/2-1);
                p.txt(total.groups.size()>2?to_string(total.groups.size())+msg::currencies():total.amounts(),center,ty,12,500,outside?tone("#a6b0c1","#7d8fa9"):sel?tone("#3054b4","#c1d6ff"):tone("#586986","#afbed7"),inner,.5);
            }
        }
    }
    for(int j=0;j<g.rows;j++)p.line(0,g.top(j)+.5,w,g.top(j)+.5,tone("#e3e8f1","#2b3649"));
    for(int i=1;i<7;i++)p.line(g.left(i)+.5,g.head,g.left(i)+.5,h,tone("#e3e8f1","#2b3649"));
    int i=(g.focus-g.start)%7,j=(g.focus-g.start)/7;
    p.round(g.left(i)+1.5,g.top(j)+1.5,g.left(i+1)-g.left(i)-3,g.top(j+1)-g.top(j)-3,8);
    p.color(tone("#426cf4","#7da1ff"));cairo_set_line_width(c,2);cairo_stroke(c);
    cairo_restore(c);
    p.round(.5,.5,w-1,h-1,15);p.color(tone("#dae2ef","#354058"));cairo_set_line_width(c,1);cairo_stroke(c);
}
inline void drawSummary(Painter&p,int width,int height,Day d,const Breakdown&all,const string&fallback){
    auto c=p.c;
    cairo_save(c);
    p.round(0,0,width,height,16);cairo_clip(c);
    W bg=cairo_pattern_create_linear(10,0,width,height);
    if(darkMode){
        cairo_pattern_add_color_stop_rgb(bg,0,.09,.15,.28);
        cairo_pattern_add_color_stop_rgb(bg,1,.155,.238,.435);
    }else{
    cairo_pattern_add_color_stop_rgb(bg,0,.101,.174,.391);
    cairo_pattern_add_color_stop_rgb(bg,1,.195,.303,.692);
    }
    cairo_set_source(c,bg);cairo_paint(c);cairo_pattern_destroy(bg);
    for(int i=0;i<10;i++)p.ring(width-18+i*5,12-i*4,42+i*7,1.15,"#a6cfff",.13);
    p.txt(msg::monthEarnings(),19,23,14,600,"#d4dffb");
    if(all.mixed()){
        int i=0;
        double step=(height-96.)/all.groups.size();
        for(const auto &[code,t]:all.groups){
            double center=35+(i++ + .5)*step;
            p.txt(code,20,center,14,700,"#dbe6ff");
            if(t.paidCount==t.count)p.txt("✓",61,center,14,700,"#85f0c0");
            p.txt(labeledAmount(t.total(),code),width-20,center,step>30?22:17,760,"#ffffff",width-101,1);
        }
    }else{
    auto t=all.single(fallback);
    auto price=[&](Money v,bool precise=false){return amount(v,t.currency,precise);};
    p.txt(price(t.total(),true),18,59,32,800,"#ffffff",width-33);
    string extra=msg::wagesAmount()+price(t.wages);
    if(t.otMins&&!t.bonuses&&!t.deductions)
        extra=string(msg::regularPay())+" "+price(t.wages-t.otPay)+"  ·  "+msg::overtime()+" "+price(t.otPay);
    if(t.bonuses)extra+="    + "+price(t.bonuses);
    if(t.deductions)extra+="    − "+price(t.deductions);
    p.txt(extra,20,t.hasLeave()?81:90,13,500,"#e0e9ff",width-36);
    if(t.hasLeave()){
        string line;
        bool both=t.leaveDays[0]&&t.leaveDays[1];
        if(t.leaveDays[0])line=string(both?msg::smallSick():msg::sickPay())+" "+price(t.leaveAmounts[0]);
        if(both)line+="  ·  ";
        if(t.leaveDays[1])line+=string(both?msg::smallVacation():msg::vacationPay())+" "+price(t.leaveAmounts[1]);
        p.txt(line,20,100,12,600,"#a4f0e2",width-36);
    }
    }
    p.line(20,height-63.5,width-20,height-63.5,"#cedbff",1,.25);
    if(all.otMins){
        const array<string,3> titles={msg::hours(),msg::overtime(),msg::shifts()};
        const array<string,3> values={hours(all.mins),hours(all.otMins),to_string(all.shifts)};
        const array<double,4> stops={20,width*.43,width*.80,width-4.};
        for(int i=0;i<3;i++){
            double limit=stops[i+1]-stops[i]-10;
            p.txt(titles[i],stops[i],height-44,12,500,"#c1d1ff",limit);
            p.txt(values[i],stops[i],height-22,18,700,i==1?"#9ff1e3":"#ffffff",limit);
        }
    }else for(int i=0;i<2;++i){
        double x=i?width*.61:20;
        p.txt(i?msg::shifts():msg::hours(),x,height-44,12,500,"#c1d1ff");
        p.txt(i?to_string(all.shifts):hours(all.mins),x,height-22,19,700,"#ffffff",i?width-x-12:width*.56-20);
    }
    cairo_restore(c);
    (void)d;
}
}

