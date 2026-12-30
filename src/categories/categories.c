#include <stdio.h>
#include "categories.h"

int category_add(sqlite3 *db, const char *name, int64_t *new_id)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db, "INSERT INTO categories(name) VALUES (?1);", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_text(st, 1, name, -1, SQLITE_TRANSIENT);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && new_id) *new_id = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(st);
    return rc;
}

int category_rename(sqlite3 *db, int64_t id, const char *name)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db, "UPDATE categories SET name=?2 WHERE id=?1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, id);
    sqlite3_bind_text(st, 2, name, -1, SQLITE_TRANSIENT);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && sqlite3_changes(db) != 1) rc = SQLITE_NOTFOUND;
    sqlite3_finalize(st);
    return rc;
}

int category_list(sqlite3 *db, CategoryCallback cb, void *ctx)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db, "SELECT id, name FROM categories ORDER BY name;", &st);
    if (rc != SQLITE_OK) return rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        Category c;
        c.id = sqlite3_column_int64(st, 0);
        snprintf(c.name, sizeof c.name, "%s", (const char *)sqlite3_column_text(st, 1));
        cb(&c, ctx);
    }
    sqlite3_finalize(st);
    return rc == SQLITE_DONE ? SQLITE_OK : rc;
}
