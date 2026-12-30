#include "sales.h"
#include "inventory.h"
#include "permissions.h"
#include "products.h"

int cart_add(Cart *c, int64_t product_id, int quantity)
{
    if (quantity <= 0) return SQLITE_MISUSE;
    for (int i = 0; i < c->count; i++)
        if (c->lines[i].product_id == product_id) {
            c->lines[i].quantity += quantity;
            return SQLITE_OK;
        }
    if (c->count >= CART_MAX) return SQLITE_FULL;
    c->lines[c->count].product_id = product_id;
    c->lines[c->count].quantity = quantity;
    c->count++;
    return SQLITE_OK;
}

int cart_remove(Cart *c, int64_t product_id)
{
    for (int i = 0; i < c->count; i++)
        if (c->lines[i].product_id == product_id) {
            c->lines[i] = c->lines[--c->count];
            return SQLITE_OK;
        }
    return SQLITE_NOTFOUND;
}

int cart_total(sqlite3 *db, const Cart *c, int64_t *total)
{
    int64_t sum = 0;
    for (int i = 0; i < c->count; i++) {
        Product p;
        int rc = product_get(db, c->lines[i].product_id, &p);
        if (rc != SQLITE_OK) return rc;
        sum += p.sale_price * c->lines[i].quantity;
    }
    *total = sum;
    return SQLITE_OK;
}

/* Enregistre une ligne de vente puis retire le stock. */
static int add_line(sqlite3 *db, int64_t sale, const CartLine *l, int64_t user)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "INSERT INTO sale_items(sale_id,product_id,quantity,unit_price) "
        "SELECT ?1, id, ?3, sale_price FROM products WHERE id=?2 AND active=1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, sale);
    sqlite3_bind_int64(st, 2, l->product_id);
    sqlite3_bind_int(st, 3, l->quantity);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && sqlite3_changes(db) != 1) rc = SQLITE_NOTFOUND;
    sqlite3_finalize(st);
    if (rc != SQLITE_OK) return rc;
    return stock_remove_fefo(db, l->product_id, l->quantity,
                             sqlite3_last_insert_rowid(db), user);
}

static int update_total(sqlite3 *db, int64_t sale, int64_t *total)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "UPDATE sales SET total=(SELECT SUM(quantity*unit_price) FROM sale_items "
        "WHERE sale_id=?1) WHERE id=?1 RETURNING total;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, sale);
    rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        *total = sqlite3_column_int64(st, 0);
        rc = sqlite3_step(st);
    }
    sqlite3_finalize(st);
    return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

int sale_validate(sqlite3 *db, const User *u, const Cart *c,
                  int64_t *sale_id, int64_t *total)
{
    if (!permission_allowed(u, ACTION_SELL)) return SQLITE_AUTH;
    if (c->count <= 0) return SQLITE_MISUSE;

    int rc = db_begin(db);
    if (rc != SQLITE_OK) return rc;

    sqlite3_stmt *st;
    int64_t sale = 0, sum = 0;
    rc = db_prepare(db,
        "INSERT INTO sales(user_id,sale_date,total) "
        "VALUES (?1,date('now','localtime'),0);", &st);
    if (rc == SQLITE_OK) {
        sqlite3_bind_int64(st, 1, u->id);
        rc = db_step_done(db, st);
        sale = sqlite3_last_insert_rowid(db);
        sqlite3_finalize(st);
    }
    for (int i = 0; rc == SQLITE_OK && i < c->count; i++)
        rc = add_line(db, sale, &c->lines[i], u->id);
    if (rc == SQLITE_OK) rc = update_total(db, sale, &sum);
    if (rc == SQLITE_OK) rc = db_commit(db);

    if (rc != SQLITE_OK) { db_rollback(db); return rc; }
    if (sale_id) *sale_id = sale;
    if (total) *total = sum;
    return SQLITE_OK;
}

int sale_history(sqlite3 *db, SaleCallback cb, void *ctx)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "SELECT s.id, s.sale_date, u.username, s.total FROM sales s "
        "JOIN users u ON u.id=s.user_id ORDER BY s.id DESC;", &st);
    if (rc != SQLITE_OK) return rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW)
        cb(sqlite3_column_int64(st, 0), (const char *)sqlite3_column_text(st, 1),
           (const char *)sqlite3_column_text(st, 2), sqlite3_column_int64(st, 3), ctx);
    sqlite3_finalize(st);
    return rc == SQLITE_DONE ? SQLITE_OK : rc;
}
