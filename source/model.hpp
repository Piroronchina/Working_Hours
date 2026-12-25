#pragma once
#include <algorithm>
#include "currency.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <limits>
#include <string>
#include <vector>
#include <stdexcept>
#include <utility>
#include <functional>
#include <set>
#include <map>
#include <fstream>
#include <cstdlib>
#include <cerrno>
#include <cstring>

namespace z {
using std::string;
using std::vector;
using std::array;
using std::to_string;
using Day = int; // civil days since 01.01.1970, independent of DST
using Id = int64_t;
struct Date {int y,m,d;};
inline Date date(Day day) {
    std::time_t t = int64_t(day) * 86400;
    std::tm d{};
    gmtime_r(&t,&d);
    return {d.tm_year+1900,d.tm_mon+1,d.tm_mday};
}
inline Day day(int y,int m,int d) {
    std::tm t{};
    t.tm_year=y-1900; t.tm_mon=m-1; t.tm_mday=d;
    return int(timegm(&t)/86400);
}
inline Day today() {
    std::time_t t=std::time(nullptr);
    std::tm a{}; localtime_r(&t,&a);
    return day(a.tm_year+1900,a.tm_mon+1,a.tm_mday);
}
inline int weekday(Day d){return ((d+3)%7+7)%7;}
inline Day monday(Day d){return d-weekday(d);}
inline Day first(Day d){auto a=date(d);return day(a.y,a.m,1);}
inline Day month(Day d,int delta){
    auto a=date(d);
    return std::min(day(a.y,a.m+delta,a.d),day(a.y,a.m+delta+1,1)-1);
}
inline bool validDay(Day d){return day(1900,1,1)<=d && d<day(2201,1,1);}
inline string two(int a){return (a<10?"0":"")+to_string(a);}
inline string dmy(Day d){auto a=date(d);return two(a.d)+dateSeparator()+two(a.m)+dateSeparator()+to_string(a.y);}
inline string iso(Day d){auto a=date(d);return to_string(a.y)+"-"+two(a.m)+"-"+two(a.d);}
inline string dateName(Day d){auto a=date(d);return to_string(a.d)+" "+genMonth[a.m-1];}
inline string monName(Day d){auto a=date(d);return months[a.m-1]+" "+to_string(a.y);}
inline string clock(int m,bool compact=false){return two(m/60)+(compact && !(m%60)?"":":"+two(m%60));}
inline string hours(int m) {
    string h=(m>=60 || m==0)?to_string(m/60)+msg::hourUnit():"";
    if(m%60) h+=(h.empty()?"":" ")+to_string(m%60)+msg::minuteUnit();
    return h;
}
inline string trim(const string&s){
    auto a=s.find_first_not_of(" \n\t\r");
    return a==string::npos?"":s.substr(a,s.find_last_not_of(" \n\t\r")-a+1);
}
// Multipliers are exact decimal numbers, independent of the currency's precision.
using Multiplier=int64_t;
inline constexpr Multiplier factorScale=1'000'000;
inline constexpr Multiplier defaultOvertimeFactor=3*factorScale/2;
inline Multiplier parseFactor(string s){
    s=trim(s);
    if(s.compare(0,2,"×")==0)s=trim(s.substr(2));
    else if(!s.empty()&&(s[0]=='x'||s[0]=='X'))s=trim(s.substr(1));
    Multiplier v=0;
    int decimals=-1;
    for(char c:s){
        if((c=='.'||c==',')&&decimals<0){decimals=0;continue;}
        if(c<'0'||c>'9')return 0;
        if(decimals>=0&&++decimals>6)return 0;
        if(v>(std::numeric_limits<Multiplier>::max()-(c-'0'))/10)return 0;
        v=v*10+(c-'0');
    }
    if(!decimals)return 0;
    for(int i=std::max(0,decimals);i<6;i++){
        if(v>std::numeric_limits<Multiplier>::max()/10)return 0;
        v*=10;
    }
    return v;
}
inline string editableFactor(Multiplier value,size_t minDecimals=1){
    auto digits=to_string(factorScale+value%factorScale).substr(1);
    while(digits.size()>minDecimals&&digits.back()=='0')digits.pop_back();
    return to_string(value/factorScale)+decimalPoint()+digits;
}
inline string factor(Multiplier value){return "×"+editableFactor(value);}
inline bool validFactor(Multiplier value,Money rate){
    // Reserve room for a full year of non-overlapping work plus bonuses.
    constexpr Money maxHourly=std::numeric_limits<Money>::max()/10000;
    return value>0&&__int128_t(rate)*value<=__int128_t(maxHourly)*factorScale;
}
inline Money shiftPay(Money rate,int regular,Multiplier mult,int extra=0,Multiplier ot=0){
    constexpr auto divisor=60*factorScale;
    const auto weighted=__int128_t(regular)*mult+__int128_t(extra)*ot;
    return Money((weighted*rate+divisor/2)/divisor);
}
inline int natural(const string& s){
    if(s.empty() || s.size()>8)return -1;
    int a=0;
    for(char c:s){
        if(c<'0' || c>'9') return -1;
        a=a*10+c-'0';
    }
    return a;
}
inline int parseClock(string s){
    s=trim(s);
    auto i=s.find_first_of(":.");
    int h=-1,m=-1;
    if(i==string::npos){
        if(s.size()>4)return -1;
        if(s.size()<=2){ h=natural(s);m=0; }
        else { h=natural(s.substr(0,s.size()-2));m=natural(s.substr(s.size()-2)); }
    } else if (i<=2 && s.size()==i+3){
        h=natural(s.substr(0,i));m=natural(s.substr(i+1));
    }
    return (h<0||m<0||h>=24||m>=60)?-1:h*60+m;
}
inline Day parseDate(string s){
    s=trim(s);
    const int invalid=-1000000;
    auto p=s.find_first_of("./-"),q=s.find_first_of("./-",p+1);
    if(p==string::npos||q==string::npos) return invalid;
    int y=natural(s.substr(q+1)),m=natural(s.substr(p+1,q-p-1)),d=natural(s.substr(0,p));
    if(p==4)std::swap(y,d);
    if(y<1900||y>2200||m<1||m>12||d<1||d>31)return invalid;
    int v=day(y,m,d);
    return date(v).d==d?v:invalid;
}
enum Kind { Work=0,Bonus=1,Deduction=2,SickLeave=3,Vacation=4 };
inline bool isLeave(Kind k){return k==SickLeave||k==Vacation;}
inline constexpr array<Kind,2> leaveKinds={SickLeave,Vacation};
inline constexpr int leaveMinutes=8*60;
struct LeavePay {
    bool fixed=false;
    int64_t value=factorScale; // minor units when fixed, millionths otherwise
    Money daily(Money rate)const{return fixed?value:shiftPay(rate,leaveMinutes,value);}
    string error(Money rate,const string&code)const{
        if(fixed)return value>0&&value<=maxAmount?"":numberHint(code);
        if(rate<=0||rate>maxAmount)return numberHint(code);
        if(value<=0)return msg::invalidMultiplier();
        return validFactor(value,rate)?"":msg::factorTooLarge();
    }
    bool operator==(const LeavePay&b)const{return fixed==b.fixed&&value==b.value;}
};
inline constexpr array<LeavePay,2> defaultLeave={LeavePay{false,800000},LeavePay{false,factorScale}};
inline constexpr array<int,3> defaultStarts={360,840,1320},defaultEnds={840,1320,360};
// The first "length" entries are the active weeks. Keeping the rest allows
// a swap with an unused preset without introducing duplicates.
struct ShiftCycle {
    static constexpr Day unset=-1000000;
    Day anchor=unset;
    int length=3;
    array<int,3> slots={0,2,1};
    bool valid()const{
        auto sorted=slots;
        std::sort(sorted.begin(),sorted.end());
        return (anchor==unset||validDay(anchor))&&length>=1&&length<=3&&sorted==array<int,3>{0,1,2};
    }
    int offset(Day d)const{
        if(!valid()||anchor==unset||!validDay(d))throw std::invalid_argument(msg::checkSchedule());
        int weeks=(monday(d)-monday(anchor))/7;
        return (weeks%length+length)%length;
    }
    int on(Day d)const{return slots[offset(d)];}
    void choose(int position,int slot){
        if(position<0||position>=length||slot<0||slot>=3||!valid())
            throw std::invalid_argument(msg::checkSchedule());
        std::iter_swap(slots.begin()+position,std::find(slots.begin(),slots.end(),slot));
    }
    void rebase(Day d){
        if(anchor!=unset){
            int n=offset(d);
            std::rotate(slots.begin(),slots.begin()+n,slots.begin()+length);
        }
        anchor=monday(d);
    }
};
struct Settings {
    Money rate=2450;
    string currency="PLN";
    array<Multiplier,3> mult={factorScale,factorScale,factorScale};
    array<LeavePay,2> leave=defaultLeave;
    array<int,3> starts=defaultStarts,ends=defaultEnds;
    int rest=0;
    ShiftCycle cycle;
    bool matches(int slot,int start,int finish)const{
        return slot>=0&&slot<3&&starts[slot]==start&&ends[slot]==finish;
    }
    int matchingSlot(int start,int finish,int preferred=-1)const{
        if(matches(preferred,start,finish))return preferred;
        for(int i=0;i<3;i++)if(matches(i,start,finish))return i;
        return -1;
    }
};
struct Event {
    Id id=0;
    Day day=0;
    Kind kind=Work;
    int slot=-1; // original preset, independent of later edits to Settings
    int start=360,finish=840,rest=0; // finish is the end of regular time
    int overtime=0; // paid minutes after finish
    Multiplier mult=factorScale,otMult=defaultOvertimeFactor;
    Money rate=2450,flat=0;
    string currency="PLN";
    bool paid=false;
    string note;
    int regularDuration()const{return kind==Work?(finish-start+1440)%1440:0;}
    int regularMins()const{return kind==Work?regularDuration()-rest:0;}
    int duration()const{return kind==Work?regularDuration()+overtime:0;}
    int mins()const{return kind==Work?regularMins()+overtime:0;}
    int endTime()const{return (start+duration())%1440;}
    Day endDay()const{return day+(start+duration())/1440;}
    bool overnight()const{return kind==Work&&endDay()>day;}
    string dayMark()const{return overnight()?" +"+to_string(endDay()-day):"";}
    int64_t from()const{return int64_t(day)*1440+start;}
    int64_t until()const{return from()+duration();}
    Money regularPay()const{
        return shiftPay(rate,regularMins(),mult);
    }
    // A positive flat amount denotes fixed daily pay. Otherwise use this
    // entry's own base rate and multiplier, independent of later settings.
    LeavePay leavePay()const{return {flat!=0,flat!=0?flat:mult};}
    void setLeave(Kind type,LeavePay rule){
        kind=type;slot=-1;start=finish=rest=overtime=0;
        flat=rule.fixed?(rule.value>0?rule.value:-1):0;
        mult=rule.fixed?factorScale:rule.value;
        otMult=defaultOvertimeFactor;
    }
    Money pay()const{
        if(isLeave(kind))return leavePay().daily(rate);
        if(kind!=Work)return kind==Bonus?flat:-flat;
        // Both components use the same hourly rate. Round once per shift.
        return shiftPay(rate,regularMins(),mult,overtime,otMult);
    }
    Money overtimePay()const{return overtime&&kind==Work?pay()-regularPay():0;}
    int style()const{
        if(kind==Bonus)return 3;
        if(kind==Deduction)return 4;
        if(isLeave(kind))return 5+(kind-SickLeave);
        if(slot>=0&&slot<3)return slot;
        if(finish<start||start>=1320||start<360)return 2;
        return start<840?0:1;
    }
    string times(bool compact=false) const {
        return clock(start,compact)+"–"+clock(endTime(),compact);
    }
    string overtimeTimes()const{
        return clock(finish)+"–"+clock(endTime())+dayMark();
    }
    string overtimeText()const{
        return string(msg::overtime())+"  "+overtimeTimes()+"  ·  "+hours(overtime)+"  "+
               factor(otMult)+"  ·  "+amount(overtimePay(),currency,true);
    }
    string name()const{return kind==Work?presetNames[style()]+msg::shiftSuffix():kindNames[kind];}
    string error() const {
        if(!validDay(day))return msg::dateFormat();
        if(!currencies.count(currency))return msg::unknownCurrency();
        if(note.size()>4096)return msg::longNote();
        if(kind==Work){
            if(slot < -1 || slot>2)return msg::badSettings();
            if(start<0||finish<0||start>=1440||finish>=1440)return msg::timeFormat();
            if(!regularDuration())return msg::sameTime();
            if(rest<0||rest>=regularDuration())return overtime?msg::regularBreak():msg::longBreak();
            if(overtime<0||overtime>=1440)return msg::badOvertime();
            if(rate<=0||rate>maxAmount)return numberHint(currency);
            if(mult<=0||otMult<=0)return msg::invalidMultiplier();
            if(!validFactor(mult,rate)||!validFactor(otMult,rate))return msg::factorTooLarge();
        }else if(overtime)return msg::badOvertime();
        else if(isLeave(kind)){
            if(start||finish||rest||slot!=-1||rate<0||rate>maxAmount)return msg::badSettings();
            if(!flat&&!rate)return msg::leaveRateNeeded();
            return leavePay().error(rate,currency);
        }
        else if((kind!=Bonus&&kind!=Deduction)||flat<=0||flat>maxAmount)
            return numberHint(currency);
        return "";
    }
};
inline Event preset(Day d,int n,const Settings&s){
    Event e;
    e.day=d;e.slot=n;e.start=s.starts.at(n);e.finish=s.ends.at(n);
    e.currency=s.currency;e.rate=s.rate;e.mult=s.mult.at(n);e.rest=s.rest;
    return e;
}
inline Event paidLeave(Day d,Kind kind,const Settings&s){
    Event e;e.day=d;e.currency=s.currency;e.rate=s.rate;
    e.setLeave(kind,s.leave.at(kind-SickLeave));
    return e;
}
inline bool validSettings(const Settings&s){
    if(!s.cycle.valid())return false;
    for(int i=0;i<3;i++)if(!preset(0,i,s).error().empty())return false;
    for(auto k:leaveKinds)if(!paidLeave(0,k,s).error().empty())return false;
    return true;
}
inline bool byDate(const Event&a,const Event&b){
    if(a.day!=b.day)return a.day<b.day;
    if(isLeave(a.kind)!=isLeave(b.kind))return isLeave(a.kind);
    if(a.kind!=b.kind)return a.kind<b.kind;
    if(a.start!=b.start)return a.start<b.start;
    return a.id<b.id;
}
inline const Event* overlap(const vector<Event>& data,const Event&e){
    if(e.kind!=Work)return nullptr;
    for(auto &b:data){
        if(b.kind==Work && (!e.id||b.id!=e.id) &&
           e.from()<b.until() && b.from()<e.until())return &b;
    }
    return nullptr;
}
inline bool leaveConflict(const Event&a,const Event&b){
    if(a.day!=b.day||(a.id&&a.id==b.id))return false;
    return (isLeave(a.kind)&&(isLeave(b.kind)||b.kind==Work))||(a.kind==Work&&isLeave(b.kind));
}
inline string check(const vector<Event>&data,const Event&e){
    auto s=e.error();
    if(!s.empty())return s;
    for(const auto&b:data)if(leaveConflict(e,b))return msg::occupiedDay();
    if(auto b=overlap(data,e))
        return msg::overlap()+dmy(b->day)+"  "+b->times()+".";
    return "";
}
struct Total {
    string currency;
    int mins=0,shifts=0,count=0,paidCount=0,otMins=0;
    Money wages=0,bonuses=0,deductions=0,paid=0,otPay=0;
    array<Money,2> leaveAmounts{};
    array<int,2> leaveDays{};
    bool hasLeave()const{return leaveDays[0]||leaveDays[1];}
    Money leaveTotal()const{return leaveAmounts[0]+leaveAmounts[1];}
    Money total()const{return wages+leaveTotal()+bonuses-deductions;}
    string leaveDetails()const{
        string info;
        for(int i=0;i<2;++i)if(leaveDays[i]){
            if(!info.empty())info+="  ·  ";
            info+=kindNames[leaveKinds[i]]+"  "+to_string(leaveDays[i])+msg::dayUnit()+"   "+amount(leaveAmounts[i],currency,true);
        }
        return info;
    }
    void add(const Event&e){
        if(!count)currency=e.currency;
        if(currency!=e.currency)throw std::logic_error(msg::mixedTotal());
        ++count;
        if(e.paid){++paidCount;paid+=e.pay();}
        if(e.kind==Work){
            ++shifts;mins+=e.mins();wages+=e.pay();
            otMins+=e.overtime;otPay+=e.overtimePay();
        }
        if(e.kind==Bonus)bonuses+=e.flat;
        if(e.kind==Deduction)deductions+=e.flat;
        if(isLeave(e.kind)){
            ++leaveDays[e.kind-SickLeave];
            leaveAmounts[e.kind-SickLeave]+=e.pay();
        }
    }
};
// Only time and event counts may be added across currency boundaries.
struct Breakdown {
    int mins=0,shifts=0,count=0,paidCount=0,otMins=0;
    std::map<string,Total> groups;
    bool mixed()const{return groups.size()>1;}
    void add(const Event&e){
        ++count;paidCount+=e.paid;
        mins+=e.mins();shifts+=e.kind==Work;otMins+=e.overtime;
        groups[e.currency].add(e);
    }
    Total single(const string&fallback="PLN")const{
        if(mixed())throw std::logic_error(msg::separateTotals());
        if(!groups.empty())return groups.begin()->second;
        Total t;t.currency=fallback;return t;
    }
    string amounts(bool balance=false,const string&sep="  ·  ")const{
        string s;
        for(const auto &[code,t]:groups){
            if(!s.empty())s+=sep;
            s+=amount(t.total()-(balance?t.paid:0),code);
        }
        return s;
    }
    string overtimeDetails()const{
        string s;
        for(const auto &[code,t]:groups)if(t.otMins){
            if(!s.empty())s+="\n";
            s+=code+"  ·  "+msg::overtime()+"  "+hours(t.otMins)+"  ·  "+amount(t.otPay,code,true);
        }
        return s;
    }
    string leaveDetails()const{
        string info;
        for(const auto &[code,t]:groups)if(t.hasLeave()){
            if(!info.empty())info+="\n";
            info+=code+"  ·  "+t.leaveDetails();
        }
        return info;
    }
};
inline Breakdown totals(const vector<Event>&data,Day begin,Day end){
    Breakdown t;
    // The full event belongs to the date on which the shift starts.
    for(const auto&e:data)if(e.day>=begin&&e.day<end)t.add(e);
    return t;
}
inline Breakdown monthly(const vector<Event>&data,Day d){return totals(data,first(d),month(first(d),1));}
struct Annual {
    int year=0;
    array<Breakdown,12> byMonth{};
    Breakdown total;
};
inline Annual annual(const vector<Event>&data,int year,const string&filter=""){
    Annual a;
    a.year=year;
    const Day start=day(year,1,1),stop=day(year+1,1,1);
    for (const Event &e:data){
        if(e.day<start||e.day>=stop||(!filter.empty()&&e.currency!=filter))continue;
        a.byMonth[date(e.day).m-1].add(e);
        a.total.add(e);
    }
    return a;
}
struct ReportLine {
    int month; // 0..11, 12 is an annual total
    Total data;
};
inline vector<ReportLine> reportLines(const Annual&a,const string&filter="",const string&fallback="PLN"){
    vector<ReportLine> lines;
    string defaultCode=filter.empty()?(a.total.mixed()?"":a.total.single(fallback).currency):filter;
    auto append=[&](const Breakdown&part,int i){
        size_t prior=lines.size();
        for(const auto&[code,t]:part.groups)if(filter.empty()||code==filter)lines.push_back({i,t});
        if(lines.size()==prior){
            Total t;t.currency=defaultCode;lines.push_back({i,t});
        }
    };
    for(int i=0;i<12;i++)append(a.byMonth[i],i);
    append(a.total,12);
    return lines;
}
inline string annualCSV(const Annual&a,const string&fallback="PLN"){
    string out=string("\xef\xbb\xbf")+msg::yearCsv();
    for(auto &line:reportLines(a,"",fallback)){
        auto &t=line.data;
        auto&c=t.currency;
        out+=to_string(a.year)+";"+(line.month==12?msg::total():months[line.month])+";"+c+";"+(c.empty()?"":unit(c).symbol)+";"+to_string(t.shifts)+";"+to_string(t.mins/60)+";"+to_string(t.mins%60);
        for(auto v:{t.wages,t.bonuses,-t.deductions,t.total(),t.paid,t.total()-t.paid})out+=";"+(c.empty()?string():editable(v,c));
        out+=";"+to_string(t.otMins)+";"+(c.empty()?string():editable(t.otPay,c));
        for(int i=0;i<2;i++)out+=";"+to_string(t.leaveDays[i])+";"+(c.empty()?string():editable(t.leaveAmounts[i],c));
        out+="\r\n";
    }
    return out;
}
// Both schedule modes preview the exact records that a single commit will save.
struct Plan {
    vector<Event> add;
    int skipped=0,workDays=0;
    std::set<Day> replaceDays;
    Breakdown replaced;
    void apply(vector<Event>&data)const{
        if(!replaceDays.empty()){
            data.erase(std::remove_if(data.begin(),data.end(),[&](const Event&e){
                return e.kind==Work&&replaceDays.count(e.day);
            }),data.end());
        }
        data.insert(data.end(),add.begin(),add.end());
    }
};
inline bool validScheduleRange(Day begin,Day end,int weekdays){
    return validDay(begin)&&validDay(end)&&begin<=end&&end-begin<366&&(weekdays&127);
}
inline ShiftCycle cycleForWeek(const vector<Event>&data,const Settings&s,Day focus){
    auto cycle=s.cycle;
    if(cycle.anchor==ShiftCycle::unset){
        // Before the first fill, use any existing shift as a hint for this week.
        for(const auto&e:data)if(e.kind==Work&&monday(e.day)==monday(focus)){
            int n=e.slot>=0?e.slot:s.matchingSlot(e.start,e.finish);
            if(n<0)n=e.style();
            auto first=std::find(cycle.slots.begin(),cycle.slots.end(),n);
            std::rotate(cycle.slots.begin(),first,cycle.slots.end());
            break;
        }
    }
    cycle.rebase(focus);
    return cycle;
}
inline Plan schedule(const vector<Event>&data,const Settings& s,const ShiftCycle&cycle,
                     Day begin,Day end,int weekdays=31){
    Plan plan;
    if(!cycle.valid()||!validDay(cycle.anchor)||!validScheduleRange(begin,end,weekdays))
        throw std::runtime_error(msg::checkSchedule());
    std::set<int> busy;
    for(const auto& e:data) if(e.kind==Work||isLeave(e.kind))busy.insert(e.day);
    for(int d=begin;d<=end;d++){
        if(!(weekdays&(1<<weekday(d))))continue;
        auto e=preset(d,cycle.on(d),s);
        if(busy.count(d)||!check(data,e).empty()||overlap(plan.add,e)){++plan.skipped;continue;}
        plan.add.push_back(e);
    }
    return plan;
}
inline Plan scheduleLeave(const vector<Event>&data,const Settings&s,Kind kind,
                          Day begin,Day end,int weekdays=31,bool replaceWork=false){
    if(!isLeave(kind)||!validScheduleRange(begin,end,weekdays))
        throw std::runtime_error(msg::checkSchedule());
    // Like quickLeave, match a night shift only on its start date. Never
    // replace existing leave, bonuses or deductions, even on a second fill.
    std::set<Day> leave;
    std::map<Day,vector<const Event*>> work;
    for(const auto&e:data){
        if(e.day<begin||e.day>end)continue;
        if(isLeave(e.kind))leave.insert(e.day);
        if(e.kind==Work)work[e.day].push_back(&e);
    }
    Plan plan;
    for(Day d=begin;d<=end;++d){
        if(!(weekdays&(1<<weekday(d))))continue;
        if(leave.count(d)){++plan.skipped;continue;}
        Event entry=paidLeave(d,kind,s);
        auto shifts=work.find(d);
        if(shifts!=work.end()){
            ++plan.workDays;
            if(!replaceWork){++plan.skipped;continue;}
            for(auto shift:shifts->second)if(!shift->note.empty()){
                if(!entry.note.empty())entry.note+=" · ";
                entry.note+=shift->note;
            }
        }
        if(!entry.error().empty()){++plan.skipped;continue;}
        if(shifts!=work.end()){
            plan.replaceDays.insert(d);
            for(auto shift:shifts->second)plan.replaced.add(*shift);
        }
        plan.add.push_back(std::move(entry));
    }
    return plan;
}
} // namespace z
