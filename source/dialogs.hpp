#pragma once
#include "app.hpp"
namespace z {
inline string folded(const string&s){
    char *raw=g_utf8_casefold(s.c_str(),-1);
    string result(raw);g_free(raw);return result;
}
inline string pickCurrency(W parent,const string&current){
    Dialog popup(parent,msg::pickCurrency(),msg::select(),460,10);
    auto query=pack(popup.body,field("",14,80));
    gtk_entry_set_placeholder_text(query,msg::currencySearch());
    auto scroll=pack(popup.body,gtk_scrolled_window_new(nullptr,nullptr));
    gtk_scrolled_window_set_policy(scroll,2,1);
    gtk_scrolled_window_set_overlay_scrolling(scroll,0);
    gtk_scrolled_window_set_min_content_height(scroll,320);
    auto list=box(true,3);gtk_container_add(scroll,list);
    auto status=pack(popup.body,label("","subtle"));
    vector<string> order;
    std::set<string> added;
    auto append=[&](const string&c){if(added.insert(c).second)order.push_back(c);};
    append(current);
    for(auto c:{"PLN","EUR","UAH","USD","GBP","CZK","CHF","CAD","JPY"})append(c);
    for(const auto &[c,u]:currencies)append(c);
    string choice;
    auto rebuild=[&]{
        clearBox(list);
        string filter=folded(readText(query));
        vector<string> matches;
        for(const string&c:order){
            const auto&u=unit(c);
            string search=c+" "+u.symbol+" "+u.ukName+" "+u.enName;
            if(auto alt=fallbackSigns.find(c);alt!=fallbackSigns.end())search+=" "+alt->second;
            if(folded(search).find(filter)==string::npos)continue;
            if(folded(c)==filter)matches.insert(matches.begin(),c);
            else matches.push_back(c);
        }
        choice=matches.empty()?"":matches.front();
        popup.enabled(!matches.empty());
        for(const auto&c:matches){
            auto b=pack(list,css(gtk_button_new(),"currency-row"));
            auto row=box(false,12);gtk_container_add(b,row);
            auto badge=size(label(sign(c),"currency-symbol",.5),61,29);pack(row,badge);
            pack(row,size(label(c,"subtitle"),40,-1));
            pack(row,elide(label(unit(c).name(),"subtle")),true);
            if(c==current)pack(row,label("✓","positive"));
            tip(b,unit(c).name());
            on(b,[&,c]{choice=c;gtk_dialog_response(popup.win,-5);});
        }
        if(matches.empty())pack(list,pad(label(msg::noMatch(),"subtle",.5),10,20));
        text(status,matches.empty()?msg::tryAgain():"Enter  ·  "+caption(choice)+msg::found()+to_string(matches.size()));
        gtk_widget_show_all(list);
        gtk_adjustment_set_value(gtk_scrolled_window_get_vadjustment(scroll),0);
    };
    on(query,rebuild,"changed");rebuild();popup.show();gtk_widget_grab_focus(query);
    return popup.run()==-5&&!choice.empty()?choice:current;
}
inline W currencyButton(const string&c,bool locked=false){
    auto btn=size(button(caption(c),"","link"),106,40);
    tip(btn,locked?msg::fixedCurrency():unit(c).name()+msg::changeHint());
    if(locked){gtk_widget_set_sensitive(btn,0);css(btn,"locked");}
    return btn;
}
// Preserve the entered numeric value, never convert or silently round it.
inline void changeCurrencyField(W input,const string&oldCode,const string&newCode){
    auto raw=readText(input);auto val=parseMoney(raw,oldCode);
    if(val<0)return;
    Money a=unit(oldCode).scale(),b=unit(newCode).scale();
    if((val*b)%a==0 && val*b/a<=maxAmount)gtk_entry_set_text(input,editable(val*b/a,newCode).c_str());
}
inline void App::edit(Event original){
    const bool modifying=original.id!=0;
    const auto&defaults=state.settings;
    int selected=original.kind==Work?original.slot:0;
    bool clickedPreset=false;
    Dialog dlg(window,modifying?msg::editEntry():msg::newEntry(),modifying?msg::save():msg::add(),468,9);
    W body=dlg.body;
    auto header=pack(body,box(false,9));
    string code=original.currency;
    auto kind=combo({msg::workShift(),msg::bonus(),msg::deduction()},original.kind);
    auto when=tip(field(dmy(original.day),10,10),msg::dateTip());
    pack(header,column(msg::entryType(),kind),true);pack(header,column(msg::date(),when),true);
    auto currency=currencyButton(code,modifying);
    pack(header,column(msg::currency(),currency));
    W work=pack(body,box(true,9));
    auto choices=pack(work,even(6));
    auto times=pack(work,even());
    auto from=field(clock(original.kind==Work?original.start:defaults.starts[0]));
    auto to=field(clock(original.kind==Work?original.finish:defaults.ends[0]));
    auto pause=field(to_string(original.rest),4,4);
    pack(times,column(msg::start(),from),true);
    auto endColumn=pack(times,box(true,5),true);
    auto endLabel=pack(endColumn,label(msg::end(),"input-label"));
    pack(endColumn,to);
    pack(times,column(msg::breakMinutes(),pause),true);
    tip(pause,msg::breakHelp());
    W rates=pack(work,even());
    auto rate=field(editable(original.rate,code),8,16);
    auto multiplier=multCombo(original.mult);
    pack(rates,column(msg::hourlyRate(),rate),true);
    pack(rates,column(msg::shiftMultiplier(),multiplier),true);
    bool withOvertime=original.overtime>0;
    auto addExtra=pack(work,button(msg::addOvertime(),"plus","link",msg::overtimeHint(),ink[1],16));
    auto extraPane=pack(work,box(true,5));
    auto extraHeader=pack(extraPane,box(false,8));
    pack(extraHeader,label(msg::overtime(),"subtitle"));
    auto extraTimes=pack(extraHeader,label("","input-label"),true);
    auto extraAmount=pack(extraHeader,label("","positive",1));
    auto extraRow=pack(extraPane,box(false,7));
    auto otHours=pack(extraRow,tip(size(field(to_string(withOvertime?original.overtime/60:2),2,2),52,-1),msg::overtimeHours()));
    pack(extraRow,label(trim(msg::hourUnit()),"input-label"));
    auto otMinutes=pack(extraRow,tip(size(field(two(original.overtime%60),2,2),52,-1),msg::overtimeMinutes()));
    pack(extraRow,label(trim(msg::minuteUnit()),"input-label"));
    auto otFactor=pack(extraRow,tip(multCombo(original.otMult),msg::overtimeMultiplier()),true);
    auto removeExtra=pack(extraRow,button(msg::removeOvertime(),"","remove",msg::removeOvertimeHint()));
    auto flat=field(original.flat?editable(original.flat,code):"",10,16);
    gtk_entry_set_placeholder_text(flat,editable(0,code).c_str());
    auto flatBox=pack(body,column(msg::amount(),flat));
    W note=field(original.note,15,300);
    gtk_entry_set_placeholder_text(note,msg::optional());
    pack(body,column(msg::note(),note));
    W status=pack(body,box(false,10));
    auto done=pack(status,checkBox(msg::paid(),original.paid));
    space(status);
    if(modifying){
        action(status,msg::remove(),"","remove",msg::removeHelp(),[&]{gtk_dialog_response(dlg.win,10);});
    }
    auto output=pack(body,box(true,5));
    auto sum=pack(output,label("","sum"));
    W info=pack(output,label("","subtle"));
    auto get=[&]{
        Event event=original;
        event.currency=code;
        event.day=parseDate(readText(when));event.kind=Kind(gtk_combo_box_get_active(kind));
        event.paid=gtk_toggle_button_get_active(done);
        event.note=readText(note);
        event.overtime=0;event.otMult=15;
        if(event.kind==Work){
            event.start=parseClock(readText(from));event.finish=parseClock(readText(to));
            const bool unchanged=modifying&&original.kind==Work&&!clickedPreset&&
                original.start==event.start&&original.finish==event.finish;
            if(!unchanged)event.slot=defaults.matchingSlot(event.start,event.finish,selected);
            event.rest=readText(pause).empty()?0:natural(readText(pause));
            event.rate=parseMoney(readText(rate),code);event.mult=10+gtk_combo_box_get_active(multiplier);
            if(withOvertime){
                int h=readText(otHours).empty()?0:natural(readText(otHours));
                int m=readText(otMinutes).empty()?0:natural(readText(otMinutes));
                event.overtime=(h<0||h>23||m<0||m>59||h+m==0)?-1:h*60+m;
                event.otMult=10+gtk_combo_box_get_active(otFactor);
            }
            event.flat=0;
        }else{
            event.slot=-1;
            event.flat=parseMoney(readText(flat),code);
            if(!modifying)event.rate=std::max<Money>(1,parseMoney(readText(rate),code));
            event.start=event.finish=event.rest=0;
        }
        return event;
    };
    auto update=[&]{
        auto e=get();
        bool isWork=e.kind==Work;
        visible(work,isWork);visible(flatBox,!isWork);
        visible(addExtra,!withOvertime);visible(extraPane,withOvertime);
        text(endLabel,withOvertime?msg::regularEnd():msg::end());
        css(otHours,"preset-error",e.overtime<0);
        css(otMinutes,"preset-error",e.overtime<0);
        bool showExtra=e.overtime>0&&e.error().empty();
        text(extraTimes,showExtra?e.overtimeTimes():"");
        text(extraAmount,showExtra?"+"+amount(e.overtimePay(),code,true):"");
        auto error=check(state.data,e);
        dlg.enabled(error.empty());
        if(!isWork&&readText(flat).empty()&&validDay(e.day)){
            text(sum,kindNames[e.kind]+"    "+amount(0,code,true));
            text(info,msg::enterAmount()+code+msg::noTimeChange());
            css(info,"danger",false);
        }else if(!error.empty()){
            text(sum,msg::checkEntry());
            text(info,error);css(info,"danger");
        }else{
            css(info,"danger",false);
            if(isWork&&e.overtime){
                text(sum,e.times()+e.dayMark()+"   ·   "+hours(e.mins())+"    =    "+amount(e.pay(),code,true));
                text(info,msg::regularPay()+string("  ")+amount(e.regularPay(),code,true)+"   +   "+
                     msg::overtime()+"  "+amount(e.overtimePay(),code,true));
            }else if(isWork){
                text(sum,hours(e.mins())+"   ·   "+factor(e.mult)+"    =    "+amount(e.pay(),code,true));
                text(info,e.overnight()?msg::until()+clock(e.endTime())+msg::atDate()+dateName(e.endDay())+msg::creditedOn()+dateName(e.day)+"."
                         :msg::breakNote());
            }else{
                text(sum,kindNames[e.kind]+"    "+(e.kind==Bonus?"+":"")+amount(e.pay(),code,true));
                text(info,msg::unchangedHours());
            }
        }
    };
    bool direct=false;
    if(!modifying)on(currency,[&]{
        auto next=pickCurrency(dlg.win,code);
        if(next==code)return;
        auto before=code;code=next;
        changeCurrencyField(rate,before,code);changeCurrencyField(flat,before,code);
        gtk_button_set_label(currency,caption(code).c_str());tip(currency,unit(code).name());
        gtk_entry_set_placeholder_text(flat,editable(0,code).c_str());update();
        W input=gtk_combo_box_get_active(kind)==0?rate:flat;
        gtk_widget_grab_focus(input);gtk_editable_select_region(input,0,-1);
    });
    for(int i=0;i<3;i++){
        auto e=preset(focus,i,defaults);
        bool precise=e.start%60||e.finish%60;
        auto b=pack(choices,css(button(e.times(!precise),icons[i],"tag"+to_string(i),presetNames[i],ink[i],16),"quick"),true);
        if(precise)css(b,"with-minutes");
        on(b,[&,i]{
            direct=true;selected=i;clickedPreset=true;
            gtk_entry_set_text(from,clock(defaults.starts[i]).c_str());
            gtk_entry_set_text(to,clock(defaults.ends[i]).c_str());
            gtk_combo_box_set_active(multiplier,defaults.mult[i]-10);
            direct=false;update();
        });
    }
    for(auto w:{from,to})on(w,[&]{
        if(!direct&&!modifying){
            int a=parseClock(readText(from)),b=parseClock(readText(to));
            int match=defaults.matchingSlot(a,b,selected);
            if(match>=0){selected=match;gtk_combo_box_set_active(multiplier,defaults.mult[match]-10);}
        }
        update();
    },"changed");
    for(auto w:{when,pause,rate,flat,multiplier,otHours,otMinutes,otFactor})on(w,update,"changed");
    on(addExtra,[&]{
        withOvertime=true;update();
        gtk_widget_grab_focus(otHours);gtk_editable_select_region(otHours,0,-1);
    });
    on(removeExtra,[&]{
        withOvertime=false;update();gtk_widget_grab_focus(addExtra);
    });
    on(kind,[&]{
        update();
        if(gtk_combo_box_get_active(kind)!=0)gtk_widget_grab_focus(flat);
        else gtk_widget_grab_focus(from);
    },"changed");
    gtk_widget_show_all(body);
    for(auto w:{work,flatBox,addExtra,extraPane})gtk_widget_set_no_show_all(w,1);
    update();dlg.show();
    auto entry=original.kind==Work?from:flat;
    gtk_widget_grab_focus(entry);gtk_editable_select_region(entry,0,-1);
    while(true){
        int response=dlg.run();
        if(response!=-5&&response!=10)return;
        auto event=get();
        auto next=state;
        if(response==10){
            if(!modifying||!confirm(dlg.win,msg::deleteEntry()+dmy(original.day)+msg::forAmount()+amount(original.pay(),code)+"?",msg::remove())) continue;
            next.data.erase(std::remove_if(next.data.begin(),next.data.end(),[&](const Event&a){return a.id==original.id;}),next.data.end());
            if(commit(std::move(next),focus,true,dlg.win))return;
        }else{
            if(!check(state.data,event).empty()){update();continue;}
            if(modifying){
                for(auto&entry:next.data)if(entry.id==event.id)entry=event;
            }else next.data.push_back(event);
            if(commit(std::move(next),event.day,true,dlg.win))return;
        }
    }
}
inline void App::settings(){
    Dialog dialog(window,msg::settings(),msg::save(),590,10);
    auto body=dialog.body;
    pack(body,label(msg::newOnly(),"subtle"));
    W row=pack(body,box(false,10));
    auto opts=state.settings;
    auto currency=currencyButton(opts.currency);
    auto rate=field(editable(opts.rate,opts.currency),8,16);
    auto rest=field(to_string(opts.rest),5,4);
    pack(row,column(msg::hourlyRate(),rate),true);
    pack(row,column(msg::currency(),currency),true);
    pack(row,column(msg::breakMinutes(),rest),true);
    tip(rest,msg::breakHelp());
    pack(body,rule());
    auto heading=pack(body,box(false,12));
    pack(heading,label(msg::presets(),"subtitle"),true);
    auto reset=pack(heading,button(msg::standardTimes(),"","link"));
    auto header=pack(body,box(false,10));
    pack(header,size(label(msg::presetLabel(),"input-label"),132,-1));
    pack(header,size(label(msg::start(),"input-label"),75,-1));
    pack(header,size(label(msg::end(),"input-label"),75,-1));
    pack(header,size(label(msg::coefficient(),"input-label"),98,-1));
    pack(header,label(msg::perShift(),"input-label",1),true);
    W start[3],finish[3],multiplier[3],result[3],duration[3];
    auto timeInput=[](int minutes){
        return tip(size(css(field(clock(minutes),5,5),"preset-time"),75,38),msg::timeHint());
    };
    for(int i=0;i<3;i++){
        auto line=pack(body,box(false,10));
        auto name=pack(line,size(box(false,6),132,-1));
        pack(name,icon(icons[i],18,ink[i]));
        pack(name,label(to_string(i+1)+" · "+presetNames[i],"subtitle"));
        start[i]=pack(line,timeInput(opts.starts[i]));
        finish[i]=pack(line,timeInput(opts.ends[i]));
        multiplier[i]=pack(line,size(multCombo(opts.mult[i]),98,-1));
        auto pay=pack(line,box(true,0),true);
        result[i]=pack(pay,label("","positive",1));
        duration[i]=pack(pay,label("","subtle",1));
    }
    auto info=pack(body,label("","subtle"));
    pack(body,label(msg::overnight(),"subtle"));
    pack(body,rule());
    W themeRow=pack(body,box(false,12));
    pack(themeRow,label(msg::theme(),"subtitle"),true);
    W theme=pack(themeRow,size(combo({msg::light(),msg::dark()},darkMode?1:0),162,-1));
    W languageRow=pack(body,box(false,12));
    pack(languageRow,label(msg::language(),"subtitle"),true);
    W languagePicker=pack(languageRow,size(combo({"Українська","English"},isEnglish()?1:0),162,-1));
    auto update=[&]{
        opts.rate=parseMoney(readText(rate),opts.currency);opts.rest=readText(rest).empty()?0:natural(readText(rest));
        string problem=opts.rate<=0?numberHint(opts.currency):"";
        bool badBreak=opts.rest<0;
        for(int i=0;i<3;i++){
            opts.starts[i]=parseClock(readText(start[i]));
            opts.ends[i]=parseClock(readText(finish[i]));
            opts.mult[i]=gtk_combo_box_get_active(multiplier[i])+10;
            auto e=preset(focus,i,opts);
            auto error=e.error();
            if(e.start>=0&&e.finish>=0&&e.duration()>0&&opts.rest>=e.duration())badBreak=true;
            if(!error.empty()&&problem.empty())problem=to_string(i+1)+" · "+presetNames[i]+" — "+error;
            css(start[i],"preset-error",e.start<0||e.start==e.finish);
            css(finish[i],"preset-error",e.finish<0||e.start==e.finish);
            text(result[i],error.empty()?amount(e.pay(),opts.currency,true):"—");
            text(duration[i],error.empty()?hours(e.mins())+(e.overnight()?"  ·  +1":""):"");
        }
        css(rate,"preset-error",opts.rate<=0);
        css(rest,"preset-error",badBreak);
        dialog.enabled(problem.empty());css(info,"danger",!problem.empty());
        text(info,problem.empty()?msg::presetHelp():problem);
    };
    on(currency,[&]{
        string next=pickCurrency(dialog.win,opts.currency);
        if(next==opts.currency)return;
        auto prior=opts.currency;opts.currency=next;
        changeCurrencyField(rate,prior,next);
        gtk_button_set_label(currency,caption(next).c_str());tip(currency,unit(next).name());
        update();gtk_widget_grab_focus(rate);gtk_editable_select_region(rate,0,-1);
    });
    for(auto w:{rate,rest})on(w,update,"changed");
    for(int i=0;i<3;i++)for(auto w:{start[i],finish[i],multiplier[i]})on(w,update,"changed");
    on(reset,[&]{
        for(int i=0;i<3;i++){
            gtk_entry_set_text(start[i],clock(defaultStarts[i]).c_str());
            gtk_entry_set_text(finish[i],clock(defaultEnds[i]).c_str());
        }
    });
    update();dialog.show();
    gtk_widget_grab_focus(rate);gtk_editable_select_region(rate,0,-1);
    while(dialog.run()==-5){
        if(!validSettings(opts))continue;
        if(!changeTheme(gtk_combo_box_get_active(theme)==1,dialog.win))continue;
        const auto &prior=state.settings;
        if(prior.currency!=opts.currency||prior.rate!=opts.rate||prior.mult!=opts.mult||prior.rest!=opts.rest||
           prior.starts!=opts.starts||prior.ends!=opts.ends){
            State next=state;next.settings=opts;
            if(!commit(std::move(next),focus,true,dialog.win))continue;
        }
        auto requested=gtk_combo_box_get_active(languagePicker)==1?Language::English:Language::Ukrainian;
        if(requested!=language){
            try{store.setLanguage(requested);}
            catch(const std::exception&e){notice(dialog.win,msg::languageError()+string(e.what()));continue;}
            language=requested;
            buildView();
        }
        return;
    }
}


inline void App::rotation(){
    Dialog dlg(window,msg::schedule(),msg::addShifts(),584,11);
    W body=dlg.body;
    auto span=pack(body,even(12));
    auto from=tip(field(dmy(first(focus)),10,10),msg::dateTip());
    auto to=tip(field(dmy(month(first(focus),1)-1),10,10),msg::dateTip());
    pack(span,column(msg::from(),from),true);
    pack(span,column(msg::through(),to),true);
    auto cycle=cycleForWeek(state.data,state.settings,focus);
    pack(body,rule());
    auto pattern=pack(body,box(false,12));
    pack(pattern,label(msg::shiftPattern(),"subtitle"));
    auto count=pack(pattern,size(combo({msg::threeShifts(),msg::twoShifts(),msg::oneShift()},3-cycle.length),155,-1));
    space(pattern);
    auto sequence=pack(pattern,label("","badge",.5));
    gtk_widget_set_valign(sequence,3);
    pack(body,label(msg::weeklyOrder(),"input-label"));
    auto weeks=pack(body,even(10));
    W choice[3],columns[3];
    vector<string> labels;
    for(int i=0;i<3;i++)labels.push_back(to_string(i+1)+"  ·  "+preset(focus,i,state.settings).times());
    for(int i=0;i<3;i++){
        Day begin=cycle.anchor+7*i;
        choice[i]=tip(combo(labels,cycle.slots[i]),msg::swapHint());
        columns[i]=pack(weeks,column(dmy(begin).substr(0,5)+" – "+dmy(begin+6).substr(0,5),choice[i]),true);
    }
    pack(body,label(msg::cycleHelp(),"subtle"));
    pack(body,rule());
    pack(body,label(msg::weekdays(),"input-label"));
    auto days=pack(body,even(6));
    W toggles[7];
    for(int i=0;i<7;i++){
        toggles[i]=pack(days,gtk_toggle_button_new_with_label(dow[i].c_str()),true);
        gtk_toggle_button_set_active(toggles[i],i<5);
    }
    auto preview=pack(body,label("","sum"));
    W skipped=pack(body,label("","subtle"));
    pack(body,label(msg::skipInfo(),"subtle"));
    Plan pending;
    bool syncing=false;
    auto update=[&]{
        syncing=true;
        string order;
        for(int i=0;i<3;i++){
            visible(columns[i],i<cycle.length);
            gtk_combo_box_set_active(choice[i],cycle.slots[i]);
            if(i<cycle.length)order+=(i?"  →  ":"")+to_string(cycle.slots[i]+1);
        }
        text(sequence,cycle.length==1?order+"  ·  "+msg::weekly():order+"  →  …");
        syncing=false;
        int mask=0;
        for(int i=0;i<7;i++)if(gtk_toggle_button_get_active(toggles[i]))mask|=1<<i;
        int a=parseDate(readText(from)),b=parseDate(readText(to));
        bool ok=validDay(a)&&validDay(b)&&b>=a&&b-a<366&&mask;
        dlg.enabled(false);
        if(!ok){
            pending={};
            text(preview,msg::checkSettings());
            text(skipped,mask?msg::maxPeriod():msg::chooseDay());
            return;
        }
        pending=schedule(state.data,state.settings,cycle,a,b,mask);
        Total t;for(auto&e:pending.add)t.add(e);
        text(preview,msg::newShifts()+to_string(t.count)+"   ·   "+hours(t.mins)+"   ·   "+amount(t.total(),state.settings.currency,true));
        text(skipped,msg::skipped()+to_string(pending.skipped));
        dlg.enabled(t.count>0);
    };
    for(auto w:{from,to})on(w,update,"changed");
    on(count,[&]{
        int n=gtk_combo_box_get_active(count);
        if(n<0)return;
        cycle.length=3-n;update();
    },"changed");
    for(int i=0;i<3;i++)on(choice[i],[&,i]{
        if(syncing||i>=cycle.length)return;
        int slot=gtk_combo_box_get_active(choice[i]);
        if(slot<0)return;
        cycle.choose(i,slot);
        update();
    },"changed");
    for(auto w:toggles)on(w,update,"toggled");
    dlg.show();update();
    while(dlg.run()==-5){
        if(pending.add.empty())continue;
        State next=state;
        next.settings.cycle=cycle;
        next.data.insert(next.data.end(),pending.add.begin(),pending.add.end());
        auto a=parseDate(readText(from)),b=parseDate(readText(to));
        if(commit(std::move(next),focus>=a&&focus<=b?focus:pending.add.front().day,true,dlg.win))return;
    }
}
inline void App::exports(){
    Dialog dialog(window,msg::exportData(),msg::chooseFile(),428,14);
    auto body=dialog.body;
    int year=showingYear?reportYear:date(focus).y;
    auto choice=pack(body,combo({msg::monthExport()+monName(focus),msg::annualExport()+to_string(year),msg::backup()},showingYear?1:0));
    auto line=pack(body,label("","subtle"));
    auto update=[&]{
        text(line,gtk_combo_box_get_active(choice)==0?
             msg::csvHint():
             gtk_combo_box_get_active(choice)==1?
             msg::annualHint()+to_string(year)+msg::allCurrenciesHint():
             msg::backupHint());
    };
    on(choice,update,"changed");update();
    pack(body,rule());
    pack(body,label(msg::localData(),"subtitle"));
    W path=pack(body,elide(label(store.path,"subtle"),10));tip(path,store.path);
    gtk_label_set_selectable(path,1);
    dialog.show();
    while(dialog.run()==-5){
        bool db=gtk_combo_box_get_active(choice)==2,yearly=gtk_combo_box_get_active(choice)==1;
        W chooser=gtk_file_chooser_dialog_new(msg::saveNew(),dialog.win,1,msg::cancel(),-6,msg::save(),-5,nullptr);
        css(chooser,"zsave");
        string filename=db?"WorkingHours-"+iso(today())+".sqlite3":"WorkingHours-"+(yearly?to_string(year):iso(focus).substr(0,7))+".csv";
        gtk_file_chooser_set_current_name(chooser,filename.c_str());
        gtk_window_set_position(chooser,3);
        gtk_window_set_default_size(chooser,820,540);
        gtk_widget_show(chooser);
        gtk_window_resize(chooser,820,540);
        string file;
        if(gtk_dialog_run(chooser)==-5){
            auto s=gtk_file_chooser_get_filename(chooser);
            if(s){file=s;g_free(s);}
        }
        gtk_widget_destroy(chooser);
        if(file.empty())continue;
        try{
            if(db)store.backup(file);
            else writeNew(file,yearly?annualCSV(annual(state.data,year),state.settings.currency):csv(state,focus));
            notice(dialog.win,msg::saved()+file,false);return;
        }catch(const std::exception&e){notice(dialog.win,e.what());}
    }
}
} // namespace z
