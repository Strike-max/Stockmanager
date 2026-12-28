#include <stdio.h>
#include "database.h"
static int report(sqlite3 *db, int rc) {
    if (rc != SQLITE_OK) fprintf(stderr, "SQLite (%d) : %s\n", rc, sqlite3_errmsg(db));
    return rc;
}
int db_open(const char *path, sqlite3 **db) {
    int rc = sqlite3_open_v2(path, db, SQLITE_OPEN_READWRITE, NULL);
    if (rc == SQLITE_OK) {
        sqlite3_busy_timeout(*db, 3000);
        rc = sqlite3_exec(*db, "PRAGMA foreign_keys = ON;", NULL, NULL, NULL);
    }
    if (rc != SQLITE_OK) { report(*db, rc); sqlite3_close(*db); *db = NULL; }
    return rc;
}
void db_close(sqlite3 *db) { if (db) report(db, sqlite3_close(db)); }
int db_exec(sqlite3 *db, const char *sql) { return report(db, sqlite3_exec(db, sql, NULL, NULL, NULL)); }
int db_prepare(sqlite3 *db, const char *sql, sqlite3_stmt **stmt) {
    return report(db, sqlite3_prepare_v2(db, sql, -1, stmt, NULL));
}
int db_step_done(sqlite3 *db, sqlite3_stmt *stmt) {
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_DONE) rc = SQLITE_OK;
    report(db, rc);
    sqlite3_reset(stmt);
    return rc;
}
int db_begin(sqlite3 *db)  { return db_exec(db, "BEGIN IMMEDIATE;"); }
int db_commit(sqlite3 *db) { return db_exec(db, "COMMIT;"); }
void db_rollback(sqlite3 *db) { if (!sqlite3_get_autocommit(db)) db_exec(db, "ROLLBACK;"); }
