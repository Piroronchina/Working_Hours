#pragma once
#include "store.hpp"
#include "theme.hpp"
#include "annual.hpp"

namespace z {
inline void notice(W parent,const string&message,bool error=true){
    W dlg=gtk_message_dialog_new(parent,1,error?3:0,0,"%s",message.c_str());
    gtk_window_set_title(dlg,appName);
    gtk_dialog_add_button(dlg,msg::ok(),-5);
    gtk_dialog_run(dlg);gtk_widget_destroy(dlg);
}
inline bool confirm(W parent,const string&message,const string&go){
    W dlg=gtk_message_dialog_new(parent,1,2,0,"%s",message.c_str());
    gtk_window_set_title(dlg,appName);
    gtk_dialog_add_button(dlg,msg::cancel(),-6);
    gtk_dialog_add_button(dlg,go.c_str(),-5);
    gtk_dialog_set_default_response(dlg,-6);
    int result=gtk_dialog_run(dlg);gtk_widget_destroy(dlg);
    return result==-5;
}
struct Dialog {
    W win,body,bar,ok,cancel;
    Dialog(W parent,const string&title,const string&accept=msg::save(),int width=460,int gap=12){
        win=css(gtk_dialog_new(),"zminy");
        gtk_window_set_title(win,title.c_str());
        gtk_window_set_transient_for(win,parent);
        gtk_window_set_modal(win,1);gtk_window_set_resizable(win,0);
        gtk_window_set_position(win,4);
        W content=gtk_dialog_get_content_area(win);
        body=pack(content,margin(css(box(true,gap),"form"),12,12,12,12));
        size(body,width,-1);
        pack(body,label(title,"formtitle"));
        bar=pack(content,css(box(false,8),"actions"));
        space(bar);
        cancel=action(bar,msg::cancel(),"","","",[this]{gtk_dialog_response(win,-6);});
        ok=action(bar,accept,"","primary","",[this]{gtk_dialog_response(win,-5);});
        gtk_widget_set_can_default(ok,1);
        gtk_widget_grab_default(ok);
        signal(win,"key-press-event",[](W w,W e,W raw)->int{
            unsigned k=0;gdk_event_get_keyval(e,&k);
            if((k==0xff0d||k==0xff8d) && g_type_check_instance_is_a(gtk_window_get_focus(w),gtk_entry_get_type())){
                auto *self=static_cast<Dialog*>(raw);
                if(self->allow)gtk_dialog_response(w,-5);
                return 1;
            }
            return 0;
        },this);
    }
    Dialog(const Dialog&)=delete;
    bool allow=true;
    void enabled(bool yes){allow=yes;gtk_widget_set_sensitive(ok,yes);}
    void show(){gtk_widget_show_all(win);}
    int run(){return gtk_dialog_run(win);}
    ~Dialog(){gtk_widget_destroy(win);}
};
struct App {
    Storage store;
    State state,last;
    Day focus=today(),previous=focus,hover=-1000000,todaySeen=today();
    bool canUndo=false;
    bool showingYear=false;
    unsigned lastWheelTime=0;
    int lastWheelStep=0;
    bool lastWheelYear=false;
    int reportYear=date(focus).y,hotRow=-1;
    Annual report;
    Breakdown monthSummary;
    vector<ReportLine> lines;
    string filter;
    W filterSlot{},yearScroll{},summaryScroll{},heroScroll{},scaleLabel{};
    W root{},stack{},calendarTab{},annualTab{},calendarActions{},addButton{},themeSlot{},annualExport{},exportButton{};
    W yearlyCanvas{},yearHero{},yearLabel{},yearPrev{},yearNext{},reportHint{};
    W rateWidget{},window{},canvas{},hero{},monthLabel{},dayLabel{},daySub{},rows{},undo{},paid{},payLabel{},payAction{},dayLeft{},dayRight{},quick[3]{};
    W quickIcon[3]{},quickText[3]{},leaveButtons[2]{};
    void start();
    void buildView();
    void refresh();
    void edit(Event e);
    void settings();
    void rotation();
    void exports();
    void chooseMonth();
    void markMonth();
    void chooseYear();
    void annualPage();
    void showPage(bool analytics);
    void updateYear(bool keepPicker=false);
    void jumpYear(int year);
    void highlightMonth(int index);
    void openMonth(int index);
    void navigateReport(int delta);
    void showThemeButton();
    bool changeTheme(bool dark,W parent);
    YearLayout layout()const{
        return {gtk_widget_get_allocated_width(yearlyCanvas),gtk_widget_get_allocated_height(yearlyCanvas),int(lines.size())};
    }
    void selectDay(Day d){
        if(validDay(d)){focus=d;hover=-1000000;refresh();}
    }
    void newEvent(Kind type=Work){
        auto e=preset(focus,0,state.settings);e.kind=type;edit(e);
    }
    void quickEntry(int n){
        auto e=preset(focus,n,state.settings);
        auto error=check(state.data,e);
        if(!error.empty()){notice(window,error);return;}
        State next=state;
        next.data.push_back(e);
        commit(std::move(next),focus);
    }
    void quickLeave(Kind kind){
        auto e=paidLeave(focus,kind,state.settings);
        auto conflict=[&](const Event&b){return leaveConflict(e,b);};
        Breakdown replacing;
        const Event* prior=nullptr;
        for(const auto&b:state.data)if(conflict(b)){
            if(b.kind==kind){edit(b);return;}
            replacing.add(b);prior=&b;
        }
        if(prior){
            string title=string(replacing.count>1?msg::replaceShifts():msg::replaceDay())+dmy(focus)+"?";
            string what=replacing.count>1?to_string(replacing.count)+" × "+kindNames[Work]:
                prior->kind==Work?prior->times():prior->name();
            auto message=title+"\n\n"+msg::beforeLeave()+what+"   ·   "+replacing.amounts()+
                "\n"+msg::afterLeave()+e.name()+"   ·   "+amount(e.pay(),e.currency,true)+"\n\n"+msg::replaceInfo();
            if(!confirm(window,message,msg::replace()))return;
            if(replacing.count==1)e.note=prior->note;
        }
        State next=state;
        next.data.erase(std::remove_if(next.data.begin(),next.data.end(),conflict),next.data.end());
        next.data.push_back(e);
        commit(std::move(next),focus);
    }
    bool commit(State next,Day destination,bool remember=true,W parent=nullptr){
        try{
            Id id=0;
            // Replacements can remove the largest ID and introduce a different
            // currency in one operation. This must remain a new entry.
            for(const auto&e:state.data)id=std::max(id,e.id);
            for(const auto&e:next.data)id=std::max(id,e.id);
            for(auto&e:next.data)if(e.id==0)e.id=++id;
            std::sort(next.data.begin(),next.data.end(),byDate);
            store.save(next,state);
        }catch(const std::exception&e){
            notice(parent?parent:window,msg::saveError()+string(e.what()));return false;
        }
        if(remember){last=std::move(state);previous=focus;}
        canUndo=remember;state=std::move(next);focus=destination;
        refresh();return true;
    }
    void revert(){
        if(canUndo)commit(last,previous,false);
    }
    MonthGrid grid(){
        return MonthGrid(focus,gtk_widget_get_allocated_width(canvas),gtk_widget_get_allocated_height(canvas));
    }
    Day atMouse(W e){
        double x=0,y=0;gdk_event_get_coords(e,&x,&y);return grid().hit(int(x),int(y));
    }
    void hoverDay(Day d){
        if(d==hover)return;
        hover=d;
        if(auto native=gtk_widget_get_window(canvas)){
            W cursor=validDay(d)?gdk_cursor_new_from_name(gtk_widget_get_display(canvas),"pointer"):nullptr;
            gdk_window_set_cursor(native,cursor);if(cursor)g_object_unref(cursor);
        }
        string message;
        if(validDay(d)){
            message=week[weekday(d)]+", "+dmy(d);
            for(const auto&e:state.data)if(e.day==d){
                message+="\n"+(e.kind==Work?e.times()+e.dayMark():e.name())+"  ·  "+amount(e.pay(),e.currency);
                if(e.overtime)message+="\n"+e.overtimeText();
                if(e.note.size())message+="  ·  "+e.note;
            }
        }
        gtk_widget_set_tooltip_text(canvas,message.empty()?nullptr:message.c_str());
        gtk_widget_queue_draw(canvas);
    }
    void wheel(int step){
        // A wheel notch can arrive twice, e.g. as both a discrete and a smooth
        // event. Pair only adjacent reports, so the next notch needs no delay.
        constexpr unsigned pairWindowMs=16;
        const unsigned now=gtk_get_current_event_time();
        if(lastWheelStep==step&&lastWheelYear==showingYear&&now-lastWheelTime<pairWindowMs){
            lastWheelStep=0;
            return;
        }
        lastWheelTime=now;lastWheelStep=step;lastWheelYear=showingYear;
        // The pointer can stay still while the day or row beneath it changes.
        bool overGrid=showingYear?hotRow>=0:validDay(hover);
        if(showingYear)jumpYear(reportYear+step);
        else selectDay(month(focus,step));
        if(!overGrid)return;
        W device=gtk_get_current_event_device();
        W native=gtk_widget_get_window(showingYear?yearlyCanvas:canvas);
        if(!device||!native)return;
        int x=0,y=0;
        gdk_window_get_device_position(native,device,&x,&y,nullptr);
        if(showingYear)highlightMonth(layout().hit(y));
        else hoverDay(grid().hit(x,y));
    }
    bool keyboard(W e){
        unsigned key=0,mod=0;gdk_event_get_keyval(e,&key);gdk_event_get_state(e,&mod);
        if((mod&4)&&(key=='t'||key=='T')){changeTheme(!darkMode,window);return true;}
        if((mod&4)&&(key==0xff09||key==0xfe20)){showPage(!showingYear);return true;}
        if(showingYear){
            if((mod&4)&&(key=='e'||key=='E')){exports();return true;}
            if(mod&4)return false;
            switch(key){
                case 0xff55:case 0xff51:jumpYear(reportYear-1);break;
                case 0xff56:case 0xff53:jumpYear(reportYear+1);break;
                case 0xff50:jumpYear(date(today()).y);break;
                case 0xff52:navigateReport(-1);break;
                case 0xff54:navigateReport(1);break;
                case 0xff0d:case 0xff8d:if(hotRow>=0)openMonth(hotRow);break;
                case 0xff1b:showPage(false);break;
                default:return false;
            }
            return true;
        }
        if(mod&4){
            if(key=='z'||key=='Z')revert();
            else if(key=='n'||key=='N')newEvent();
            else if(key=='e'||key=='E')exports();
            else return false;
        }else switch(key){
            case 0xff55:selectDay(month(focus,-1));break;
            case 0xff56:selectDay(month(focus,1));break;
            case 0xff50:selectDay(today());break;
            case 0xff51:selectDay(focus-1);break;
            case 0xff52:selectDay(focus-7);break;
            case 0xff53:selectDay(focus+1);break;
            case 0xff54:selectDay(focus+7);break;
            case 0xff0d:case 0xff8d:newEvent();break;
            case '1':case '2':case '3':quickEntry(key-'1');break;
            default:return false;
        }
        return true;
    }
};

inline void App::start(){
    state=store.openDB(folder());
    language=store.savedLanguage();
    applyTheme(store.darkTheme());
    window=css(gtk_window_new(0),"zminy");
    gtk_window_set_title(window,appName);
    W sample=gtk_widget_create_pango_layout(window,"");
    auto supported=[&](const string&symbol){
        pango_layout_set_text(sample,symbol.c_str(),-1);
        return pango_layout_get_unknown_glyphs_count(sample)==0;
    };
    for(const auto &[code,u]:currencies){
        if(supported(u.symbol))continue;
        auto alt=fallbackSigns.find(code);
        localSigns[code]=(alt!=fallbackSigns.end()&&supported(alt->second))?alt->second:code;
    }
    g_object_unref(sample);
    auto screen=gdk_screen_get_default();
    int width=std::clamp(gdk_screen_get_width(screen)-64,970,1270);
    int height=std::clamp(gdk_screen_get_height(screen)-105,620,820);
    gtk_window_set_default_size(window,width,height);
    gtk_window_set_position(window,1);
    signal(window,"destroy",[](W,W){gtk_main_quit();});
    signal(window,"key-press-event",[](W,W e,W raw)->int{return static_cast<App*>(raw)->keyboard(e);},this);
    // Let scrollable children consume their own events before turning pages.
    constexpr int vertical=1,discrete=4;
    W scroll=gtk_event_controller_scroll_new(window,vertical|discrete);
    signal(scroll,"scroll",[](W,double,double dy,W raw){
        if(dy!=0)static_cast<App*>(raw)->wheel(dy<0?-1:1);
    },this);
    buildView();
    gtk_widget_show(window);
    g_timeout_add_seconds(45,+[](W raw)->int{
        auto app=static_cast<App*>(raw);Day now=today();
        if(now!=app->todaySeen){app->todaySeen=now;app->refresh();}
        return 1;
    },this);
    gtk_main();
    g_object_unref(scroll);
}

// Recreate translated widgets without resetting data, navigation or undo.
// The top-level window, its signals and the date timer stay in place.
inline void App::buildView(){
    if(root)gtk_widget_destroy(root);
    hover=-1000000;
    root=box(true);
    W main=root;
    gtk_container_add(window,main);
    auto header=pack(main,box(false,8,"header"));
    pack(header,icon("logo",37));
    pack(header,label(appName,"brand"));
    auto tabs=pack(header,margin(box(false,2,"tabs"),0,0,0,12));
    calendarTab=action(tabs,msg::calendar(),"","",msg::calendarHelp(),[this]{showPage(false);});
    annualTab=action(tabs,msg::analytics(),"","",msg::analyticsHelp(),[this]{showPage(true);});
    space(header);
    themeSlot=pack(header,box());
    showThemeButton();
    calendarActions=pack(header,box(false,8));
    undo=action(calendarActions,msg::undo(),"undo","undo",msg::undoHelp(),[this]{revert();});
    action(calendarActions,msg::schedule(),"rotate","",msg::scheduleHelp(),[this]{rotation();});
    exportButton=action(header,"","export","",msg::exportHelp(),[this]{exports();});
    action(header,"","settings","",msg::settingsHelp(),[this]{settings();});
    addButton=action(header,msg::newEntry(),"plus","primary",msg::newEntryHelp(),[this]{newEvent();});
    annualExport=action(header,msg::exportYear(),"export","primary",msg::yearExportHelp(),[this]{exports();});
    stack=pack(main,gtk_stack_new(),true);
    W body=margin(box(false,19),16,21,17,21);
    gtk_stack_add_named(stack,body,"calendar");
    W left=pack(body,box(true,12),true);
    W top=pack(left,box(false,7));
    W monthBtn=css(gtk_button_new(),"month");
    W title=box(false,9);
    monthLabel=pack(title,label(""));
    pack(title,icon("down",18));
    gtk_container_add(monthBtn,title);pack(top,tip(monthBtn,msg::goToMonth()));
    on(monthBtn,[this]{chooseMonth();});
    space(top);
    action(top,msg::today(),"","",msg::todayHelp(),[this]{selectDay(today());});
    action(top,"","prev","",msg::lastMonth(),[this]{selectDay(month(focus,-1));});
    action(top,"","next","",msg::nextMonth(),[this]{selectDay(month(focus,1));});
    canvas=pack(left,size(gtk_drawing_area_new(),592,386),true);
    gtk_widget_set_can_focus(canvas,1);
    gtk_widget_add_events(canvas,(1<<2)|(1<<8)|(1<<13));
    signal(canvas,"draw",[](W,W cr,W raw)->int{
        auto &app=*static_cast<App*>(raw);
        Painter p(cr);drawMonth(p,app.grid(),app.hover,app.state.data);return 1;
    },this);
    signal(canvas,"motion-notify-event",[](W,W e,W raw)->int{
        auto a=static_cast<App*>(raw);a->hoverDay(a->atMouse(e));return 0;
    },this);
    signal(canvas,"leave-notify-event",[](W,W,W raw)->int{
        static_cast<App*>(raw)->hoverDay(-1000000);return 0;
    },this);
    signal(canvas,"button-press-event",[](W w,W e,W raw)->int{
        auto a=static_cast<App*>(raw);int d=a->atMouse(e);
        unsigned mouse=0;gdk_event_get_button(e,&mouse);
        if(!validDay(d))return 0;
        gtk_widget_grab_focus(w);
        if(gdk_event_get_event_type(e)==5&&mouse==1){a->newEvent();return 1;}
        if(mouse==1||mouse==3)a->selectDay(d);
        if(mouse==3)a->newEvent(Bonus);
        return 1;
    },this);
    W legend=pack(left,margin(box(false,17),0,2,1,4));
    for(int i=0;i<4;i++){
        auto item=pack(legend,box(false,6));
        pack(item,icon(icons[i],16,ink[i]));
        pack(item,label(i<3?presetNames[i]:msg::bonus(),"subtle"));
    }
    space(legend);
    pack(legend,tip(label(msg::paidLegend(),"subtle"),msg::paidHelp()));
    W right=pack(body,size(box(true,12),322,-1));
    heroScroll=pack(right,size(gtk_scrolled_window_new(nullptr,nullptr),322,175));
    gtk_scrolled_window_set_policy(heroScroll,2,1);
    gtk_scrolled_window_set_overlay_scrolling(heroScroll,0);
    hero=size(gtk_drawing_area_new(),296,175);gtk_container_add(heroScroll,hero);
    signal(hero,"draw",[](W w,W cr,W raw)->int{
        auto a=static_cast<App*>(raw);
        Painter p(cr);drawSummary(p,gtk_widget_get_allocated_width(w),gtk_widget_get_allocated_height(w),a->focus,a->monthSummary,a->state.settings.currency);return 1;
    },this);
    paid=pack(right,box(false,5));
    payLabel=pack(paid,elide(label("","subtle")),true);
    payAction=action(paid,msg::markPaid(),"","link",msg::monthPaidHelp(),[this]{markMonth();});
    W panel=pack(right,box(true,0,"panel"),true);
    W inner=pack(panel,margin(box(true,7),11,15,11,15),true);
    W dateTop=pack(inner,box(false,4));
    W titleDay=pack(dateTop,box(true,2),true);
    dayLabel=pack(titleDay,label("","section"));
    daySub=pack(titleDay,elide(label("","subtle")));
    dayLeft=css(action(dateTop,"","prev","flatbtn",msg::lastDay(),[this]{selectDay(focus-1);}),"tiny");
    dayRight=css(action(dateTop,"","next","flatbtn",msg::nextDay(),[this]{selectDay(focus+1);}),"tiny");
    W scroll=pack(inner,gtk_scrolled_window_new(nullptr,nullptr),true);
    gtk_scrolled_window_set_policy(scroll,2,1);
    gtk_scrolled_window_set_min_content_height(scroll,74);
    rows=box(true,6);
    gtk_container_add(scroll,rows);
    pack(inner,rule());
    W quickTitle=pack(inner,box(false,5));
    pack(quickTitle,label(msg::quickShift(),"subtitle"));
    space(quickTitle);
    auto rateView=button(msg::rate(),"", "flatbtn");
    css(rateView,"tiny");
    gtk_widget_set_name(rateView,"rate");
    on(rateView,[this]{settings();});pack(quickTitle,rateView);
    gtk_widget_set_tooltip_text(rateView,msg::rateHelp());
    rateWidget=rateView;
    W shortcuts=pack(inner,even(6));
    for(int i=0;i<3;i++){
        quick[i]=pack(shortcuts,css(css(gtk_button_new(),"tag"+to_string(i)),"quick"),true);
        auto contents=box(false,6);gtk_widget_set_halign(contents,3);
        quickIcon[i]=pack(contents,icon(icons[i],16,ink[i]));
        quickText[i]=pack(contents,label(""));
        gtk_container_add(quick[i],contents);
        on(quick[i],[this,i]{quickEntry(i);});
    }
    auto leaveRow=pack(inner,even(6));
    for(auto k:leaveKinds){
        const int i=k-SickLeave,style=5+i;
        auto b=button(kindNames[k],icons[style],"tag"+to_string(style),"",ink[style],17);
        leaveButtons[i]=pack(leaveRow,css(css(b,"quick"),"leave"),true);
        on(b,[this,k]{quickLeave(k);});
    }
    auto bonusBtn=pack(inner,button(msg::addBonus(),"bonus","soft",msg::bonusHelp(),ink[3],17));
    on(bonusBtn,[this]{newEvent(Bonus);});
    annualPage();
    gtk_widget_show_all(main);
    showPage(showingYear);
}


inline void App::refresh(){
    if(showingYear)updateYear();
    text(monthLabel,monName(focus));
    auto t=monthly(state.data,focus),u=totals(state.data,focus,focus+1);
    monthSummary=t;
    size(hero,296,std::max(175,96+26*int(t.groups.size())));
    gtk_widget_queue_draw(canvas);gtk_widget_queue_draw(hero);
    visible(undo,canUndo);
    bool fully=t.count&&t.paidCount==t.count;
    string summary=fully?msg::paidAmount()+t.amounts():msg::dueAmount()+t.amounts(true);
    string details;
    for(const auto &[code,line]:t.groups){
        if(!details.empty())details+="\n";
        details+=code+msg::paidPart()+amount(line.paid,code)+msg::duePart()+amount(line.total()-line.paid,code);
    }
    if(t.otMins)details+="\n"+t.overtimeDetails();
    if(!t.leaveDetails().empty())details+="\n"+t.leaveDetails();
    if(!t.count)summary=msg::noEarnings();
    else if(t.mixed())summary=msg::paidAmount()+to_string(t.paidCount)+msg::of()+to_string(t.count);
    text(payLabel,summary);tip(payLabel,details.empty()?summary:details);tip(hero,details.empty()?summary:details);
    css(payLabel,"positive",t.count&&t.paidCount==t.count);
    gtk_widget_set_sensitive(payAction,t.count>0);
    gtk_button_set_label(payAction,t.mixed()?msg::payments():fully?msg::markUnpaid():msg::markPaid());
    tip(payAction,t.mixed()?msg::paymentsHelp():msg::monthPaidHelp());
    text(dayLabel,dateName(focus));
    text(daySub,week[weekday(focus)]+(u.count?"  ·  "+hours(u.mins)+"  ·  "+u.amounts():focus==today()?msg::todayPart():""));
    tip(daySub,u.count?hours(u.mins)+"  ·  "+u.amounts():msg::selectedDay());
    gtk_button_set_label(rateWidget,(amount(state.settings.rate,state.settings.currency,true)+msg::perHour()).c_str());
    for(int i=0;i<3;i++){
        auto e=preset(focus,i,state.settings);
        const bool precise=e.start%60||e.finish%60;
        visible(quickIcon[i],!precise);
        css(quick[i],"with-minutes",precise);
        text(quickText[i],e.times(!precise));
        tip(quick[i],presetNames[i]+"  ·  "+e.times()+"  ·  "+factor(e.mult)+"\n"+hours(e.mins())+"  ·  "+amount(e.pay(),e.currency)+msg::keyHint()+to_string(i+1));
    }
    for(auto k:leaveKinds){
        auto e=paidLeave(focus,k,state.settings);
        auto how=e.flat?string(msg::fixedDaily()):hours(leaveMinutes)+" × "+amount(e.rate,e.currency,true)+" "+factor(e.mult);
        tip(leaveButtons[k-SickLeave],kindNames[k]+"  ·  "+amount(e.pay(),e.currency,true)+"\n"+how);
    }
    clearBox(rows);
    if(!u.count){
        auto empty=pack(rows,box(true,5),true);
        gtk_widget_set_valign(empty,3);
        pack(empty,icon("empty",26,"#8294ba"));
        pack(empty,label(msg::noEntries(),"empty",.5));
    }
    for(const auto&e:state.data)if(e.day==focus){
        W btn=css(gtk_button_new(),"dayrow");pack(rows,btn);
        auto row=box(false,9);
        gtk_container_add(btn,row);
        auto style=e.style();
        W symbol=pack(row,css(css(box(),"tag"),"tag"+to_string(style)));
        gtk_widget_set_valign(symbol,3);pack(symbol,icon(icons[style],17,ink[style]));
        auto cols=pack(row,box(true,3),true);
        auto top=pack(cols,box(false,4));
        string title=e.kind==Work?e.times()+e.dayMark():kindNames[e.kind];
        pack(top,elide(label(title,"subtitle")),true);
        pack(top,label(amount(e.pay(),e.currency),e.kind==Deduction?"danger":"positive"));
        string desc;
        if(e.kind==Work)desc=hours(e.mins())+(e.overtime?"":" · "+factor(e.mult))+" · ";
        if(isLeave(e.kind))desc=string(msg::leaveOne())+" · "+(e.flat?string(msg::fixedDaily()):factor(e.mult))+" · ";
        desc+=e.paid?msg::paid():msg::unpaid();
        pack(cols,elide(label(desc,"subtle")));
        if(e.overtime){
            auto extras=pack(cols,box(false,4));
            string duration=e.overtime>59&&e.overtime%60?to_string(e.overtime/60)+":"+two(e.overtime%60):hours(e.overtime);
            pack(extras,elide(label(string(msg::overtime())+" "+duration+" "+factor(e.otMult),"ot-detail")),true);
            pack(extras,label(amount(e.overtimePay(),e.currency),"ot-detail",1));
        }
        if(!e.note.empty())pack(cols,elide(label(e.note,"subtle")));
        pack(row,icon("pen",15,"#6b7b99"));
        auto detail=title;
        if(isLeave(e.kind))detail+="  ·  "+(e.flat?string(msg::fixedDaily()):hours(leaveMinutes)+" × "+amount(e.rate,e.currency,true)+" "+factor(e.mult))+
            "  ·  "+amount(e.pay(),e.currency,true);
        if(e.kind==Work){
            detail=clock(e.start)+"–"+clock(e.finish)+(e.finish<e.start?" +1":"")+" · "+
                   amount(e.rate,e.currency,true)+msg::rateSuffix()+factor(e.mult);
            if(e.overtime)detail+="  ·  "+amount(e.regularPay(),e.currency,true)+"\n"+e.overtimeText();
        }
        tip(btn,msg::editHelp()+detail+(e.note.empty()?"":"\n"+e.note));
        on(btn,[this,e]{edit(e);});
    }
    gtk_widget_show_all(rows);
}
inline void App::chooseMonth(){
    Dialog dialog(window,msg::goToMonth(),msg::go(),345);
    auto selected=date(focus);
    auto line=pack(dialog.body,box(false,10));
    auto m=combo(vector<string>(months.begin(),months.end()),selected.m-1);
    auto y=field(to_string(selected.y),5,4);
    pack(line,column(msg::month(),m),true);pack(line,column(msg::year(),y));
    dialog.show();
    while(dialog.run()==-5){
        int year=natural(readText(y));
        if(year<1900||year>2200){notice(dialog.win,msg::yearRange());continue;}
        int mon=gtk_combo_box_get_active(m)+1;
        selectDay(std::min(day(year,mon,selected.d),day(year,mon+1,1)-1));
        return;
    }
}
inline void App::markMonth(){
    auto t=monthly(state.data,focus);if(!t.count)return;
    auto change=[&](const string&code,bool yes,W parent){
        State next=state;
        for(auto&e:next.data)if(first(e.day)==first(focus)&&e.currency==code)e.paid=yes;
        return commit(std::move(next),focus,true,parent);
    };
    if(t.mixed()){
        Dialog dlg(window,msg::payments(),msg::mark(),396);
        pack(dlg.body,label(monName(focus),"subtitle"));
        vector<string> names,codes;
        for(auto &[code,line]:t.groups){names.push_back(code+"    ·    "+labeledAmount(line.total(),code));codes.push_back(code);}
        auto pick=pack(dlg.body,combo(names,0));
        auto detail=pack(dlg.body,label("","sum"));
        auto info=pack(dlg.body,label("","subtle"));
        auto update=[&]{
            auto&x=t.groups.at(codes.at(gtk_combo_box_get_active(pick)));
            text(detail,msg::paidAmount()+amount(x.paid,x.currency,true)+msg::dueLine()+amount(x.total()-x.paid,x.currency,true));
            text(info,msg::onlyCurrency()+x.currency+".");
            gtk_button_set_label(dlg.ok,x.count==x.paidCount?msg::markUnpaid():msg::markPaid());
        };
        on(pick,update,"changed");update();dlg.show();
        if(dlg.run()==-5){
            auto&x=t.groups.at(codes.at(gtk_combo_box_get_active(pick)));
            change(x.currency,x.count!=x.paidCount,dlg.win);
        }
        return;
    }
    bool paidNow=t.paidCount<t.count;
    string message=monName(focus)+"\n";
    message+=paidNow?msg::payAll()+t.amounts(true):msg::clearAll();
    if(confirm(window,message,paidNow?msg::mark():msg::clearPaid()))change(t.single().currency,paidNow,window);
}
} // namespace z
