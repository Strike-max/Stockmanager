#include "inventory.h"

/* Exécute une écriture préparée dont les paramètres sont tous des entiers. */
static int run(sqlite3 *db, const char *sql, int n, const int64_t *v)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db, sql, &st);
    if (rc != SQLITE_OK) return rc;
    for (int i = 0; i < n; i++) sqlite3_bind_int64(st, i + 1, v[i]);
    rc = db_step_done(db, st);
    sqlite3_finalize(st);
    return rc;
}

int stock_remove_fefo(sqlite3 *db, int64_t product_id, int quantity,
                      int64_t sale_item_id, int64_t user_id)
{
    if (quantity <= 0) return SQLITE_MISUSE;
    if (sqlite3_get_autocommit(db)) return SQLITE_MISUSE; /* pas de transaction */

    int left = quantity;
    while (left > 0) {
        /* Lot vendable qui périme le plus tôt ; les lots sans date en dernier. */
        sqlite3_stmt *st;
        int rc = db_prepare(db,
            "SELECT id, quantity_remaining FROM batches "
            "WHERE product_id = ?1 AND quantity_remaining > 0 "
            "AND (expiry_date IS NULL OR expiry_date >= date('now','localtime')) "
            "ORDER BY expiry_date IS NULL, expiry_date, id LIMIT 1;", &st);
        if (rc != SQLITE_OK) return rc;
        sqlite3_bind_int64(st, 1, product_id);
        rc = sqlite3_step(st);
        int64_t batch = 0;
        int available = 0;
        if (rc == SQLITE_ROW) {
            batch = sqlite3_column_int64(st, 0);
            available = sqlite3_column_int(st, 1);
        }
        sqlite3_finalize(st);
        if (rc == SQLITE_DONE) return STOCK_INSUFFICIENT;
        if (rc != SQLITE_ROW) return rc;

        int take = left < available ? left : available;
        int64_t consume[] = { take, batch };
        int64_t link[] = { sale_item_id, batch, take };
        int64_t move[] = { batch, user_id, -take };

        rc = run(db, "UPDATE batches SET quantity_remaining = quantity_remaining - ?1 "
                     "WHERE id = ?2;", 2, consume);
        if (rc == SQLITE_OK)
            rc = run(db, "INSERT INTO sale_batch_items(sale_item_id,batch_id,quantity) "
                         "VALUES (?1,?2,?3);", 3, link);
        if (rc == SQLITE_OK)
            rc = run(db, "INSERT INTO stock_movements(batch_id,user_id,type,quantity,movement_date) "
                         "VALUES (?1,?2,'sortie',?3,date('now','localtime'));", 3, move);
        if (rc != SQLITE_OK) return rc;
        left -= take;
    }
    return SQLITE_OK;
}
