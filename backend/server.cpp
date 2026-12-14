#include "httplib.h"
#include <sqlite3.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include <mutex>
#include <sstream>

struct Patient {
    int id{};
    std::string name, diagnosis, note;
    int age{}, severity{}, bed{};
};

class HospitalStore {
    sqlite3* db{};
    std::mutex mutex;

    static int execCallback(void*, int, char**, char**) { return 0; }

    void execute(const char* sql) {
        char* error = nullptr;
        if (sqlite3_exec(db, sql, execCallback, nullptr, &error) != SQLITE_OK) {
            std::string message = error ? error : "SQLite error";
            sqlite3_free(error);
            throw std::runtime_error(message);
        }
    }

public:
    HospitalStore() {
        if (sqlite3_open("hospital.db", &db) != SQLITE_OK)
            throw std::runtime_error("Could not open hospital.db");
        execute("PRAGMA foreign_keys = ON;");
        execute("CREATE TABLE IF NOT EXISTS patients ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "name TEXT NOT NULL, age INTEGER NOT NULL,"
                "diagnosis TEXT NOT NULL, type TEXT NOT NULL,"
                "severity INTEGER NOT NULL DEFAULT 0,"
                "status TEXT NOT NULL DEFAULT 'waiting',"
                "bed INTEGER UNIQUE, note TEXT NOT NULL DEFAULT '')");
        execute("CREATE TABLE IF NOT EXISTS note_history ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "patient_id INTEGER NOT NULL, old_note TEXT NOT NULL,"
                "created_at TEXT DEFAULT CURRENT_TIMESTAMP)");
    }

    ~HospitalStore() { if (db) sqlite3_close(db); }

    static std::string column(sqlite3_stmt* s, int i) {
        const unsigned char* v = sqlite3_column_text(s, i);
        return v ? reinterpret_cast<const char*>(v) : "";
    }

