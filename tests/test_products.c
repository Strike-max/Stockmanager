#include <stdio.h>
#include <stdlib.h>
#include "categories.h"
#include "products.h"

#define CHECK(c) do { if (!(c)) { printf("ECHEC ligne %d\n", __LINE__); return 1; } } while (0)

static void count(const Product *p, void *ctx) { (void)p; (*(int *)ctx)++; }

/* Charge le vrai schéma de GHOST dans une base en mémoire. */
static int load_schema(sqlite3 *db)
{
    static char sql[20000];
    FILE *f = fopen("database/schema.sql", "rb");
    if (!f) return SQLITE_CANTOPEN;
    size_t n = fread(sql, 1, sizeof sql - 1, f);
    fclose(f);
    sql[n] = '\0';
    return db_exec(db, sql);
}

int main(void)
{
    sqlite3 *db;
    int64_t cat = 0, id = 0;
    int n = 0;

    CHECK(db_open(":memory:", &db) == SQLITE_OK);
    CHECK(load_schema(db) == SQLITE_OK);
    CHECK(category_add(db, "Boissons", &cat) == SQLITE_OK);
    CHECK(category_add(db, "boissons", NULL) == SQLITE_CONSTRAINT); /* doublon */

    Product p = {0, cat, "Jus d'orange", 500, 10, 1};
    CHECK(product_add(db, &p, &id) == SQLITE_OK);
    p.id = id;
    p.sale_price = 600;
    CHECK(product_update(db, &p) == SQLITE_OK);

    Product lu;
    CHECK(product_get(db, id, &lu) == SQLITE_OK && lu.sale_price == 600);
    CHECK(product_search(db, "JUS", count, &n) == SQLITE_OK && n == 1);
    CHECK(product_deactivate(db, id) == SQLITE_OK);
    CHECK(product_get(db, id, &lu) == SQLITE_OK && lu.active == 0);

    db_close(db);
    puts("OK : categories et produits");
    return 0;
}
