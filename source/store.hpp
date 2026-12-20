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
        int schema=0;
        {Statement version(db,"PRAGMA user_version");
         if(!version.read()||version.number(0)>3)throw std::runtime_error(msg::newerVersion());
         schema=version.number(0);}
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
            for(int i=0;i<3;i++)o.mult[i]=prefs.number(i+1);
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
        if(!validSettings(o))throw std::runtime_error(msg::badSettings());
        Statement q(db,"SELECT id,day,kind,start,finish,rest,rate,mult,flat,paid,note,currency,coalesce(slot,-1),"
                       "coalesce(o.minutes,0),coalesce(o.multiplier,15) FROM events "
                       "LEFT JOIN event_slots s ON s.event_id=id LEFT JOIN event_overtime o ON o.event_id=id "
                       "ORDER BY day,kind,start,id");
        while(q.read()){
            if(q.number(2)<0||q.number(2)>2)throw std::runtime_error(msg::badType());
            Event e;
            e.id=q.number(0);e.day=q.number(1);e.kind=Kind(q.number(2));
            e.start=q.number(3);e.finish=q.number(4);e.rest=q.number(5);
            e.rate=q.number(6);e.mult=q.number(7);e.flat=q.number(8);
            e.paid=q.number(9);e.note=q.text(10);e.currency=q.text(11);
            e.slot=q.number(12);
            e.overtime=q.number(13);e.otMult=q.number(14);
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
            for(int i=0;i<3;i++)pref.bind(2+i,o.mult[i]);
            pref.run();
            Statement times(db,"INSERT OR REPLACE INTO shift_defaults VALUES(1,?,?,?,?,?,?,?,?,?,?,?)");
            for(int i=0;i<3;i++){
                times.bind(1+2*i,o.starts[i]);times.bind(2+2*i,o.ends[i]);
                times.bind(9+i,o.cycle.slots[i]);
            }
            times.bind(7,o.cycle.anchor);times.bind(8,o.cycle.length);
            times.run();
            std::map<Id,const Event*> old;
            for(const auto&e:before.data)old.emplace(e.id,&e);
            auto fields=[](const Event&e){return std::tie(e.day,e.kind,e.start,e.finish,e.rest,e.rate,e.mult,e.flat,e.paid,e.note,e.currency,e.slot,e.overtime,e.otMult);};
            Statement remove(db,"DELETE FROM events WHERE id=?");
            Statement setSlot(db,"INSERT OR REPLACE INTO event_slots VALUES(?,?)");
            Statement clearSlot(db,"DELETE FROM event_slots WHERE event_id=?");
            Statement setExtra(db,"INSERT OR REPLACE INTO event_overtime VALUES(?,?,?)");
            Statement clearExtra(db,"DELETE FROM event_overtime WHERE event_id=?");
            bool wroteOvertime=false;
            Statement add(db,"INSERT INTO events VALUES(?,?,?,?,?,?,?,?,?,?,?,?)");
            Statement update(db,"UPDATE events SET day=?2,kind=?3,start=?4,finish=?5,rest=?6,rate=?7,mult=?8,flat=?9,paid=?10,note=?11 WHERE id=?1 AND currency=?12");
            for(const auto&e:s.data){
                if(!e.error().empty())throw std::runtime_error(e.error());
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
                q.bind(7,e.rate);q.bind(8,e.mult);q.bind(9,e.flat);
                q.bind(10,e.paid);q.bind(11,e.note);q.bind(12,e.currency);q.run();
                if(e.kind==Work&&e.slot>=0){
                    setSlot.bind(1,e.id);setSlot.bind(2,e.slot);setSlot.run();
                }else if(exists){clearSlot.bind(1,e.id);clearSlot.run();}
                if(e.overtime){
                    setExtra.bind(1,e.id);setExtra.bind(2,e.overtime);setExtra.bind(3,e.otMult);setExtra.run();
                    wroteOvertime=true;
                }else if(exists){clearExtra.bind(1,e.id);clearExtra.run();}
            }
            for(const auto&entry:old){remove.bind(1,entry.first);remove.run();}
            // Only require 1.5 after saving overtime. Earlier versions would undercount pay.
            if(wroteOvertime)exec("PRAGMA user_version=3");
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
              to_string(e.rest)+";"+to_string(e.mins())+";"+editable(e.rate,e.currency)+";"+to_string(e.mult/10)+decimalPoint()+to_string(e.mult%10)+"0;";
        else out+=";;;;0;;;";
        out+=editable(e.pay(),e.currency)+";"+(e.paid?msg::yes():msg::no())+";"+csvNote(e.note);
        if(e.kind==Work){
            out+=";"+clock(e.finish)+";"+editable(e.regularPay(),e.currency)+";"+to_string(e.overtime)+";";
            if(e.overtime)out+=to_string(e.otMult/10)+decimalPoint()+to_string(e.otMult%10)+"0";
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
