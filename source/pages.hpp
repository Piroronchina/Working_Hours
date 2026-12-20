#pragma once
#include "app.hpp"
namespace z {
inline void App::showThemeButton(){
    clearBox(themeSlot);
    auto switcher=button("",darkMode?"sun":"moon","toggle-theme",
            darkMode?msg::useLight():msg::useDark(),
            darkMode?"#fcd493":"#42588b",20);
    pack(themeSlot,switcher);
    on(switcher,[this]{changeTheme(!darkMode,window);});
    gtk_widget_show_all(themeSlot);
}
inline bool App::changeTheme(bool dark,W parent){
    if(darkMode==dark)return true;
    try{store.setDarkTheme(dark);}
    catch(const std::exception&e){notice(parent,msg::themeError()+string(e.what()));return false;}
    applyTheme(dark);
    showThemeButton();
    gtk_widget_queue_draw(window);
    return true;
}
inline void App::showPage(bool analytics){
    if(analytics&&!showingYear){reportYear=date(focus).y;filter.clear();}
    showingYear=analytics;
    for(W w:{calendarActions,addButton,exportButton})visible(w,!analytics);
    visible(annualExport,analytics);
    css(annualTab,"selected",analytics);
    css(calendarTab,"selected",!analytics);
    gtk_stack_set_visible_child_name(stack,analytics?"year":"calendar");
    if(analytics){hotRow=-1;updateYear();}else refresh();
    gtk_widget_grab_focus(analytics?yearlyCanvas:canvas);
}
inline void App::jumpYear(int year){
    if(year<1900||year>2200)return;
    reportYear=year;hotRow=-1;filter.clear();updateYear();
    gtk_widget_grab_focus(yearlyCanvas);
}
inline void App::chooseYear(){
    Dialog dialog(window,msg::chooseYear(),msg::go(),345);
    W year=field(to_string(reportYear),6,4);
    pack(dialog.body,column(msg::year(),year));
    std::set<int> years;
    for(const auto&e:state.data)years.insert(date(e.day).y);
    if(!years.empty()){
        pack(dialog.body,label(msg::yearsWithData(),"subtle"));
        vector<string> names={msg::pickYear()};
        for(auto y:years)names.push_back(to_string(y));
        auto list=pack(dialog.body,combo(names,0));
        on(list,[list,year,names]{
            int i=gtk_combo_box_get_active(list);
            if(i>0)gtk_entry_set_text(year,names.at(i).c_str());
        },"changed");
    }
    auto update=[&]{int n=natural(readText(year));dialog.enabled(n>=1900&&n<=2200);};
    on(year,update,"changed");update();dialog.show();
    gtk_widget_grab_focus(year);gtk_editable_select_region(year,0,-1);
    if(dialog.run()==-5)jumpYear(natural(readText(year)));
}
inline void App::openMonth(int index){
    if(index<0||index>=int(lines.size()))return;
    index=lines[index].month;
    if(index>=0&&index<12){
        focus=day(reportYear,index+1,1);
        hover=-1000000;showPage(false);
    }
}
inline void App::navigateReport(int delta){
    int n=int(lines.size())-std::max(1,int(report.total.groups.size()));
    int next=hotRow<0?(delta>0?0:n-1):(hotRow+delta+n)%n;
    auto grid=layout();
    gtk_adjustment_clamp_page(gtk_scrolled_window_get_vadjustment(yearScroll),grid.top(next+1),grid.top(next+2));
    highlightMonth(next);
}
inline void App::highlightMonth(int index){
    if(index>=int(lines.size())||index<0||lines[index].month==12)index=-1;
    if(hotRow==index)return;
    hotRow=index;
    if(auto native=gtk_widget_get_window(yearlyCanvas)){
        W cursor=index>=0?gdk_cursor_new_from_name(gtk_widget_get_display(yearlyCanvas),"pointer"):nullptr;
        gdk_window_set_cursor(native,cursor);if(cursor)g_object_unref(cursor);
    }
    if(index>=0){
        const auto&t=lines[index].data;
        string extra=t.otMins?"   ·   "+string(msg::overtime())+"  "+hours(t.otMins)+"  ·  "+amount(t.otPay,t.currency,true):"";
        text(reportHint,months[lines[index].month]+" "+to_string(reportYear)+(t.count?
            "   ·   "+t.currency+extra+msg::dueHover()+amount(t.total()-t.paid,t.currency,true):msg::noData())+msg::openMonth());
    }else{
        text(reportHint,report.total.count?msg::openMonthHint():
            msg::emptyYear());
    }
    gtk_widget_queue_draw(yearlyCanvas);
}
inline void App::setChart(bool byTime){
    compareHours=byTime;
    css(chartPay,"selected",!byTime);
    css(chartHours,"selected",byTime);
    text(scaleLabel,report.total.mixed()&&!byTime?msg::currencyScale():msg::includesPlanned());
    gtk_widget_queue_draw(yearlyCanvas);
}
inline void App::updateYear(bool keepPicker){
    auto all=annual(state.data,reportYear);
    if(!all.total.groups.count(filter))filter.clear();
    report=filter.empty()?all:annual(state.data,reportYear,filter);
    lines=reportLines(report,"",state.settings.currency);
    // Keep the combo alive until GTK has finished its selection signal.
    if(!keepPicker)clearBox(filterSlot);
    if(!keepPicker&&all.total.mixed()){
        vector<string> names={msg::allCurrencies()},codes={""};
        int selected=0;
        for(const auto &[code,t]:all.total.groups){
            if(filter==code)selected=int(codes.size());
            names.push_back(caption(code));codes.push_back(code);
        }
        auto select=pack(filterSlot,combo(names,selected));
        on(select,[this,select,codes]{
            int i=gtk_combo_box_get_active(select);
            if(i<0||codes.at(i)==filter)return;
            filter=codes[i];hotRow=-1;updateYear(true);
            gtk_widget_grab_focus(yearlyCanvas);
        },"changed");
        gtk_widget_show_all(filterSlot);
    }
    const int summaryHeight=std::max(report.total.otMins?102:82,31+int(report.total.groups.size())*23);
    gtk_widget_set_tooltip_text(yearHero,report.total.otMins?report.total.overtimeDetails().c_str():nullptr);
    size(summaryScroll,-1,std::min(123,summaryHeight));
    size(yearHero,-1,summaryHeight);
    size(yearlyCanvas,891,std::max(350,22*(int(lines.size())+1)));
    if(hotRow<0){
        gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(summaryScroll),0);
        gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(yearScroll),0);
    }
    text(yearLabel,to_string(reportYear)+msg::yearSuffix());
    gtk_widget_set_sensitive(yearPrev,reportYear>1900);
    gtk_widget_set_sensitive(yearNext,reportYear<2200);
    int prior=hotRow;hotRow=-2;
    highlightMonth(prior);
    gtk_widget_queue_draw(yearHero);
    setChart(compareHours);
}
inline void App::annualPage(){
    W body=margin(box(true,12),16,21,17,21);
    gtk_stack_add_named(stack,body,"year");
    auto top=pack(body,box(false,8));
    auto choose=css(gtk_button_new(),"month");
    auto title=box(false,8);
    yearLabel=pack(title,label(""));
    pack(title,icon("down",18));
    gtk_container_add(choose,title);pack(top,tip(choose,msg::yearHelp()));
    on(choose,[this]{chooseYear();});
    yearPrev=action(top,"","prev","",msg::prevYear(),[this]{jumpYear(reportYear-1);});
    yearNext=action(top,"","next","",msg::nextYear(),[this]{jumpYear(reportYear+1);});
    action(top,msg::thisYear(),"","",msg::thisYearHelp(),[this]{jumpYear(date(today()).y);});
    filterSlot=pack(top,box());
    space(top);
    pack(top,label(msg::chart(),"subtle"));
    auto toggle=pack(top,css(box(false,2,"tabs"),"chart-choices"));
    chartPay=action(toggle,msg::earnings(),"","",msg::comparePay(),[this]{setChart(false);});
    chartHours=action(toggle,msg::hours(),"","",msg::compareHours(),[this]{setChart(true);});
    summaryScroll=pack(body,size(gtk_scrolled_window_new(nullptr,nullptr),-1,82));
    gtk_scrolled_window_set_policy(summaryScroll,2,1);
    gtk_scrolled_window_set_overlay_scrolling(summaryScroll,0);
    yearHero=size(gtk_drawing_area_new(),-1,82);
    gtk_container_add(summaryScroll,yearHero);
    yearScroll=pack(body,gtk_scrolled_window_new(nullptr,nullptr),true);
    gtk_scrolled_window_set_policy(yearScroll,2,1);
    gtk_scrolled_window_set_overlay_scrolling(yearScroll,0);
    gtk_scrolled_window_set_min_content_height(yearScroll,320);
    yearlyCanvas=size(gtk_drawing_area_new(),891,350);
    gtk_container_add(yearScroll,yearlyCanvas);
    gtk_widget_set_can_focus(yearlyCanvas,1);
    gtk_widget_add_events(yearlyCanvas,(1<<2)|(1<<8)|(1<<13));
    signal(yearHero,"draw",[](W w,W cr,W raw)->int{
        auto app=static_cast<App*>(raw);
        Painter p(cr);drawYearSummary(p,gtk_widget_get_allocated_width(w),gtk_widget_get_allocated_height(w),app->report.total,app->state.settings.currency);
        return 1;
    },this);
    signal(yearlyCanvas,"draw",[](W,W cr,W raw)->int{
        auto app=static_cast<App*>(raw);
        Painter p(cr);drawAnnual(p,app->layout(),app->lines,app->compareHours,app->hotRow);return 1;
    },this);
    signal(yearlyCanvas,"motion-notify-event",[](W,W e,W raw)->int{
        auto app=static_cast<App*>(raw);
        double x=0,y=0;gdk_event_get_coords(e,&x,&y);
        app->highlightMonth(app->layout().hit(y));return 0;
    },this);
    signal(yearlyCanvas,"leave-notify-event",[](W,W,W raw)->int{
        static_cast<App*>(raw)->highlightMonth(-1);return 0;
    },this);
    signal(yearlyCanvas,"button-press-event",[](W,W e,W raw)->int{
        auto app=static_cast<App*>(raw);
        double x=0,y=0;unsigned btn=0;
        gdk_event_get_coords(e,&x,&y);gdk_event_get_button(e,&btn);
        if(btn==1)app->openMonth(app->layout().hit(y));
        return 1;
    },this);
    auto footer=pack(body,pad(box(false,10),4,0));
    reportHint=pack(footer,elide(label("","helper")),true);
    scaleLabel=pack(footer,label(msg::includesPlanned(),"helper"));
}
} // namespace z
