#include "model.hpp"
#include <cassert>
#include <iostream>
using namespace z;
void paidDays(){
    auto d=day(2026,12,30);
    Settings s;
    s.starts[0]=420;s.ends[0]=900;s.rest=40;s.mult[0]=parseFactor("2.25");
    auto sick=paidLeave(d,SickLeave,s),vacation=paidLeave(d+1,Vacation,s);
    assert(sick.error().empty()&&sick.pay()==15680&&vacation.pay()==19600);
    assert(!sick.mins()&&!sick.overnight()&&!vacation.overtimePay());
    s.leave[0]={true,12345};s.leave[1]={false,parseFactor("0,9375")};
    assert(validSettings(s));
    auto fixed=paidLeave(d+2,SickLeave,s),scaled=paidLeave(d+3,Vacation,s);
    assert(fixed.pay()==12345&&scaled.pay()==18375);
    s.rate=3000;
    assert(paidLeave(d+2,SickLeave,s).pay()==12345&&paidLeave(d+3,Vacation,s).pay()==22500);
    assert(fixed.pay()==12345&&scaled.pay()==18375&&sick.pay()==15680);
    auto bonus=preset(d,0,s);bonus.kind=Bonus;bonus.flat=5000;
    auto deduction=bonus;deduction.kind=Deduction;deduction.flat=500;
    sick.paid=true;
    auto night=preset(d-1,2,Settings{});
    assert(check({night,bonus,deduction},sick).empty());
    assert(!check({sick},preset(d,2,s)).empty()&&!check({preset(d,0,s)},sick).empty());
    assert(!check({sick},sick).empty()&&!check({sick},paidLeave(d,Vacation,s)).empty());
    sick.id=32;assert(check({sick},sick).empty());
    vector<Event> data={night,sick,vacation,bonus,deduction,fixed,scaled};
    auto plan=schedule(data,s,ShiftCycle{d,1,{0,1,2}},d,d+4,127);
    assert(plan.skipped==4&&plan.add.size()==1&&plan.add[0].day==d+4);
    auto dec=annual(data,2026).total.single();
    assert(dec.wages==19600&&dec.leaveTotal()==35280&&dec.total()==59380&&dec.paid==15680);
    assert(dec.mins==480&&dec.shifts==1&&!dec.otMins&&dec.count==5&&dec.paidCount==1);
    assert(dec.leaveDays[0]==1&&dec.leaveDays[1]==1);
    assert(monthly(data,d+2).single().total()==30720&&monthly(data,d+2).mins==0);
    auto report=annualCSV(annual(data,2026));
    assert(report.find(";593,80;156,80;437,00;0;0,00;1;156,80;1;196,00\r\n")!=string::npos);
    s.currency="JPY";s.rate=19;s.leave[1]={false,parseFactor("0.8125")};
    auto japanese=paidLeave(d-2,Vacation,s);data.push_back(japanese);
    assert(japanese.pay()==124&&annual(data,2026,"JPY").total.single().leaveAmounts[1]==124);
    assert(annual(data,2026,"PLN").total.single().total()==59380);
    for(LeavePay bad: {LeavePay{true,-1},LeavePay{true,0},LeavePay{false,0},LeavePay{false,-1},LeavePay{true,maxAmount+1}}){
        s.leave[0]=bad;assert(!validSettings(s)&&!paidLeave(d,SickLeave,s).error().empty());
    }
    std::cout<<"Paid leave: fixed and 8-hour pay, shifts, dates, payroll, currency groups, annual CSV and scheduling: OK\n";
}
void leaveSchedules(){
    const Day start=day(2027,1,1),end=day(2027,1,12);
    Settings s;
    auto sick=scheduleLeave({},s,SickLeave,start,end);
    assert(sick.add.size()==8&&!sick.skipped&&sick.add.front().day==start&&sick.add.back().day==end);
    for(auto&e:sick.add)assert(weekday(e.day)<5&&e.kind==SickLeave&&!e.paid&&!e.mins()&&e.pay()==15680);
    auto total=monthly(sick.add,start).single();
    assert(!total.mins&&!total.shifts&&total.leaveDays[0]==8&&total.total()==125440);
    auto weekends=scheduleLeave(sick.add,s,Vacation,start,end,96);
    assert(weekends.add.size()==4&&!weekends.skipped);
    for(auto&e:weekends.add)assert(weekday(e.day)>=5&&e.kind==Vacation&&e.pay()==19600);
    vector<Event> data;
    sick.apply(data);weekends.apply(data);
    total=annual(data,2027).total.single();
    assert(data.size()==12&&total.leaveDays[0]==8&&total.leaveDays[1]==4&&total.total()==203840);
    for(auto k:leaveKinds){
        auto repeat=scheduleLeave(data,s,k,start,end,127,true);
        assert(repeat.add.empty()&&repeat.skipped==12&&repeat.replaceDays.empty());
        assert(scheduleLeave({},s,k,start,end,127).add.size()==12);
        assert(scheduleLeave({},s,k,start,start,16).add.size()==1);
        assert(scheduleLeave({},s,k,start,start,1).add.empty());
        // A whole leap year, including both endpoints and Feb 29.
        Day leap=day(2028,1,1);
        auto all=scheduleLeave({},s,k,leap,day(2028,12,31),127);
        assert(all.add.size()==366&&all.add[59].day==day(2028,2,29)&&all.add.back().day==leap+365);
        assert(annual(all.add,2028).total.single().leaveDays[k-SickLeave]==366);
        auto across=scheduleLeave({},s,k,start-1,start+3,1|8);
        assert(across.add.size()==2&&across.add[0].day==start-1&&across.add[1].day==start+3);
        assert(annual(across.add,2026).total.count==1&&annual(across.add,2027).total.count==1);
    }
    auto invalid=[&](Kind kind,Day a,Day b,int mask){
        try{scheduleLeave({},s,kind,a,b,mask);}
        catch(const std::runtime_error&){return true;}
        return false;
    };
    assert(invalid(Work,start,end,31)&&invalid(SickLeave,start,end,0)&&invalid(Vacation,end,start,127));
    assert(invalid(SickLeave,start,start+366,127)&&invalid(Vacation,parseDate("31.02.2027"),end,31));

    // A previous night's shift belongs to its start day. Multiple shifts
    // on one date become one leave entry only after explicit replacement.
    auto night=preset(start-1,2,s),morning=preset(start,0,s),late=preset(start,1,s);
    morning.paid=true;morning.note="A";late.note="B";late.overtime=30;
    auto sat=preset(start+1,0,s),mon=preset(start+3,0,s);
    mon.currency="USD";mon.note="C";
    auto bonus=preset(start,0,s);bonus.kind=Bonus;bonus.flat=5000;
    auto deduction=bonus;deduction.kind=Deduction;deduction.day=start+4;
    auto prior=paidLeave(start+5,SickLeave,s);prior.paid=true;
    data={night,morning,late,bonus,sat,mon,deduction,prior};
    s.currency="EUR";s.rate=1675;s.leave[1]={true,9950};
    auto safe=scheduleLeave(data,s,Vacation,start,start+5);
    assert(safe.add.size()==1&&safe.add[0].day==start+4&&safe.skipped==3&&safe.workDays==2);
    assert(safe.replaceDays.empty()&&!safe.replaced.count);
    auto replace=scheduleLeave(data,s,Vacation,start,start+5,31,true);
    assert(data.size()==8&&replace.add.size()==3&&replace.skipped==1&&replace.workDays==2);
    assert(replace.replaced.shifts==3&&replace.replaced.mixed()&&replace.replaced.otMins==30);
    assert(replace.replaced.paidCount==1&&replace.replaceDays.size()==2);
    assert(replace.add[0].note=="A · B"&&replace.add[1].note=="C");
    s.currency="PLN";s.leave=defaultLeave;
    replace.apply(data);
    assert(data.size()==8);
    for(auto&e:data){
        if(e.kind==Work)assert(e.day==start-1||e.day==start+1);
        if(e.kind==Vacation)assert(e.currency=="EUR"&&e.flat==9950&&e.rate==1675&&!e.paid&&!e.mins());
    }
    auto jan=monthly(data,start);
    assert(jan.shifts==1&&!jan.otMins&&jan.paidCount==1&&jan.groups.at("EUR").total()==29850);
    assert(jan.groups.at("PLN").bonuses==5000&&jan.groups.at("PLN").deductions==5000);
    assert(jan.groups.at("PLN").paid==15680);
    std::cout<<"Bulk leave: weekdays, weekends, leap year, ranges, skipping, replacement and totals: OK\n";
}
void typedFactors(){
    for(auto raw:{"1,25"," 1.25 ","1.250000","×1,25","x1.25","X 1.25"})
        assert(parseFactor(raw)==1250000);
    for(auto raw:{""," ",",",".0","0","0.0","-1.1","1.2,5","1,","2 50","1e6","NaN","x","1.1234567",
                  "9223372036854.775808","9223372036855","99999999999999999999999999"})
        assert(!parseFactor(raw));
    for(auto raw:{"0.000001",".75","1","1,007","2.718281","15","3456.789","9223372036854.775807"}){
        auto value=parseFactor(raw);
        assert(value>0&&parseFactor(editableFactor(value))==value);
        language=Language::English;
        assert(parseFactor(factor(value))==value);
        language=Language::Ukrainian;
    }
    assert(factor(parseFactor("2.025"))=="×2,025");
    Settings s;
    s.mult={parseFactor("1,25"),parseFactor("0.75"),parseFactor("2.375")};
    auto d=day(2026,12,31);
    auto e=preset(d,0,s);
    e.overtime=120;e.otMult=parseFactor("2.75");
    assert(e.error().empty()&&e.regularPay()==24500&&e.overtimePay()==13475&&e.pay()==37975);
    assert(preset(d,1,s).pay()==14700&&preset(d,2,s).pay()==46550);
    auto plan=schedule({},s,ShiftCycle{d,1,{2,0,1}},d,d+1,127);
    assert(plan.add.size()==2&&plan.add[0].mult==s.mult[2]&&plan.add[1].pay()==46550);
    auto below=e;below.mult=parseFactor("0.333333");below.rate=1;below.finish=450;
    below.overtime=1;below.otMult=parseFactor("0.00003");
    assert(below.regularPay()==0&&below.pay()==1&&below.overtimePay()==1);
    auto high=e;high.rate=maxAmount;high.mult=parseFactor("900");high.otMult=parseFactor("500");
    assert(high.error().empty()&&high.pay()==maxAmount*8200);
    high.mult=std::numeric_limits<Multiplier>::max();assert(!high.error().empty());
    s.mult[1]=0;assert(!validSettings(s));
    std::cout<<"Typed multipliers: exact decimals, fractional and high rates, input checks, schedule, rounding: OK\n";
}
void overtimeShifts(){
    Settings s;
    auto d=day(2026,12,31);
    auto e=preset(d,0,s);
    assert(!e.overtime&&e.otMult==defaultOvertimeFactor&&e.pay()==19600);
    e.overtime=120;
    assert(e.error().empty()&&e.finish==840&&e.times()=="06:00–16:00"&&!e.overnight());
    assert(e.overtimeTimes()=="14:00–16:00"&&e.regularMins()==480&&e.mins()==600);
    assert(e.regularPay()==19600&&e.overtimePay()==7350&&e.pay()==26950);
    auto next=preset(d,1,s);
    assert(!check({e},next).empty()&&!check({next},e).empty());
    next.start=960;assert(check({e},next).empty());
    e.rest=30;e.mult=parseFactor("1.2");e.otMult=parseFactor("2");e.overtime=90;
    assert(e.regularPay()==22050&&e.overtimePay()==7350&&e.pay()==29400);
    assert(e.mins()==540&&e.times()=="06:00–15:30"&&e.duration()==570);
    auto bad=e;bad.rest=480;assert(!bad.error().empty());
    bad=e;bad.finish=bad.start;assert(!bad.error().empty());
    bad=e;bad.otMult=0;assert(!bad.error().empty());
    bad=e;bad.otMult=-1;assert(!bad.error().empty());
    bad=e;bad.overtime=-1;assert(!bad.error().empty());
    bad=e;bad.overtime=1440;assert(!bad.error().empty());
    bad=e;bad.kind=Bonus;bad.flat=10000;assert(!bad.error().empty());
    auto late=preset(d,1,s);late.overtime=120;
    assert(late.endTime()==0&&late.endDay()==d+1&&late.overnight()&&late.style()==1);
    auto night=preset(d,2,s);night.overtime=135;night.paid=true;
    assert(night.endTime()==495&&night.endDay()==d+1&&night.mins()==615);
    assert(night.pay()==27869&&night.overtimePay()==8269);
    auto early=preset(d+1,0,s);
    assert(!check({night},early).empty());
    early.start=495;assert(check({night},early).empty());
    auto filled=schedule({night},s,ShiftCycle{d,1,{0,1,2}},d+1,d+2,127);
    assert(filled.skipped==1&&filled.add.size()==1&&filled.add[0].day==d+2);
    auto dec=monthly({night},d).single();
    assert(dec.shifts==1&&dec.count==1&&dec.paid==27869&&dec.paidCount==1);
    assert(dec.mins==615&&dec.otMins==135&&dec.otPay==8269&&dec.wages==27869);
    assert(!monthly({night},d+1).count&&!annual({night},2027).total.count);
    auto euros=night;euros.day-=7;euros.paid=false;euros.currency="EUR";euros.rate=1200;
    euros.overtime=30;euros.otMult=parseFactor("2");
    auto a=annual({night,euros},2026);
    assert(a.total.shifts==2&&a.total.otMins==165&&a.total.mins==1125);
    assert(a.total.groups.at("EUR").otPay==1200&&a.total.groups.at("PLN").otPay==8269);
    assert(annual({night,euros},2026,"EUR").total.otMins==30);
    auto csv=annualCSV(a);
    assert(csv.find("2026;Грудень;PLN;zł;1;10;15;278,69;0,00;0,00;278,69;278,69;0,00;135;82,69")!=string::npos);
    assert(csv.find("2026;Усього;EUR;€;1;8;30;108,00;0,00;0,00;108,00;0,00;108,00;30;12,00")!=string::npos);
    // At 30 JPY/h each half yen cannot be rounded up separately.
    auto yen=preset(d,0,s);yen.currency="JPY";yen.rate=30;yen.finish=361;yen.overtime=1;yen.otMult=factorScale;
    assert(yen.pay()==1&&yen.overtimePay()+yen.regularPay()==yen.pay());
    auto longShift=preset(d,2,s);longShift.overtime=1140;
    assert(longShift.times()=="22:00–01:00"&&longShift.dayMark()==" +2"&&longShift.endDay()==d+2);
    std::cout<<"Overtime: separate factors, rounding, conflicts, night shifts, paid status and totals: OK\n";
}
void customSchedules(){
    auto anchor=day(2026,12,28);
    Settings s;
    const auto old=preset(anchor,0,s);
    s.starts={parseClock("7"),parseClock("15:15"),parseClock("21:30")};
    s.ends={parseClock("15"),parseClock("2115"),parseClock("05:45")};
    s.mult={factorScale,parseFactor("1.1"),parseFactor("1.5")};
    assert(validSettings(s));
    auto morning=preset(anchor,0,s),late=preset(anchor+3,2,s);
    assert(morning.times()=="07:00–15:00"&&morning.times(true)=="07–15"&&morning.pay()==19600);
    assert(old.times()=="06:00–14:00"&&old.pay()==19600);
    assert(late.overnight()&&late.mins()==495&&late.pay()==30319);
    assert(monthly({late},anchor).mins==495&&monthly({late},anchor+4).mins==0);
    assert(s.matchingSlot(1290,345)==2&&s.matchingSlot(360,840)==-1);
    s.rest=360;assert(!validSettings(s));s.rest=15;
    assert(validSettings(s)&&preset(anchor,1,s).mins()==345);
    auto bad=s;bad.ends[1]=bad.starts[1];assert(!validSettings(bad));
    bad=s;bad.ends[2]=1440;assert(!validSettings(bad));
    bad=s;bad.cycle.slots={1,1,2};assert(!validSettings(bad));
    bad=s;bad.cycle.length=0;assert(!validSettings(bad));
    auto cycle=cycleForWeek({late},s,anchor+6);
    assert(cycle.anchor==anchor&&cycle.slots==(array<int,3>{2,1,0}));
    cycle.choose(0,0);
    assert(cycle.slots==(array<int,3>{0,1,2}));
    cycle.length=2;cycle.choose(0,2);
    assert(cycle.slots==(array<int,3>{2,1,0}));
    cycle.choose(1,2);assert(cycle.slots==(array<int,3>{1,2,0}));
    // Test every possible active order on both sides of the anchor.
    array<int,3> order={0,1,2};
    do{
        for(int length=1;length<=3;length++){
            s.cycle=ShiftCycle{anchor,length,order};
            auto next=cycleForWeek({},s,anchor+32);
            assert(next.anchor==anchor+28);
            for(int i=-42;i<42;i++){
                int week=(i+42)/7-6;
                int expected=order[(week+6)%length];
                assert(s.cycle.on(anchor+i)==expected&&next.on(anchor+i)==expected);
            }
            auto dec=schedule({},s,s.cycle,day(2026,12,1),anchor+3);
            auto jan=schedule(dec.add,s,next,anchor+4,day(2027,1,31));
            assert(dec.add.size()==23&&jan.add.size()==21);
            assert(dec.add.back().slot==order[0]&&jan.add.front().slot==order[0]);
            assert(jan.add[1].slot==order[1%length]);
            for(auto&e:jan.add)assert(e.style()==e.slot&&s.matches(e.slot,e.start,e.finish)&&e.mult==s.mult[e.slot]);
        }
    }while(std::next_permutation(order.begin(),order.end()));
    ShiftCycle pair{anchor,2,{0,1,2}};
    auto mondayOnly=schedule({old},s,pair,anchor,anchor+21,1);
    assert(mondayOnly.skipped==1&&mondayOnly.add.size()==3&&mondayOnly.add.front().slot==1);
    // The first shift can start before 06:00. Preserve its preset after editing the defaults.
    s.starts[0]=300;
    auto early=preset(anchor,0,s);
    assert(early.style()==0);
    s.starts[0]=270;assert(early.style()==0&&early.start==300);
    auto previous=preset(anchor-1,2,s);
    auto conflict=schedule({previous},s,pair,anchor,anchor+1);
    assert(conflict.skipped==1&&conflict.add.size()==1&&conflict.add[0].day==anchor+1);
    auto across=schedule({},s,ShiftCycle{anchor,2,{2,0,1}},anchor+6,anchor+7,127);
    assert(across.skipped==1&&across.add.size()==1&&across.add[0].slot==2);
    std::cout<<"Custom hours, all weekly orders, month continuity, breaks and overlap checks: OK\n";
}
int main(){
    paidDays();
    leaveSchedules();
    typedFactors();
    overtimeShifts();
    customSchedules();
    Settings s;
    auto oct=day(2026,10,1);
    auto plan=schedule({},s,ShiftCycle{day(2026,10,5)},oct,day(2026,10,31));
    auto data=plan.add;
    assert(data.size()==22 && data.front().start==840 && data.back().start==360);
    assert(data[7].start==1320 && data[7].day==day(2026,10,12));
    auto bonus=preset(oct+3,0,s); bonus.kind=Bonus;bonus.flat=30000;data.push_back(bonus);
    bonus.flat=10000;data.push_back(bonus);
    bonus.day=day(2026,11,1);data.push_back(bonus);
    auto t=monthly(data,oct).single();
    assert(t.shifts==22&&t.mins==176*60&&t.wages==431200&&t.bonuses==40000&&t.total()==471200);
    std::cout<<monName(oct)<<"  "<<hours(t.mins)<<", "<<amount(t.wages,"PLN")<<" + "<<amount(t.bonuses,"PLN")<<" = "<<amount(t.total(),"PLN")<<"\n";
    assert(schedule(data,s,ShiftCycle{oct,3,{1,0,2}},oct,day(2026,10,31)).add.empty());
    auto last=day(2026,12,31);auto night=preset(last,2,s);
    assert(night.mins()==480&&night.pay()==19600&&night.overnight());
    assert(monthly({night},last).mins==480&&monthly({night},last+1).mins==0);
    for(int m=10;m<=20;m++){night.mult=m*(factorScale/10);assert(night.pay()==1960*m);}
    night.mult=parseFactor("1.5");
    assert(night.pay()==29400);
    std::cout<<dmy(last)<<"  "<<night.times()<<" "<<factor(night.mult)<<" = "<<amount(monthly({night},last).single().total(),"PLN")<<", "<<monName(last+1)<<" = "<<amount(monthly({night},last+1).single().total(),"PLN")<<"\n";
    auto morning=preset(last+1,0,s);
    assert(check({night},morning).empty());
    morning.start-=1;assert(!check({night},morning).empty());
    night.id=123;assert(check({night},night).empty());
    night.rest=30;assert(night.mins()==450&&night.pay()==27563);
    morning.rest=500;assert(!morning.error().empty());
    assert(parseMoney("24,50")==2450&&parseMoney("24.5")==2450&&parseMoney("-3")==-1);
    assert(parseMoney("5.005")==-1&&parseClock("6")==360&&parseClock("0600")==360);
    assert(parseClock("25:10")==-1&&parseClock("13:59")==839&&parseClock("2:60")==-1);
    assert(month(day(2024,1,31),1)==day(2024,2,29));
    assert(!validDay(parseDate("29.02.2026"))&&validDay(parseDate("29.02.2028")));
    assert(weekday(day(2026,10,4))==6);
    auto correction=bonus;correction.kind=Deduction;correction.paid=true;
    auto c=monthly({bonus,correction},bonus.day).single();
    assert(c.total()==0&&c.paid==-10000&&c.mins==0);
    assert(annual(data,2026).byMonth[9].single().total()==471200);
    assert(annual(data,2026).total.single().total()==481200);
    auto dec=preset(last,2,s);dec.mult=parseFactor("1.5");dec.paid=true;
    auto jan=preset(last+1,0,s);
    auto fee=correction;fee.day=last;fee.flat=850;fee.paid=false;
    auto leap=preset(day(2024,2,29),1,s);leap.rest=15;
    vector<Event> years{dec,jan,fee,leap};
    auto a=annual(years,2026);
    assert(a.total.mins==480&&a.total.shifts==1&&a.total.single().paid==29400);
    assert(a.byMonth[11].single().total()==28550&&a.total.single().total()==28550);
    assert(annual(years,2027).total.single().total()==19600&&annual(years,2025).total.count==0);
    assert(annual(years,2024).byMonth[1].mins==465);
    auto exported=annualCSV(a);
    assert(exported.find("2026;Грудень;PLN;zł;1;8;0;294,00;0,00;-8,50;285,50;294,00;-8,50")!=string::npos);
    assert(std::count(exported.begin(),exported.end(),'\n')==14);
    std::cout<<"Year boundaries, leap year, annual totals and CSV: OK\n";
    assert(currencies.size()==165);
    for(auto &[code,u]:currencies){
        assert(code.size()==3&&!u.ukName.empty()&&!u.enName.empty()&&!u.symbol.empty());
        assert(u.digits==0||u.digits==2||u.digits==3||u.digits==4);
        for(Money v:array<Money,5>{0,1,1234567,maxAmount-1,maxAmount})
            assert(parseMoney(editable(v,code),code)==v);
        assert(parseMoney(editable(maxAmount+1,code),code)==-1);
        assert(parseMoney("24",code)==24*u.scale());
        assert(parseMoney("5."+string(u.digits+1,'1'),code)==-1);
        assert(shortSign(code)!="");
    }
    assert(shortSign("DKK")!=shortSign("SEK")&&sign("DKK")==sign("SEK"));
    assert(sign("UAH")=="₴"&&sign("EUR")=="€"&&sign("USD")=="$"&&sign("PLN")=="zł");
    assert(parseMoney("100,5","JPY")==-1&&parseMoney("2000","JPY")==2000);
    assert(parseMoney("1.234","KWD")==1234&&parseMoney("1,2345","CLF")==12345);
    auto hour=preset(oct,0,s);hour.currency="JPY";hour.rate=1001;hour.finish=hour.start+30;
    assert(hour.pay()==501);
    Settings euros;euros.currency="EUR";euros.rate=1500;
    auto generated=schedule({},euros,ShiftCycle{oct,3,{1,0,2}},oct,day(2026,10,31));
    assert(generated.add.size()==22);
    for(const auto&e:generated.add)assert(e.currency=="EUR"&&e.rate==1500);
    auto euro=preset(day(2026,10,31),2,euros);euro.paid=true;
    auto euroBonus=euro;euroBonus.paid=false;euroBonus.kind=Bonus;euroBonus.flat=2300;
    auto euroFee=euroBonus;euroFee.kind=Deduction;euroFee.flat=255;
    auto hryvnias=euroBonus;hryvnias.currency="UAH";hryvnias.flat=10000;
    data.insert(data.end(),{euro,euroBonus,euroFee,hryvnias});
    auto multi=monthly(data,oct);
    assert(multi.mixed()&&multi.groups.size()==3&&multi.shifts==23&&multi.mins==184*60);
    assert(multi.groups.at("PLN").total()==471200&&multi.groups.at("UAH").total()==10000);
    auto er=multi.groups.at("EUR");
    assert(er.wages==12000&&er.total()==14045&&er.paid==12000&&er.total()-er.paid==2045);
    bool caught=false;
    try {multi.single();}catch(const std::logic_error&){caught=true;}assert(caught);
    caught=false;
    try {er.add(hryvnias);}catch(const std::logic_error&){caught=true;}assert(caught);
    auto fy=annual(data,2026);
    assert(fy.total.groups.at("PLN").total()==481200&&fy.total.groups.at("EUR").total()==14045);
    assert(!fy.byMonth[10].groups.count("EUR")&&fy.byMonth[10].groups.at("PLN").total()==10000);
    assert(annual(data,2026,"EUR").total.single().mins==480);
    assert(annual(data,2026,"USD").total.count==0);
    auto mixedCSV=annualCSV(fy);
    assert(mixedCSV.find("2026;Жовтень;PLN;zł;22;176;0;4312,00;400,00;0,00;4712,00")!=string::npos);
    assert(mixedCSV.find("2026;Жовтень;EUR;€;1;8;0;120,00;23,00;-2,55;140,45;120,00;20,45")!=string::npos);
    assert(mixedCSV.find("2026;Жовтень;UAH;₴;0;0;0;0,00;100,00;0,00;100,00")!=string::npos);
    assert(mixedCSV.find("2026;Усього;EUR;€;1;8;0;120,00;23,00;-2,55;140,45;120,00;20,45")!=string::npos);
    assert(std::count(mixedCSV.begin(),mixedCSV.end(),'\n')==18);
    std::cout<<"All currency formats, mixed month, separate annual reports, filters and balances: OK\n";
    assert(!isEnglish());
    language=Language::English;
    assert(dmy(last)=="31/12/2026"&&parseDate(dmy(last))==last);
    assert(monName(oct)=="October 2026"&&dateName(oct)=="1 October");
    assert(week[weekday(oct)]=="Thursday"&&dow[weekday(oct)]=="Thu");
    assert(hours(480)=="8 h"&&hours(75)=="1 h 15 min"&&factor(parseFactor("1.5"))=="×1.5");
    assert(night.name()=="Night shift"&&bonus.name()=="Bonus");
    assert(msg::save()==string("Save")&&editable(2450,"PLN")=="24.50");
    assert(parseMoney("24,50")==2450&&parseMoney("24.50")==2450);
    for(auto &[code,u]:currencies){
        assert(u.name()==u.enName&&parseMoney(editable(1234567,code),code)==1234567);
    }
    auto englishCSV=annualCSV(fy);
    assert(englishCSV.find("Year;Month;Currency;Symbol;Shifts;Hours;")!=string::npos);
    assert(englishCSV.find("2026;October;PLN;zł;22;176;0;4312.00;400.00;0.00;4712.00")!=string::npos);
    assert(englishCSV.find("2026;Total;EUR;€;1;8;0;120.00;23.00;-2.55;140.45;120.00;20.45")!=string::npos);
    assert(englishCSV.find("2026;October;UAH;₴;0;0;0;0.00;100.00;0.00;100.00")!=string::npos);
    language=Language::Ukrainian;
    assert(annualCSV(fy)==mixedCSV&&dmy(last)=="31.12.2026");
    assert(unit("UAH").name()=="Українська гривня");
    std::cout<<"Language switching, date and money formats, currency names and annual CSV: OK\n";
}
