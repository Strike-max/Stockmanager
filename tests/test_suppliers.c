#include <stdio.h>
#include <string.h>
#include "suppliers.h"

#define CHECK(c) do { if (!(c)) { printf("ECHEC ligne %d\n", __LINE__); return 1; } } while (0)

static void keep(const Supplier *s, void *ctx) { *(Supplier *)ctx = *s; }

int main(void)
{
    sqlite3 *db;
    int64_t id = 0;
    static char sql[20000];

    FILE *f = fopen("database/schema.sql", "rb");
    CHECK(f);
    sql[fread(sql, 1, sizeof sql - 1, f)] = '\0';
    fclose(f);
    CHECK(db_open(":memory:", &db) == SQLITE_OK);
    CHECK(db_exec(db, sql) == SQLITE_OK);

    Supplier s = {0, "Grossiste A", "699000000", "Yaounde"};
    CHECK(supplier_add(db, &s, &id) == SQLITE_OK);
    s.id = id;
    strcpy(s.address, "Douala");
    CHECK(supplier_update(db, &s) == SQLITE_OK);

    Supplier lu = {0};
    CHECK(supplier_search(db, "grossiste", keep, &lu) == SQLITE_OK);
    CHECK(lu.id == id && strcmp(lu.address, "Douala") == 0);

    db_close(db);
    puts("OK : fournisseurs");
    return 0;
}
