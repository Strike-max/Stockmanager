#include <assert.h>
#include <stdio.h>
#include "database.h"
int main(void) {
    sqlite3 *db;
    sqlite3_stmt *s;
    assert(db_open("stockmanager.db", &db) == SQLITE_OK);
    assert(db_begin(db) == SQLITE_OK);
    assert(db_prepare(db, "INSERT INTO categories(name) VALUES (?1);", &s) == SQLITE_OK);
    sqlite3_bind_text(s, 1, "Test temporaire", -1, SQLITE_STATIC);
    assert(db_step_done(db, s) == SQLITE_OK);
    assert(db_step_done(db, s) != SQLITE_OK); /* doublon refusé (message attendu) */
    sqlite3_finalize(s);
    db_rollback(db);                          /* la base reste inchangée */
    db_close(db);
    puts("OK : database.c fonctionne");
    return 0;
}
