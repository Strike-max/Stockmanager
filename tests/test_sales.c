#include <stdio.h>
#include "sales.h"
#include "inventory.h"

#define CHECK(c) do { if (!(c)) { printf("ECHEC ligne %d\n", __LINE__); return 1; } } while (0)

static int64_t value(sqlite3 *db, const char *sql)
{
    sqlite3_stmt *st;
    int64_t v = -1;
    if (db_prepare(db, sql, &st) != SQLITE_OK) return v;
    if (sqlite3_step(st) == SQLITE_ROW) v = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return v;
}

int main(void)
{
    sqlite3 *db;
    static char sql[20000];
    FILE *f = fopen("database/schema.sql", "rb");
    CHECK(f);
    sql[fread(sql, 1, sizeof sql - 1, f)] = '\0';
    fclose(f);
    CHECK(db_open(":memory:", &db) == SQLITE_OK);
    CHECK(db_exec(db, sql) == SQLITE_OK);
    /* Lot 1 sans date, lot 2 lointain, lot 3 proche, lot 4 périmé. */
    CHECK(db_exec(db,
        "INSERT INTO users VALUES(1,'paul','!','vendeur',1);"
        "INSERT INTO categories VALUES(1,'Boissons');"
        "INSERT INTO products VALUES(1,1,'Jus',500,2,1);"
        "INSERT INTO batches VALUES(1,1,NULL,5,NULL),(2,1,NULL,5,'2999-12-31'),"
        "(3,1,NULL,3,'2998-01-01'),(4,1,NULL,9,'2000-01-01');"
        "INSERT INTO stock_movements(batch_id,user_id,type,quantity,movement_date) "
        "SELECT id,1,'entree',quantity_remaining,date('now') FROM batches;") == SQLITE_OK);

    User u = {1, "paul", "vendeur"};
    Cart c = {0};
    int64_t id = 0, total = 0;

    CHECK(cart_add(&c, 1, 4) == SQLITE_OK);
    CHECK(cart_total(db, &c, &total) == SQLITE_OK && total == 2000);
    CHECK(sale_validate(db, &u, &c, &id, &total) == SQLITE_OK && total == 2000);
    CHECK(value(db, "SELECT quantity_remaining FROM batches WHERE id=3") == 0);
    CHECK(value(db, "SELECT quantity_remaining FROM batches WHERE id=2") == 4);
    CHECK(value(db, "SELECT quantity_remaining FROM batches WHERE id=1") == 5);

    /* 9 vendables : en demander 10 ne doit rien enregistrer. */
    Cart big = {0};
    cart_add(&big, 1, 10);
    CHECK(sale_validate(db, &u, &big, NULL, NULL) == STOCK_INSUFFICIENT);
    CHECK(value(db, "SELECT COUNT(*) FROM sales") == 1);
    CHECK(value(db, "SELECT SUM(quantity_remaining) FROM batches") == 18);
    CHECK(value(db, "SELECT COUNT(*) FROM v_stock_ecarts") == 0);

    db_close(db);
    puts("OK : ventes");
    return 0;
}
