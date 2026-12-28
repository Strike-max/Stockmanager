#ifndef DATABASE_H
#define DATABASE_H
#include <sqlite3.h>
/* Sauf mention, les fonctions renvoient SQLITE_OK (0) ou un code d'erreur SQLite. */
int  db_open(const char *path, sqlite3 **db);   /* base existante ; clés étrangères actives */
void db_close(sqlite3 *db);                     /* après sqlite3_finalize de vos requêtes */
int  db_exec(sqlite3 *db, const char *sql);     /* SQL sans paramètre */
int  db_prepare(sqlite3 *db, const char *sql, sqlite3_stmt **stmt); /* à finaliser */
int  db_step_done(sqlite3 *db, sqlite3_stmt *stmt); /* écriture : exécute puis reset */
int  db_begin(sqlite3 *db);
int  db_commit(sqlite3 *db);                    /* en cas d'échec : appeler db_rollback */
void db_rollback(sqlite3 *db);
#endif
