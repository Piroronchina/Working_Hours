#pragma once
#include "model.hpp"
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <tuple>

// Small subset of the public SQLite 3 C interface.
extern "C" {
struct sqlite3;
struct sqlite3_stmt;
int sqlite3_open_v2(const char*,sqlite3**,int,const char*);
int sqlite3_close(sqlite3*);
int sqlite3_exec(sqlite3*,const char*,int(*)(void*,int,char**,char**),void*,char**);
const char*sqlite3_errmsg(sqlite3*);
int sqlite3_prepare_v2(sqlite3*,const char*,int,sqlite3_stmt**,const char**);
int sqlite3_step(sqlite3_stmt*);
int sqlite3_bind_int64(sqlite3_stmt*,int,long long);
int sqlite3_bind_text(sqlite3_stmt*,int,const char*,int,void(*)(void*));
long long sqlite3_column_int64(sqlite3_stmt*,int);
const unsigned char*sqlite3_column_text(sqlite3_stmt*,int);
int sqlite3_reset(sqlite3_stmt*);
int sqlite3_finalize(sqlite3_stmt*);
}

namespace z {
struct State {vector<Event> data;Settings settings;};
inline string folder(){
    auto home=std::getenv("HOME");
    auto xdg=std::getenv("XDG_DATA_HOME");
    if((!xdg||*xdg!='/')&&(!home||*home!='/'))throw std::runtime_error(msg::missingHome());
    return (xdg&&*xdg=='/'?string(xdg):string(home)+"/.local/share")+"/zminy";
}
inline void makeDirs(const string& path){
    for(size_t p=0;p<path.size();){
        p=path.find('/',p+1);
        if(mkdir(path.substr(0,p).c_str(),0700)&&errno!=EEXIST)
            throw std::runtime_error(msg::dataFolderError()+path);
    }
}
struct Statement {
    sqlite3_stmt *st=nullptr;
    sqlite3 *db;
    [[noreturn]] void error(){throw std::runtime_error(sqlite3_errmsg(db));}
    Statement(sqlite3 *d,const char*sql):db(d){
        if(sqlite3_prepare_v2(db,sql,-1,&st,nullptr))error();
    }
    Statement(const Statement&)=delete;
    ~Statement(){sqlite3_finalize(st);}
    void bind(int i,int64_t v){if(sqlite3_bind_int64(st,i,v))error();}
    void bind(int i,const string&v){if(sqlite3_bind_text(st,i,v.c_str(),-1,nullptr))error();}
    bool read(){
        auto r=sqlite3_step(st);
        if(r!=100&&r!=101)error();
        return r==100;
    }
    void run(){if(read()||sqlite3_reset(st))error();}
    int64_t number(int i){return sqlite3_column_int64(st,i);}
    string text(int i){auto t=sqlite3_column_text(st,i);return t?reinterpret_cast<const char*>(t):"";}
};
class Storage {
    int lockFile=-1;
    sqlite3* db=nullptr;
    // The original columns store tenths, including a CHECK constraint on overtime.
    // Keep them readable by 1.5 until a value needs the extension tables.
    static constexpr Multiplier tenth=factorScale/10;
    static bool legacy(Multiplier x){return x>=factorScale&&x<=2*factorScale&&x%tenth==0;}
    static int tenths(Multiplier x,int fallback=10){return legacy(x)?int(x/tenth):fallback;}
    static Multiplier fromTenths(int64_t x){return x>=10&&x<=20?x*tenth:0;}
    int dbVersion(){
        Statement q(db,"PRAGMA user_version");
        if(!q.read()||q.number(0)>5)throw std::runtime_error(msg::newerVersion());
        return int(q.number(0));
    }
    void exec(const char*sql){
        if(sqlite3_exec(db,sql,nullptr,nullptr,nullptr))throw std::runtime_error(sqlite3_errmsg(db));
    }
public:
    Storage()=default;
    Storage(const Storage&)=delete;
    string path;
    ~Storage(){
        if(db)sqlite3_close(db);
        if(lockFile>=0)close(lockFile);
    }
    State openDB(const string&dir){
        makeDirs(dir);
        path=dir+"/calendar.sqlite3";
        lockFile=::open((dir+"/calendar.lock").c_str(),O_CREAT|O_RDWR|O_CLOEXEC,0600);
        if(lockFile<0)throw std::runtime_error(msg::folderAccessError()+dir);
        if(flock(lockFile,LOCK_EX|LOCK_NB)!=0)throw std::runtime_error(msg::alreadyOpen());
        if(sqlite3_open_v2(path.c_str(),&db,2|4,nullptr))
            throw std::runtime_error(msg::openError()+path);
        exec("PRAGMA trusted_schema=OFF; PRAGMA synchronous=FULL; PRAGMA foreign_keys=ON;");
        const int schema=dbVersion();
        // Versions 1.0/1.1 stored only PLN. SQLite supplies this column default
        // to existing rows without modifying their amounts or identifiers.
        exec("BEGIN IMMEDIATE;"
             "CREATE TABLE IF NOT EXISTS appearance(singleton INTEGER PRIMARY KEY,dark INTEGER NOT NULL);"
             "CREATE TABLE IF NOT EXISTS localization(singleton INTEGER PRIMARY KEY,language TEXT NOT NULL CHECK(language IN ('uk','en')));"
             "CREATE TABLE IF NOT EXISTS preferences(singleton INTEGER PRIMARY KEY,rate INTEGER,m1 INTEGER,m2 INTEGER,m3 INTEGER,rest INTEGER);"
             "CREATE TABLE IF NOT EXISTS events(id INTEGER PRIMARY KEY,day INTEGER,kind INTEGER,start INTEGER,finish INTEGER,rest INTEGER,rate INTEGER,mult INTEGER,flat INTEGER,paid INTEGER,note TEXT);");
        if(schema<2){
            exec("ALTER TABLE events ADD COLUMN currency TEXT NOT NULL DEFAULT 'PLN';"
                 "ALTER TABLE preferences ADD COLUMN currency TEXT NOT NULL DEFAULT 'PLN';"
                 "PRAGMA user_version=2;");
        }
        // Keep the 1.2/1.3 tables intact. No existing event needs rewriting.
        exec("CREATE TABLE IF NOT EXISTS shift_defaults("
             "singleton INTEGER PRIMARY KEY,from1 INTEGER,to1 INTEGER,from2 INTEGER,to2 INTEGER,"
             "from3 INTEGER,to3 INTEGER,anchor INTEGER,weeks INTEGER,w1 INTEGER,w2 INTEGER,w3 INTEGER);"
             "CREATE TABLE IF NOT EXISTS event_slots(event_id INTEGER PRIMARY KEY,slot INTEGER NOT NULL CHECK(slot BETWEEN 0 AND 2));"
             "CREATE TABLE IF NOT EXISTS event_overtime("
             "event_id INTEGER PRIMARY KEY REFERENCES events(id) ON DELETE CASCADE,"
             "minutes INTEGER NOT NULL CHECK(minutes BETWEEN 1 AND 1439),"
             "multiplier INTEGER NOT NULL CHECK(multiplier BETWEEN 10 AND 20));"
             "CREATE TABLE IF NOT EXISTS preset_factors("
             "singleton INTEGER PRIMARY KEY,m1 INTEGER NOT NULL,m2 INTEGER NOT NULL,m3 INTEGER NOT NULL);"
             "CREATE TABLE IF NOT EXISTS event_factors("
             "event_id INTEGER PRIMARY KEY REFERENCES events(id) ON DELETE CASCADE,"
             "regular INTEGER NOT NULL CHECK(regular>0),extra INTEGER NOT NULL CHECK(extra>0));"
             "CREATE TABLE IF NOT EXISTS leave_defaults("
             "kind INTEGER PRIMARY KEY CHECK(kind IN (3,4)),fixed INTEGER NOT NULL CHECK(fixed IN (0,1)),"
             "value INTEGER NOT NULL CHECK(value>0),currency TEXT NOT NULL);"
             "CREATE TRIGGER IF NOT EXISTS forget_slot_delete AFTER DELETE ON events "
             "BEGIN DELETE FROM event_slots WHERE event_id=OLD.id; END;"
             "CREATE TRIGGER IF NOT EXISTS forget_slot_edit AFTER UPDATE OF start,finish,kind ON events "
             "WHEN OLD.start<>NEW.start OR OLD.finish<>NEW.finish OR OLD.kind<>NEW.kind "
             "BEGIN DELETE FROM event_slots WHERE event_id=OLD.id; END;"
             "COMMIT");
        State s;
        auto &o=s.settings;
        Statement prefs(db,"SELECT rate,m1,m2,m3,rest,currency FROM preferences WHERE singleton=1");
        if(prefs.read()){
            o.rate=prefs.number(0);o.rest=prefs.number(4);o.currency=prefs.text(5);
            Statement factors(db,"SELECT m1,m2,m3 FROM preset_factors WHERE singleton=1");
            bool exact=factors.read();
            for(int i=0;i<3;i++)o.mult[i]=exact?factors.number(i):fromTenths(prefs.number(i+1));
        }
        Statement times(db,"SELECT from1,to1,from2,to2,from3,to3,anchor,weeks,w1,w2,w3 FROM shift_defaults WHERE singleton=1");
        if(times.read()){
            o.cycle.anchor=times.number(6);
            o.cycle.length=times.number(7);
            for(int i=0;i<3;i++){
                o.starts[i]=times.number(2*i);
                o.ends[i]=times.number(2*i+1);
                o.cycle.slots[i]=times.number(8+i);
            }
        }
        Statement leave(db,"SELECT kind,fixed,value,currency FROM leave_defaults");
        while(leave.read()){
            const auto k=leave.number(0);
            if(k<SickLeave||k>Vacation)throw std::runtime_error(msg::badSettings());
            // A pre-1.7 build may have changed the default currency while
            // there were no leave entries. Never reinterpret its minor units.
            if(!leave.number(1)||leave.text(3)==o.currency)
                o.leave[k-SickLeave]={leave.number(1)!=0,leave.number(2)};
        }
        if(!validSettings(o))throw std::runtime_error(msg::badSettings());
        Statement q(db,"SELECT id,day,kind,start,finish,rest,rate,mult,flat,paid,note,currency,coalesce(slot,-1),"
                       "coalesce(o.minutes,0),coalesce(o.multiplier,15),f.event_id,f.regular,f.extra FROM events "
                       "LEFT JOIN event_slots s ON s.event_id=id LEFT JOIN event_overtime o ON o.event_id=id "
                       "LEFT JOIN event_factors f ON f.event_id=id "
                       "ORDER BY day,CASE WHEN kind IN (3,4) THEN -1 ELSE kind END,start,id");
        while(q.read()){
            if(q.number(2)<0||q.number(2)>Vacation)throw std::runtime_error(msg::badType());
            Event e;
            e.id=q.number(0);e.day=q.number(1);e.kind=Kind(q.number(2));
            e.start=q.number(3);e.finish=q.number(4);e.rest=q.number(5);
            e.rate=q.number(6);e.flat=q.number(8);
            e.paid=q.number(9);e.note=q.text(10);e.currency=q.text(11);
            e.slot=q.number(12);
            e.overtime=q.number(13);
            e.mult=q.number(15)?q.number(16):fromTenths(q.number(7));
            e.otMult=q.number(15)?q.number(17):fromTenths(q.number(14));
            if(!e.error().empty()||e.id<=0||e.id>1000000000)throw std::runtime_error(msg::badEntry()+path);
            s.data.push_back(e);
        }
        return s;
    }
    // Keep language outside the undo history and the pay preferences.
    // The added table is also safe for the 1.2 schema.
    Language savedLanguage(){
        Statement q(db,"SELECT language FROM localization WHERE singleton=1");
        return q.read()&&q.text(0)=="en"?Language::English:Language::Ukrainian;
    }
    void setLanguage(Language requested){
        Statement q(db,"INSERT OR REPLACE INTO localization VALUES(1,?)");
        const string code=requested==Language::English?"en":"uk";
        q.bind(1,code);q.run();
    }
    bool darkTheme(){
        Statement q(db,"SELECT dark FROM appearance WHERE singleton=1");
        return q.read()&&q.number(0)==1;
    }
    void setDarkTheme(bool dark){
        Statement q(db,"INSERT OR REPLACE INTO appearance VALUES(1,?)");
        q.bind(1,int(dark));q.run();
    }
    void save(const State&s,const State&before){
        exec("BEGIN IMMEDIATE");
        try{
            Statement pref(db,"INSERT OR REPLACE INTO preferences VALUES(1,?,?,?,?,?,?)");
            auto &o=s.settings;
            if(!validSettings(o))throw std::runtime_error(msg::badSettings());
            pref.bind(1,o.rate);pref.bind(5,o.rest);pref.bind(6,o.currency);
            for(int i=0;i<3;i++)pref.bind(2+i,tenths(o.mult[i]));
            pref.run();
            bool needsExact=!std::all_of(o.mult.begin(),o.mult.end(),legacy);
            if(needsExact){
                Statement factors(db,"INSERT OR REPLACE INTO preset_factors VALUES(1,?,?,?)");
                for(int i=0;i<3;i++)factors.bind(i+1,o.mult[i]);
                factors.run();
            }else exec("DELETE FROM preset_factors");
            Statement times(db,"INSERT OR REPLACE INTO shift_defaults VALUES(1,?,?,?,?,?,?,?,?,?,?,?)");
            for(int i=0;i<3;i++){
                times.bind(1+2*i,o.starts[i]);times.bind(2+2*i,o.ends[i]);
                times.bind(9+i,o.cycle.slots[i]);
            }
            times.bind(7,o.cycle.anchor);times.bind(8,o.cycle.length);
            times.run();
            Statement leave(db,"INSERT OR REPLACE INTO leave_defaults VALUES(?,?,?,?)");
            for(auto k:leaveKinds){
                auto rule=o.leave[k-SickLeave];
                leave.bind(1,k);leave.bind(2,rule.fixed);leave.bind(3,rule.value);leave.bind(4,o.currency);
                leave.run();
            }
            std::map<Id,const Event*> old;
            for(const auto&e:before.data)old.emplace(e.id,&e);
            auto fields=[](const Event&e){return std::tie(e.day,e.kind,e.start,e.finish,e.rest,e.rate,e.mult,e.flat,e.paid,e.note,e.currency,e.slot,e.overtime,e.otMult);};
            Statement remove(db,"DELETE FROM events WHERE id=?");
            Statement setSlot(db,"INSERT OR REPLACE INTO event_slots VALUES(?,?)");
            Statement clearSlot(db,"DELETE FROM event_slots WHERE event_id=?");
            Statement setExtra(db,"INSERT OR REPLACE INTO event_overtime VALUES(?,?,?)");
            Statement clearExtra(db,"DELETE FROM event_overtime WHERE event_id=?");
            Statement setFactors(db,"INSERT OR REPLACE INTO event_factors VALUES(?,?,?)");
            Statement clearFactors(db,"DELETE FROM event_factors WHERE event_id=?");
            bool hasOvertime=false;
            std::set<Day> daysOff,workdays;
            Statement add(db,"INSERT INTO events VALUES(?,?,?,?,?,?,?,?,?,?,?,?)");
            Statement update(db,"UPDATE events SET day=?2,kind=?3,start=?4,finish=?5,rest=?6,rate=?7,mult=?8,flat=?9,paid=?10,note=?11 WHERE id=?1 AND currency=?12");
            for(const auto&e:s.data){
                if(!e.error().empty())throw std::runtime_error(e.error());
                if(isLeave(e.kind)){
                    if(!daysOff.insert(e.day).second||workdays.count(e.day))throw std::runtime_error(msg::occupiedDay());
                }else if(e.kind==Work){
                    if(daysOff.count(e.day))throw std::runtime_error(msg::occupiedDay());
                    workdays.insert(e.day);
                }
                const bool exact=(e.kind==Work||isLeave(e.kind))&&(!legacy(e.mult)||(e.overtime&&!legacy(e.otMult)));
                needsExact|=exact;
                hasOvertime|=e.overtime>0;
                bool exists=false;
                if(auto i=old.find(e.id);i!=old.end()){
                    const Event&was=*i->second;
                    old.erase(i);
                    if(fields(was)==fields(e))continue;
                    if(was.currency!=e.currency)throw std::runtime_error(msg::currencyLocked());
                    exists=true;
                }
                auto&q=exists?update:add;
                q.bind(1,e.id);q.bind(2,e.day);q.bind(3,e.kind);
                q.bind(4,e.start);q.bind(5,e.finish);q.bind(6,e.rest);
                q.bind(7,e.rate);q.bind(8,tenths(e.mult));q.bind(9,e.flat);
                q.bind(10,e.paid);q.bind(11,e.note);q.bind(12,e.currency);q.run();
                if(e.kind==Work&&e.slot>=0){
                    setSlot.bind(1,e.id);setSlot.bind(2,e.slot);setSlot.run();
                }else if(exists){clearSlot.bind(1,e.id);clearSlot.run();}
                if(e.overtime){
                    setExtra.bind(1,e.id);setExtra.bind(2,e.overtime);setExtra.bind(3,tenths(e.otMult,15));setExtra.run();
                }else if(exists){clearExtra.bind(1,e.id);clearExtra.run();}
                if(exact){
                    setFactors.bind(1,e.id);setFactors.bind(2,e.mult);setFactors.bind(3,e.otMult);setFactors.run();
                }else if(exists){clearFactors.bind(1,e.id);clearFactors.run();}
            }
            for(const auto&entry:old){remove.bind(1,entry.first);remove.run();}
            // An old build must refuse a calendar it would calculate incorrectly.
            // Undoing the last custom value makes the file readable in 1.5 again.
            const int prior=dbVersion();
            if(!daysOff.empty()){
                if(prior!=5)exec("PRAGMA user_version=5");
            }else if(needsExact){
                if(prior!=4)exec("PRAGMA user_version=4");
            }else if(prior>3||(hasOvertime&&prior<3))exec("PRAGMA user_version=3");
            exec("COMMIT");
        }catch(...){
            sqlite3_exec(db,"ROLLBACK",nullptr,nullptr,nullptr);throw;
        }
    }
    void backup(const string&file){
        if(access(file.c_str(),F_OK)==0)throw std::runtime_error(msg::backupExists());
        Statement q(db,"VACUUM INTO ?");
        q.bind(1,file);q.run();
    }
};
inline string csvNote(string s){
    if(!s.empty() && string("=+-@\r\t\n").find(s.front())!=string::npos)s.insert(0,"'");
    string result="\"";
    for(char c:s){if(c=='"')result+='"';result+=c;}
    return result+"\"";
}
inline string csv(const State&s,Day d){
    string out=string("\xef\xbb\xbf")+msg::monthCsv();
    for(const auto&e:s.data){
        if(first(e.day)!=first(d))continue;
        out+=iso(e.day)+";"+kindNames[e.kind]+";"+e.currency+";"+unit(e.currency).symbol+";";
        if(e.kind==Work)out+=clock(e.start)+";"+iso(e.endDay())+";"+clock(e.endTime())+";"+
              to_string(e.rest)+";"+to_string(e.mins())+";"+editable(e.rate,e.currency)+";"+editableFactor(e.mult,2)+";";
        else if(isLeave(e.kind)&&!e.flat)
            out+=";;;;0;"+editable(e.rate,e.currency)+";"+editableFactor(e.mult,2)+";";
        else out+=";;;;0;;;";
        out+=editable(e.pay(),e.currency)+";"+(e.paid?msg::yes():msg::no())+";"+csvNote(e.note);
        if(e.kind==Work){
            out+=";"+clock(e.finish)+";"+editable(e.regularPay(),e.currency)+";"+to_string(e.overtime)+";";
            if(e.overtime)out+=editableFactor(e.otMult,2);
            out+=";"+editable(e.overtimePay(),e.currency);
        }else out+=";;;;;";
        out+="\r\n";
    }
    return out;
}
inline void writeNew(const string&file,const string&bytes){
    int fd=::open(file.c_str(),O_WRONLY|O_EXCL|O_CREAT|O_CLOEXEC,0600);
    if(fd<0) throw std::runtime_error(msg::createError());
    size_t i=0;
    while(i<bytes.size()){
        auto n=write(fd,bytes.data()+i,bytes.size()-i);
        if(n<0 && errno==EINTR)continue;
        if(n<=0)break;
        i+=n;
    }
    int error=fsync(fd);
    if(close(fd)!=0||i!=bytes.size()||error){unlink(file.c_str());throw std::runtime_error(msg::writeError());}
}
} // namespace z
