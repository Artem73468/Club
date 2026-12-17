#include "club.hpp"
#include <iostream>
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#endif

string ask(string label) {
    cout<<label<<"> ";
    string s;
    if(!getline(cin,s)) exit(0);
    return s;
}
void show(string header, const Rows& rows) {
    cout<<"\n"<<header<<"\n";
    if(rows.empty()) cout<<"Нет записей\n";
    for(auto& row:rows) {
        for(auto& field:row) cout<<field<<"   ";
        cout<<"\n";
    }
}
void registration(Club& club) {
    string name=ask("ФИО"), phone=ask("Телефон"), login=ask("Логин");
    club.enroll(name,phone,login,ask("Пароль"));
    cout<<"Клиент зарегистрирован\n";
}
void profile(Club& club,string id) {
    show("№ абонемента / Тариф / С / По / Остаток / Статус",club.cards(id));
    show("Время / Тариф / № абонемента / Сотрудник",club.history(id));
}
void session(Club& club,User user) {
    if(user.role=="client") {
        profile(club,user.client);
        return;
    }
    bool admin=user.role=="admin";
    while(true) try {
        if(admin) cout<<"\n1 Поиск   2 Карточка   3 Добавить клиента   4 Изменить\n"
                        "5 Выдать абонемент   6 Отметить вход\n";
        string op=ask("7 Статистика   0 Выйти\n");
        if(op=="0") return;
        if(op=="7") {
            show("Клиенты / Абонементы / Активные / Визиты",club.totals());
            show("Дата / Визиты / Уникальные клиенты",club.daily());
        } else if(!admin) cout<<"Нет доступа\n";
        else if(op=="1") show("ID / Имя / Телефон",club.search(ask("Имя или телефон, Enter — все")));
        else if(op=="2") profile(club,ask("ID клиента"));
        else if(op=="3") registration(club);
        else if(op=="4") {
            string id=ask("ID клиента"), name=ask("ФИО");
            club.edit(id,name,ask("Телефон"));
            cout<<"Данные обновлены\n";
        } else if(op=="5") {
            string id=ask("ID клиента");
            show("№ / Тариф / Дни / Лимит",club.plans());
            club.issue(id,ask("№ тарифа"));
            profile(club,id);
        } else if(op=="6") {
            club.visit(ask("№ абонемента"),user.id);
            cout<<"Вход зарегистрирован\n";
        } else cout<<"Неизвестный пункт\n";
    } catch(const exception& e) { cout<<"Ошибка: "<<e.what()<<"\n"; }
}
int main() try {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    ifstream file("sql/schema.sql");
    if(!file) throw runtime_error("Запустите из папки Club");
    Club club(string{istreambuf_iterator<char>(file),{}});
    while(true) try {
        string op=ask("\nКЛУБ   1 Войти   2 Регистрация   0 Завершить\n");
        if(op=="0") return 0;
        if(op=="2") registration(club);
        if(op=="1") {
            string login=ask("Логин");
            session(club,club.login(login,ask("Пароль")));
        }
    } catch(const exception& e) { cout<<"Ошибка: "<<e.what()<<"\n"; }
} catch(const exception& e) { cerr<<e.what()<<"\n"; return 1; }
