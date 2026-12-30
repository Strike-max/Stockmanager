#include <stdio.h>
#include "products.h"

static void read_row(sqlite3_stmt *st, Product *p)
{
    p->id          = sqlite3_column_int64(st, 0);
    p->category_id = sqlite3_column_int64(st, 1);
    snprintf(p->name, sizeof p->name, "%s", (const char *)sqlite3_column_text(st, 2));
    p->sale_price  = sqlite3_column_int64(st, 3);
    p->min_stock   = sqlite3_column_int(st, 4);
    p->active      = sqlite3_column_int(st, 5);
}

int product_add(sqlite3 *db, const Product *p, int64_t *new_id)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "INSERT INTO products(category_id,name,sale_price,min_stock) VALUES (?1,?2,?3,?4);", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, p->category_id);
    sqlite3_bind_text(st, 2, p->name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(st, 3, p->sale_price);
    sqlite3_bind_int(st, 4, p->min_stock);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && new_id) *new_id = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(st);
    return rc;
}

int product_update(sqlite3 *db, const Product *p)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "UPDATE products SET category_id=?2, name=?3, sale_price=?4, min_stock=?5 WHERE id=?1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, p->id);
    sqlite3_bind_int64(st, 2, p->category_id);
    sqlite3_bind_text(st, 3, p->name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(st, 4, p->sale_price);
    sqlite3_bind_int(st, 5, p->min_stock);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && sqlite3_changes(db) != 1) rc = SQLITE_NOTFOUND;
    sqlite3_finalize(st);
    return rc;
}

int product_get(sqlite3 *db, int64_t id, Product *out)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "SELECT id, category_id, name, sale_price, min_stock, active FROM products WHERE id = ?1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, id);
    rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) { read_row(st, out); rc = SQLITE_OK; }
    else if (rc == SQLITE_DONE) rc = SQLITE_NOTFOUND;
    sqlite3_finalize(st);
    return rc;
}

int product_search(sqlite3 *db, const char *text, ProductCallback cb, void *ctx)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "SELECT id, category_id, name, sale_price, min_stock, active FROM products "
        "WHERE name LIKE '%'||?1||'%' ORDER BY name;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_text(st, 1, text, -1, SQLITE_TRANSIENT);
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        Product p;
        read_row(st, &p);
        cb(&p, ctx);
    }
    sqlite3_finalize(st);
    return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

int product_deactivate(sqlite3 *db, int64_t id)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db, "UPDATE products SET active = 0 WHERE id = ?1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, id);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && sqlite3_changes(db) != 1) rc = SQLITE_NOTFOUND;
    sqlite3_finalize(st);
    return rc;
}
