PRAGMA foreign_keys=ON;
BEGIN IMMEDIATE;
CREATE TABLE IF NOT EXISTS clients(
 id INTEGER PRIMARY KEY, name TEXT NOT NULL, phone TEXT UNIQUE NOT NULL);
CREATE TABLE IF NOT EXISTS accounts(
 id INTEGER PRIMARY KEY, login TEXT UNIQUE NOT NULL, salt TEXT NOT NULL, digest TEXT NOT NULL,
 role TEXT NOT NULL CHECK(role IN ('admin','director','client')),
 client_id INTEGER UNIQUE REFERENCES clients,
 CHECK((role='client')=(client_id IS NOT NULL)));
CREATE TABLE IF NOT EXISTS plans(
 id INTEGER PRIMARY KEY, title TEXT UNIQUE NOT NULL,
 days INTEGER NOT NULL CHECK(days>0), quota INTEGER CHECK(quota>0));
CREATE TABLE IF NOT EXISTS passes(
 id INTEGER PRIMARY KEY, client_id INTEGER NOT NULL REFERENCES clients,
 plan_id INTEGER NOT NULL REFERENCES plans, starts TEXT NOT NULL, ends TEXT NOT NULL,
 CHECK(ends>=starts));
CREATE TABLE IF NOT EXISTS visits(
 id INTEGER PRIMARY KEY, pass_id INTEGER NOT NULL REFERENCES passes,
 staff_id INTEGER NOT NULL REFERENCES accounts,
 stamp TEXT NOT NULL DEFAULT (datetime('now','localtime')));
CREATE INDEX IF NOT EXISTS by_pass ON visits(pass_id,stamp);
CREATE VIEW IF NOT EXISTS balance AS
 SELECT p.id,p.client_id,t.title,p.starts,p.ends,t.quota-count(v.id) AS remaining,
 CASE WHEN date('now','localtime')<p.starts THEN 'Ожидает'
 WHEN date('now','localtime')>p.ends THEN 'Истёк'
 WHEN count(v.id)>=t.quota THEN 'Исчерпан' ELSE 'Активен' END AS state
 FROM passes p JOIN plans t ON t.id=p.plan_id LEFT JOIN visits v ON v.pass_id=p.id
 GROUP BY p.id;
CREATE TRIGGER IF NOT EXISTS admit BEFORE INSERT ON visits BEGIN
 SELECT CASE WHEN NOT EXISTS(SELECT 1 FROM accounts WHERE id=new.staff_id AND role='admin')
 THEN RAISE(ABORT,'Нужен администратор') END;
 SELECT CASE WHEN NOT EXISTS(SELECT 1 FROM balance WHERE id=new.pass_id AND state='Активен')
 THEN RAISE(ABORT,'Нет действующего абонемента с таким номером') END;
END;
INSERT OR IGNORE INTO plans VALUES(1,'Пробный',1,1),(2,'Старт',30,8),(3,'Свободный',30,NULL);
COMMIT;
