#pragma once
#include "db.hpp"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <regex>

using namespace std;
struct User { string id, role, client; };

inline string hexOf(const unsigned char* bytes, int n) {
    string s;
    for(int i=0;i<n;++i) {
        const char* digits="0123456789abcdef";
        s+=digits[bytes[i]>>4];
        s+=digits[bytes[i]&15];
    }
    return s;
}
inline string hashPassword(const string& password,const string& salt) {
    unsigned char key[32];
    if(!PKCS5_PBKDF2_HMAC(password.data(),password.size(),
        reinterpret_cast<const unsigned char*>(salt.data()),salt.size(),
        210000,EVP_sha256(),32,key)) throw runtime_error("Ошибка хеширования");
    return hexOf(key,32);
}

class Club {
    Database db;
    void account(string login,string password,string role,string client="") {
        if(password.size()<6 || !regex_match(login,regex("[A-Za-z0-9_]{3,30}")))
            throw runtime_error("Логин 3–30 символов (A-Z, a-z, 0-9, _), пароль от 6 байт");
        unsigned char bytes[16];
        if(RAND_bytes(bytes,16)!=1) throw runtime_error("Ошибка генератора");
        string salt=hexOf(bytes,16);
        db.query("INSERT INTO accounts(login,salt,digest,role,client_id) VALUES(?,?,?,?,nullif(?,''))",
                 {login,salt,hashPassword(password,salt),role,client});
    }
    void validate(string name,string phone) {
        if(name.find_first_not_of(" \t")==string::npos || !regex_match(phone,regex("[+]?[0-9]{7,15}")))
            throw runtime_error("Укажите имя и 7–15 цифр телефона");
    }
public:
    Club(const string& schema) {
        db.script(schema);
        if(db.query("SELECT id FROM accounts").empty()) {
            db.script("BEGIN IMMEDIATE");
            account("admin","admin123","admin");
            account("boss","boss123","director");
            db.script("INSERT INTO clients VALUES(1,'Анна Волкова','79000000001'),(2,'Игорь Орлов','79000000002');"
                      "INSERT INTO passes VALUES(1,1,2,date('now','localtime'),date('now','localtime','+29 days')),"
                      "(2,2,1,'2020-01-01','2020-01-01');"
                      "INSERT INTO visits(pass_id,staff_id) VALUES(1,1);");
            account("anna","anna123","client","1");
            account("igor","igor123","client","2");
            db.script("COMMIT");
        }
    }
    User login(string name,string password) {
        auto r=db.query("SELECT id,role,client_id,salt,digest FROM accounts WHERE login=?",{name});
        if(r.empty() || hashPassword(password,r[0][3])!=r[0][4])
            throw runtime_error("Проверьте логин и пароль");
        return {r[0][0],r[0][1],r[0][2]};
    }
    void enroll(string name,string phone,string login,string password) {
        validate(name,phone);
        db.script("BEGIN IMMEDIATE");
        try {
            db.query("INSERT INTO clients(name,phone) VALUES(?,?)",{name,phone});
            account(login,password,"client",db.query("SELECT last_insert_rowid()")[0][0]);
            db.script("COMMIT");
        } catch(...) { db.script("ROLLBACK"); throw; }
    }
    Rows search(string term) {
        auto rows=db.query("SELECT id,name,phone FROM clients ORDER BY name");
        Rows result;
        for(auto& row:rows)
            if(row[0]==term || row[1].find(term)!=string::npos || row[2].find(term)!=string::npos)
                result.push_back(row);
        return result;
    }
    void edit(string id,string name,string phone) {
        validate(name,phone);
        db.query("UPDATE clients SET name=?, phone=? WHERE id=?",{name,phone,id});
        if(db.query("SELECT changes()")[0][0]=="0") throw runtime_error("Клиент не найден");
    }
    Rows plans() { return db.query("SELECT * FROM plans"); }
    void issue(string client,string plan) {
        db.query("INSERT INTO passes(client_id,plan_id,starts,ends) "
                 "SELECT ?,id,date('now','localtime'),date('now','localtime','+'||(days-1)||' days') "
                 "FROM plans WHERE id=?",{client,plan});
        if(db.query("SELECT changes()")[0][0]=="0") throw runtime_error("Тариф не найден");
    }
    Rows cards(string client) {
        return db.query("SELECT id,title,starts,ends,remaining,state FROM balance WHERE client_id=? ORDER BY id DESC",{client});
    }
    Rows history(string client) {
        return db.query("SELECT v.stamp,b.title,b.id,a.login FROM visits v JOIN balance b ON b.id=v.pass_id "
                        "JOIN accounts a ON a.id=v.staff_id WHERE b.client_id=? ORDER BY v.id DESC",{client});
    }
    void visit(string pass,string staff) {
        db.query("INSERT INTO visits(pass_id,staff_id) VALUES(?,?)",{pass,staff});
    }
    Rows totals() {
        return db.query("SELECT (SELECT count(*) FROM clients),(SELECT count(*) FROM passes),"
                        "(SELECT count(*) FROM balance WHERE state='Активен'),count(*) FROM visits");
    }
    Rows daily() {
        return db.query("SELECT date(stamp),count(*),count(DISTINCT client_id) FROM visits "
                        "JOIN passes ON passes.id=visits.pass_id GROUP BY 1 ORDER BY 1 DESC");
    }
};
