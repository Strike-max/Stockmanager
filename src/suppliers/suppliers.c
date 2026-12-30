#include <stdio.h>
#include "suppliers.h"

/* Remplit ?1 (nom), ?2 (téléphone), ?3 (adresse). */
static void bind_supplier(sqlite3_stmt *st, const Supplier *s)
{
    sqlite3_bind_text(st, 1, s->name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, s->phone, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 3, s->address, -1, SQLITE_TRANSIENT);
}

/* Copie une colonne texte ; une valeur NULL devient un texte vide. */
static void copy_text(sqlite3_stmt *st, int col, char *dest, size_t size)
{
    const unsigned char *t = sqlite3_column_text(st, col);
    snprintf(dest, size, "%s", t ? (const char *)t : "");
}

int supplier_add(sqlite3 *db, const Supplier *s, int64_t *new_id)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "INSERT INTO suppliers(name,phone,address) VALUES (?1,?2,?3);", &st);
    if (rc != SQLITE_OK) return rc;
    bind_supplier(st, s);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && new_id) *new_id = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(st);
    return rc;
}

int supplier_update(sqlite3 *db, const Supplier *s)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "UPDATE suppliers SET name=?1, phone=?2, address=?3 WHERE id=?4;", &st);
    if (rc != SQLITE_OK) return rc;
    bind_supplier(st, s);
    sqlite3_bind_int64(st, 4, s->id);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && sqlite3_changes(db) != 1) rc = SQLITE_NOTFOUND;
    sqlite3_finalize(st);
    return rc;
}

int supplier_search(sqlite3 *db, const char *text, SupplierCallback cb, void *ctx)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "SELECT id, name, phone, address FROM suppliers "
        "WHERE name LIKE '%'||?1||'%' ORDER BY name;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_text(st, 1, text, -1, SQLITE_TRANSIENT);
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        Supplier s;
        s.id = sqlite3_column_int64(st, 0);
        copy_text(st, 1, s.name, sizeof s.name);
        copy_text(st, 2, s.phone, sizeof s.phone);
        copy_text(st, 3, s.address, sizeof s.address);
        cb(&s, ctx);
    }
    sqlite3_finalize(st);
    return rc == SQLITE_DONE ? SQLITE_OK : rc;
}
