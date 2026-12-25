#include "store.hpp"
#include <cassert>
#include <iostream>
using namespace z;
// Exercise the actual on-disk schema written by versions 1.0 and 1.1.
// Forbid writes to existing rows during the migration and settings change.
void legacyCalendar(){
    char tmp[]="/tmp/zminy-legacy-XXXXXX";
    if(!mkdtemp(tmp))throw std::runtime_error("mkdtemp");
    string dbPath=string(tmp)+"/calendar.sqlite3";
    sqlite3*db=nullptr;
    assert(!sqlite3_open_v2(dbPath.c_str(),&db,2|4,nullptr));
    assert(!sqlite3_exec(db,
        "PRAGMA user_version=1;"
        "CREATE TABLE preferences(singleton INTEGER PRIMARY KEY,rate INTEGER,m1 INTEGER,m2 INTEGER,m3 INTEGER,rest INTEGER);"
        "CREATE TABLE events(id INTEGER PRIMARY KEY,day INTEGER,kind INTEGER,start INTEGER,finish INTEGER,rest INTEGER,rate INTEGER,mult INTEGER,flat INTEGER,paid INTEGER,note TEXT);"
        "INSERT INTO preferences VALUES(1,2700,10,10,15,0);"
        "INSERT INTO events VALUES(5,20001,0,1320,360,0,2450,10,0,1,'Виплата');"
        "INSERT INTO events VALUES(6,20001,1,0,0,0,2450,10,30000,0,'');"
        "CREATE TRIGGER no_updates BEFORE UPDATE ON events BEGIN SELECT RAISE(FAIL,'Unexpected update'); END;"
        "CREATE TRIGGER no_deletes BEFORE DELETE ON events BEGIN SELECT RAISE(FAIL,'Unexpected delete'); END;",
        nullptr,nullptr,nullptr));
    sqlite3_close(db);
    {
        Storage storage;
        auto prev=storage.openDB(tmp);
        assert(prev.settings.currency=="PLN"&&prev.settings.rate==2700&&prev.settings.mult[2]==parseFactor("1.5"));
        assert(prev.settings.starts==defaultStarts&&prev.settings.ends==defaultEnds&&prev.data[0].slot==-1);
        auto next=prev;next.settings.currency="JPY";next.settings.rate=1200;
        next.settings.starts[0]=420;next.settings.ends[0]=900;
        next.settings.cycle=ShiftCycle{monday(20002),2,{1,0,2}};
        storage.save(next,prev);
        auto withNew=next;
        auto shift=preset(20002,0,next.settings);shift.id=7;
        withNew.data.push_back(shift);
        storage.save(withNew,next);
    }
    {
        Storage storage;auto state=storage.openDB(tmp);
        assert(state.settings.currency=="JPY"&&state.data.size()==3);
        auto &old=state.data[0];
        assert(old.id==5&&old.currency=="PLN"&&old.rate==2450&&old.note=="Виплата"&&old.paid&&old.pay()==19600);
        assert(state.data[1].currency=="PLN"&&state.data[1].pay()==30000);
        assert(state.data[2].currency=="JPY"&&state.data[2].pay()==9600);
        assert(state.settings.matches(0,420,900)&&state.data[2].times()=="07:00–15:00"&&state.data[2].slot==0);
        assert(state.settings.cycle.length==2&&state.settings.cycle.on(20002)==1&&state.settings.cycle.on(20009)==0);
    }
    unlink(dbPath.c_str());unlink((string(tmp)+"/calendar.lock").c_str());rmdir(tmp);
    std::cout<<"Legacy PLN migration and currency switch with old rows write-protected: OK\n";
}
void overtimeStorage(){
    char tmp[]="/tmp/zminy-ot-XXXXXX";
    if(!mkdtemp(tmp))throw std::runtime_error("mkdtemp");
    string dir=tmp,copy=dir+"/backup";
    makeDirs(copy);
    auto d=day(2026,12,31);
    {
        Storage store;
        auto base=store.openDB(dir);
        auto e=preset(d,2,base.settings);e.id=1;e.note="night";e.paid=true;
        auto normal=base;normal.data.push_back(e);
        store.save(normal,base);
        auto extra=normal;extra.data[0].overtime=90;extra.data[0].otMult=parseFactor("1.6");
        store.save(extra,normal);
        store.save(normal,extra);
    }
    {
        Storage store;auto normal=store.openDB(dir);
        assert(!normal.data.at(0).overtime&&normal.data[0].pay()==19600);
        auto extra=normal;extra.data[0].overtime=90;extra.data[0].otMult=parseFactor("1.6");
        store.save(extra,normal);
        assert(csv(extra,d).find("2026-12-31;Зміна;PLN;zł;22:00;2027-01-01;07:30;0;570;24,50;1,00;254,80;Так;\"night\";06:00;196,00;90;1,60;58,80")!=string::npos);
        language=Language::English;
        auto text=csv(extra,d);
        assert(text.find("Overtime minutes;Overtime multiplier;Overtime pay")!=string::npos);
        assert(text.find("254.80;Yes;\"night\";06:00;196.00;90;1.60;58.80")!=string::npos);
        language=Language::Ukrainian;
        auto invalid=normal;
        invalid.data.push_back(normal.data[0]);invalid.data[1].id=2;invalid.data[1].overtime=-1;
        bool refused=false;
        try{store.save(invalid,extra);}catch(...){refused=true;}
        assert(refused);
        store.backup(copy+"/calendar.sqlite3");
    }
    for(auto folder:{dir,copy}){
        {
            Storage store;auto extra=store.openDB(folder);
            assert(extra.data.size()==1&&extra.data[0].paid&&extra.data[0].slot==2);
            assert(extra.data[0].overtime==90&&extra.data[0].otMult==parseFactor("1.6")&&extra.data[0].pay()==25480);
            auto empty=extra;empty.data.clear();store.save(empty,extra);
            auto next=empty;auto morning=preset(d,0,empty.settings);morning.id=1;next.data.push_back(morning);
            store.save(next,empty);
        }
        {
            Storage store;auto current=store.openDB(folder);
            assert(!current.data.at(0).overtime&&current.data[0].pay()==19600);
        }
        unlink((folder+"/calendar.sqlite3").c_str());unlink((folder+"/calendar.lock").c_str());
    }
    rmdir(copy.c_str());rmdir(dir.c_str());
    std::cout<<"Overtime: edit, undo, rollback, backup, delete, ID reuse and CSV: OK\n";
}
void factorStorage(){
    char tmp[]="/tmp/zminy-factors-XXXXXX";
    if(!mkdtemp(tmp))throw std::runtime_error("mkdtemp");
    string dir=tmp,copy=dir+"/backup";
    makeDirs(copy);
    auto d=day(2026,12,31);
    State original,custom;
    {
        Storage store;
        auto base=store.openDB(dir);
        auto old=preset(d-1,0,base.settings);old.id=1;old.overtime=30;old.otMult=parseFactor("1.8");
        original.data.push_back(old);
        store.save(original,base);
        auto prefs=original;
        prefs.settings.mult={parseFactor("0.85"),parseFactor("1.123456"),parseFactor("1.25")};
        store.save(prefs,original);
    }
    {
        Storage store;auto prefs=store.openDB(dir);
        assert(prefs.settings.mult[1]==1123456&&prefs.data[0].pay()==21805);
        custom=prefs;
        auto e=preset(d,2,prefs.settings);e.id=2;e.overtime=120;e.otMult=parseFactor("2.7575");
        custom.data.push_back(e);
        store.save(custom,prefs);
        auto output=csv(custom,d);
        assert(output.find("24,50;1,25;380,12;")!=string::npos);
        assert(output.find(";06:00;245,00;120;2,7575;135,12")!=string::npos);
        auto changed=custom;
        changed.data[1].mult=factorScale;changed.data[1].otMult=defaultOvertimeFactor;
        changed.settings=Settings{};
        store.save(changed,custom);
        store.save(custom,changed); // undo must restore both exact factors
        store.backup(copy+"/calendar.sqlite3");
        auto invalid=original;
        invalid.data[0].mult=0;
        bool refused=false;
        try{store.save(invalid,custom);}catch(...){refused=true;}
        assert(refused);
    }
    for(auto folder:{dir,copy}){
        {
            Storage store;auto s=store.openDB(folder);
            assert(s.data.size()==2&&s.settings.mult==custom.settings.mult&&csv(s,d)==csv(custom,d));
            const auto&night=s.data.back();
            assert(night.mult==1250000&&night.otMult==2757500&&night.pay()==38012&&night.endDay()==d+1);
            auto reset=s;reset.settings=Settings{};
            store.save(reset,s); // an entry alone must retain the precision marker
        }
        {
            Storage store;auto s=store.openDB(folder);
            assert(s.settings.mult==Settings{}.mult&&s.data.back().otMult==2757500);
            store.save(original,s);
            auto reused=original;
            auto e=preset(d,0,reused.settings);e.id=2;reused.data.push_back(e);
            store.save(reused,original);
        }
        {
            Storage store;auto s=store.openDB(folder);
            assert(s.data.at(1).mult==factorScale&&!s.data[1].overtime&&s.data[1].pay()==19600);
        }
        unlink((folder+"/calendar.sqlite3").c_str());unlink((folder+"/calendar.lock").c_str());
    }
    rmdir(copy.c_str());rmdir(dir.c_str());
    std::cout<<"SQLite exact factors: presets, entries, overtime, undo, backup, CSV and ID reuse: OK\n";
}
void leaveStorage(){
    char tmp[]="/tmp/zminy-leave-XXXXXX";
    if(!mkdtemp(tmp))throw std::runtime_error("mkdtemp");
    string dir=tmp,copy=dir+"/backup";
    makeDirs(copy);
    auto d=day(2026,12,31);
    auto version=[&](const string&path){
        sqlite3*db=nullptr;
        assert(!sqlite3_open_v2((path+"/calendar.sqlite3").c_str(),&db,1,nullptr));
        int v=0;
        {Statement q(db,"PRAGMA user_version");assert(q.read());v=q.number(0);}
        sqlite3_close(db);return v;
    };
    State original,extended;
    {
        Storage store;auto fresh=store.openDB(dir);
        auto e=preset(d,2,fresh.settings);e.id=1;e.mult=parseFactor("1.12345");e.overtime=30;e.note="last";e.paid=true;
        original.data.push_back(e);
        original.settings.leave={LeavePay{false,parseFactor("0.8125")},LeavePay{true,23347}};
        store.save(original,fresh);
        assert(version(dir)==4);
    }
    {
        Storage store;auto prior=store.openDB(dir);
        assert(prior.settings.leave==original.settings.leave);
        auto batch=prior;
        auto plan=scheduleLeave(prior.data,prior.settings,SickLeave,d,d+12,31,true);
        assert(plan.add.size()==9&&plan.replaced.paidCount==1&&plan.replaced.otMins==30);
        plan.apply(batch.data);
        Id id=1;
        for(auto&e:batch.data)e.id=++id;
        store.save(batch,prior);
    }
    {
        Storage store;auto filled=store.openDB(dir);
        assert(filled.data.size()==9&&filled.data.front().note=="last"&&!filled.data.front().paid);
        assert(filled.settings.cycle.anchor==original.settings.cycle.anchor);
        assert(annual(filled.data,2027).total.single().leaveAmounts[0]==8*15925);
        assert(scheduleLeave(filled.data,filled.settings,Vacation,d,d+12,31,true).add.empty());
        store.save(original,filled);
    }
    {
        Storage store;auto prior=store.openDB(dir);
        assert(csv(original,d)==csv(prior,d)&&prior.data[0].overtime==30&&prior.data[0].paid);
        extended=original;extended.data.clear();
        auto e=paidLeave(d,SickLeave,prior.settings);e.id=2;e.note="Saved";e.paid=true;
        auto v=paidLeave(d-1,Vacation,prior.settings);v.id=3;
        extended.data={v,e};
        store.save(extended,prior);
        assert(version(dir)==5);
        store.save(original,extended); // undo restores the entire night shift
        assert(version(dir)==4);
    }
    {
        Storage store;auto prior=store.openDB(dir);
        assert(csv(original,d)==csv(prior,d));
        store.save(extended,prior);
        auto changed=extended;
        changed.settings.currency="EUR";changed.settings.rate=1600;
        changed.settings.leave={LeavePay{true,9950},LeavePay{false,parseFactor("1.25")}};
        store.save(changed,extended);
        auto bad=changed;bad.data.push_back(original.data[0]);
        bool refused=false;
        try{store.save(bad,changed);}catch(...){refused=true;}
        assert(refused);
        store.backup(copy+"/calendar.sqlite3");
    }
    for(auto folder:{dir,copy}){
        {
            Storage store;auto s=store.openDB(folder);
            assert(version(folder)==5&&s.settings.currency=="EUR"&&s.data.size()==2);
            assert(paidLeave(d,SickLeave,s.settings).pay()==9950&&paidLeave(d,Vacation,s.settings).pay()==16000);
            assert(s.data[1].currency=="PLN"&&s.data[1].pay()==15925&&s.data[1].paid);
            assert(s.data[0].pay()==23347&&s.data[0].flat==23347);
            auto text=csv(s,d);
            assert(text.find("Лікарняний;PLN;zł;;;;;0;24,50;0,8125;159,25;Так;\"Saved\"")!=string::npos);
            assert(text.find("Відпустка;PLN;zł;;;;;0;;;233,47;Ні")!=string::npos);
            auto other=s;other.data[1].setLeave(Vacation,{true,10050});
            store.save(other,s);assert(version(folder)==5);
        }
        {
            Storage store;auto edited=store.openDB(folder);
            assert(edited.data[1].pay()==10050&&edited.data[1].kind==Vacation);
            State empty;store.save(empty,edited);
            assert(version(folder)<=4);
        }
        unlink((folder+"/calendar.sqlite3").c_str());unlink((folder+"/calendar.lock").c_str());
    }
    rmdir(copy.c_str());rmdir(dir.c_str());
    std::cout<<"SQLite leave: version guard, restore, rollback, undo, edit, CSV and currency snapshots: OK\n";
}
int main(){
    legacyCalendar();
    overtimeStorage();
    factorStorage();
    leaveStorage();
    char path[]="/tmp/zminy-test-XXXXXX";
    if(!mkdtemp(path))return 1;
    string folder=path, other=folder+"/copy";
    makeDirs(other);
    Day t=day(2026,12,31);
    {
        Storage s;
        State first=s.openDB(folder);
        assert(s.savedLanguage()==Language::Ukrainian);
        s.setLanguage(Language::English);
        assert(!s.darkTheme());
        s.setDarkTheme(true);
        assert(first.data.empty());
        auto night=preset(t,2,first.settings);
        night.id=1;night.note="Вечір, \"кращий\"; ąćł";
        first.data.push_back(night);
        first.settings.mult[2]=parseFactor("1.5");
        first.settings.rate=3150;
        s.save(first,State{});
        State second=first;
        second.settings.currency="EUR";
        second.settings.starts[2]=1290;second.settings.ends[2]=330;
        second.settings.cycle=ShiftCycle{monday(t),2,{2,0,1}};
        s.save(second,first);
        auto third=second;
        auto bonus=preset(t,0,third.settings);
        bonus.id=2;bonus.kind=Bonus;bonus.flat=1234;
        third.data.push_back(bonus);
        s.save(third,second);
        auto wrong=third;
        wrong.settings.currency="JPY";
        wrong.data[0].currency="JPY";
        bool refused=false;
        try{s.save(wrong,third);}catch(...){refused=true;}
        assert(refused);
        wrong=third;wrong.settings.starts[2]=330;refused=false;
        try{s.save(wrong,third);}catch(...){refused=true;}
        assert(refused);
        auto edited=third;
        edited.data[0].slot=-1;edited.data[0].start=1330;
        s.save(edited,third);
        s.save(third,edited); // undo must restore the entry's original preset too
        s.backup(other+"/calendar.sqlite3");
        auto duplicate=third;
        duplicate.data.push_back(night);
        bool failed=false;
        try{s.save(duplicate,third);}catch(...){failed=true;}
        assert(failed);
        failed=false;
        try{Storage another;another.openDB(folder);}catch(...){failed=true;}
        assert(failed);
        assert(csv(first,t).find("196,00;Ні;\"Вечір, \"\"кращий\"\"; ąćł\"")!=string::npos);
        assert(csv(third,t).find("2026-12-31;Зміна;PLN;zł;22:00;2027-01-01;06:00")!=string::npos);
        assert(csv(third,t).find("2026-12-31;Бонус;EUR;€;;;;;0;;;12,34;Ні")!=string::npos);
        language=s.savedLanguage();
        const auto report=csv(third,t);
        assert(report.find("Date;Type;Currency;Symbol;Start;")!=string::npos);
        assert(report.find("2026-12-31;Shift;PLN;zł;22:00;2027-01-01;06:00;0;480;24.50;1.00;196.00;No;\"Вечір, \"\"кращий\"\"; ąćł\"")!=string::npos);
        assert(report.find("2026-12-31;Bonus;EUR;€;;;;;0;;;12.34;No")!=string::npos);
        language=Language::Ukrainian;
    }
    for(auto dir:{other,folder}){
        {Storage s;
        auto reread=s.openDB(dir);
        assert(s.savedLanguage()==Language::English);
        s.setLanguage(Language::Ukrainian);
        assert(s.savedLanguage()==Language::Ukrainian);
        assert(s.darkTheme());
        s.setDarkTheme(false);
        assert(!s.darkTheme());
        assert(reread.data.size()==2);
        assert(reread.settings.currency=="EUR"&&reread.data[0].currency=="PLN");
        assert(reread.data[1].currency=="EUR"&&reread.data[1].pay()==1234);
        assert(reread.data[0].pay()==19600&&reread.data[0].note=="Вечір, \"кращий\"; ąćł");
        assert(reread.data[0].slot==2&&reread.data[0].times()=="22:00–06:00");
        assert(reread.settings.cycle.length==2&&reread.settings.cycle.on(t)==2&&reread.settings.cycle.on(t+7)==0);
        assert(preset(t,2,reread.settings).times()=="21:30–05:30");
        assert(preset(t,2,reread.settings).pay()==37800);}
        unlink((dir+"/calendar.sqlite3").c_str());unlink((dir+"/calendar.lock").c_str());rmdir(dir.c_str());
    }
    std::cout<<"SQLite, snapshot, changes of rate, rollback, backup, CSV: OK\n";
}