    std::vector<Patient> list(const std::string& type, const std::string& status) {
        std::lock_guard<std::mutex> lock(mutex);
        std::string sql = "SELECT id,name,age,diagnosis,severity,bed,note FROM patients WHERE type=? AND status=? ORDER BY ";
        sql += (type == "emergency" ? "severity DESC, id ASC" : "id ASC");
        sqlite3_stmt* s{};
        sqlite3_prepare_v2(db, sql.c_str(), -1, &s, nullptr);
        sqlite3_bind_text(s, 1, type.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(s, 2, status.c_str(), -1, SQLITE_TRANSIENT);
        std::vector<Patient> out;
        while (sqlite3_step(s) == SQLITE_ROW) {
            Patient p;
            p.id=sqlite3_column_int(s,0); p.name=column(s,1); p.age=sqlite3_column_int(s,2);
            p.diagnosis=column(s,3); p.severity=sqlite3_column_int(s,4);
            p.bed=sqlite3_column_int(s,5); p.note=column(s,6); out.push_back(p);
        }
        sqlite3_finalize(s);
        return out;
    }

    int add(const std::string& name, int age, const std::string& diagnosis,
            const std::string& type, int severity) {
        std::lock_guard<std::mutex> lock(mutex);
        sqlite3_stmt* s{};
        sqlite3_prepare_v2(db, "INSERT INTO patients(name,age,diagnosis,type,severity) VALUES(?,?,?,?,?)",-1,&s,nullptr);
        sqlite3_bind_text(s,1,name.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int(s,2,age);
        sqlite3_bind_text(s,3,diagnosis.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_text(s,4,type.c_str(),-1,SQLITE_TRANSIENT);
        sqlite3_bind_int(s,5,severity);
        if(sqlite3_step(s)!=SQLITE_DONE){sqlite3_finalize(s);throw std::runtime_error(sqlite3_errmsg(db));}
        int id=(int)sqlite3_last_insert_rowid(db); sqlite3_finalize(s); return id;
    }

    Patient callNext() {
        std::lock_guard<std::mutex> lock(mutex);
        sqlite3_stmt* s{};
        const char* q="SELECT id,name,age,diagnosis,severity,bed,note FROM patients "
                      "WHERE status='waiting' ORDER BY CASE type WHEN 'emergency' THEN 0 ELSE 1 END, "
                      "CASE WHEN type='emergency' THEN severity END DESC, id ASC LIMIT 1";
        sqlite3_prepare_v2(db,q,-1,&s,nullptr);
        if(sqlite3_step(s)!=SQLITE_ROW){sqlite3_finalize(s);throw std::runtime_error("No patients are waiting");}
        Patient p; p.id=sqlite3_column_int(s,0);p.name=column(s,1);p.age=sqlite3_column_int(s,2);
        p.diagnosis=column(s,3);p.severity=sqlite3_column_int(s,4);p.bed=sqlite3_column_int(s,5);p.note=column(s,6);
        sqlite3_finalize(s);
        sqlite3_prepare_v2(db,"UPDATE patients SET status='called' WHERE id=?",-1,&s,nullptr);
        sqlite3_bind_int(s,1,p.id);sqlite3_step(s);sqlite3_finalize(s);return p;
    }

    void admit(int id,int bed) {
        std::lock_guard<std::mutex> lock(mutex);
        sqlite3_stmt* s{};
        sqlite3_prepare_v2(db,"UPDATE patients SET status='admitted',bed=? WHERE id=? AND status='called'",-1,&s,nullptr);
        sqlite3_bind_int(s,1,bed);sqlite3_bind_int(s,2,id);
        int rc=sqlite3_step(s);int changed=sqlite3_changes(db);sqlite3_finalize(s);
        if(rc!=SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
        if(!changed) throw std::runtime_error("Patient must be called first; bed may already be occupied.");
    }

    void updateNote(int id,const std::string& note) {
        std::lock_guard<std::mutex> lock(mutex);
        sqlite3_stmt *s{};
        sqlite3_prepare_v2(db,"INSERT INTO note_history(patient_id,old_note) SELECT id,note FROM patients WHERE id=? AND status='admitted'",-1,&s,nullptr);
        sqlite3_bind_int(s,1,id);sqlite3_step(s);int saved=sqlite3_changes(db);sqlite3_finalize(s);
        if(!saved) throw std::runtime_error("Admitted patient not found");
        sqlite3_prepare_v2(db,"UPDATE patients SET note=? WHERE id=?",-1,&s,nullptr);
        sqlite3_bind_text(s,1,note.c_str(),-1,SQLITE_TRANSIENT);sqlite3_bind_int(s,2,id);sqlite3_step(s);sqlite3_finalize(s);
    }

    void undo() {
        std::lock_guard<std::mutex> lock(mutex);
        sqlite3_stmt* s{};
        sqlite3_prepare_v2(db,"SELECT id,patient_id,old_note FROM note_history ORDER BY id DESC LIMIT 1",-1,&s,nullptr);
        if(sqlite3_step(s)!=SQLITE_ROW){sqlite3_finalize(s);throw std::runtime_error("No note update to undo");}
        int hid=sqlite3_column_int(s,0),pid=sqlite3_column_int(s,1);std::string old=column(s,2);sqlite3_finalize(s);
        sqlite3_prepare_v2(db,"UPDATE patients SET note=? WHERE id=? AND status='admitted'",-1,&s,nullptr);
        sqlite3_bind_text(s,1,old.c_str(),-1,SQLITE_TRANSIENT);sqlite3_bind_int(s,2,pid);sqlite3_step(s);int changed=sqlite3_changes(db);sqlite3_finalize(s);
        sqlite3_prepare_v2(db,"DELETE FROM note_history WHERE id=?",-1,&s,nullptr);sqlite3_bind_int(s,1,hid);sqlite3_step(s);sqlite3_finalize(s);
        if(!changed) throw std::runtime_error("Patient is no longer admitted");
    }

    void discharge(int id) {
        std::lock_guard<std::mutex> lock(mutex);
        sqlite3_stmt* s{};sqlite3_prepare_v2(db,"UPDATE patients SET status='discharged',bed=NULL WHERE id=? AND status='admitted'",-1,&s,nullptr);
        sqlite3_bind_int(s,1,id);sqlite3_step(s);int changed=sqlite3_changes(db);sqlite3_finalize(s);
        if(!changed) throw std::runtime_error("Admitted patient not found");
    }
};

static std::string jsonEscape(const std::string& s) {
    std::string o;
    for(char c:s){if(c=='"'||c=='\\')o+='\\';if(c=='\n')o+="\\n";else o+=c;}
    return o;
}
static std::string patientsJson(const std::vector<Patient>& ps) {
    std::ostringstream o;o<<"[";
    for(size_t i=0;i<ps.size();++i){const auto&p=ps[i];if(i)o<<",";
        o<<"{\"id\":"<<p.id<<",\"name\":\""<<jsonEscape(p.name)<<"\",\"age\":"<<p.age
         <<",\"diagnosis\":\""<<jsonEscape(p.diagnosis)<<"\",\"severity\":"<<p.severity
         <<",\"bed\":"<<p.bed<<",\"note\":\""<<jsonEscape(p.note)<<"\"}";
    }o<<"]";return o.str();
}
static int number(const httplib::Request& r,const char* key,int fallback=0){try{return r.has_param(key)?std::stoi(r.get_param_value(key)):fallback;}catch(...){return fallback;}}
static std::string param(const httplib::Request&r,const char*k){return r.has_param(k)?r.get_param_value(k):"";}

int main() {
    try {
        HospitalStore store;
        httplib::Server server;
        server.set_default_headers({{"Access-Control-Allow-Origin", "*"}});
        server.Get("/api/health",[](const auto&,auto&res){res.set_content("{\"status\":\"ok\"}","application/json");});
        server.Get(R"(/api/patients/(emergency|opd|ward))",[&](const auto&req,auto&res){
            std::string kind=req.matches[1];
            std::string type=kind=="ward"?"emergency":kind;
            std::string status=kind=="ward"?"admitted":"waiting";
            auto a=store.list(type,status);
            if(kind=="ward"){auto b=store.list("opd","admitted");a.insert(a.end(),b.begin(),b.end());}
            res.set_content(patientsJson(a),"application/json");
        });
        server.Post("/api/patients",[&](const auto&req,auto&res){
            try{
                auto name=param(req,"name"),diag=param(req,"diagnosis"),type=param(req,"type");
                int age=number(req,"age"),sev=number(req,"severity");
                if(name.empty()||diag.empty()||age<1||age>120||(type!="emergency"&&type!="opd")||(type=="emergency"&&(sev<1||sev>10)))throw std::runtime_error("Invalid patient details");
                int id=store.add(name,age,diag,type,sev);
                res.set_content("{\"id\":"+std::to_string(id)+"}","application/json");
            }catch(const std::exception&e){res.status=400;res.set_content(std::string("{\"error\":\"")+jsonEscape(e.what())+"\"}","application/json");}
        });
        server.Post("/api/call-next",[&](const auto&,auto&res){try{auto p=store.callNext();res.set_content(patientsJson({p}),"application/json");}catch(const std::exception&e){res.status=400;res.set_content(std::string("{\"error\":\"")+jsonEscape(e.what())+"\"}","application/json");}});
        server.Post("/api/admit",[&](const auto&r,auto&res){try{store.admit(number(r,"id"),number(r,"bed"));res.set_content("{\"ok\":true}","application/json");}catch(const std::exception&e){res.status=400;res.set_content(std::string("{\"error\":\"")+jsonEscape(e.what())+"\"}","application/json");}});
        server.Post("/api/note",[&](const auto&r,auto&res){try{store.updateNote(number(r,"id"),param(r,"note"));res.set_content("{\"ok\":true}","application/json");}catch(const std::exception&e){res.status=400;res.set_content(std::string("{\"error\":\"")+jsonEscape(e.what())+"\"}","application/json");}});
        server.Post("/api/undo",[&](const auto&,auto&res){try{store.undo();res.set_content("{\"ok\":true}","application/json");}catch(const std::exception&e){res.status=400;res.set_content(std::string("{\"error\":\"")+jsonEscape(e.what())+"\"}","application/json");}});
        server.Post("/api/discharge",[&](const auto&r,auto&res){try{store.discharge(number(r,"id"));res.set_content("{\"ok\":true}","application/json");}catch(const std::exception&e){res.status=400;res.set_content(std::string("{\"error\":\"")+jsonEscape(e.what())+"\"}","application/json");}});
        std::cout<<"Hospital API running at http://localhost:8080\n";
        server.listen("0.0.0.0",8080);
    } catch(const std::exception&e){std::cerr<<"Startup error: "<<e.what()<<"\n";return 1;}
}
