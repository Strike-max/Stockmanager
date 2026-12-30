#include <stdio.h>
#include "permissions.h"

#define CHECK(c) do { if (!(c)) { printf("ECHEC ligne %d\n", __LINE__); return 1; } } while (0)

int main(void)
{
    sqlite3 *db;
    int64_t id = 0;
    User u;
    static char sql[20000];

    FILE *f = fopen("database/schema.sql", "rb");
    CHECK(f);
    sql[fread(sql, 1, sizeof sql - 1, f)] = '\0';
    fclose(f);
    CHECK(auth_init() == SQLITE_OK);
    CHECK(db_open(":memory:", &db) == SQLITE_OK);
    CHECK(db_exec(db, sql) == SQLITE_OK);

    CHECK(user_create(db, "paul", "123", "vendeur", NULL) == SQLITE_MISUSE);
    CHECK(user_create(db, "paul", "secret123", "vendeur", &id) == SQLITE_OK);
    CHECK(auth_login(db, "paul", "faux-mot", &u) == SQLITE_AUTH);
    CHECK(auth_login(db, "inconnu", "secret123", &u) == SQLITE_AUTH);
    CHECK(auth_login(db, "paul", "secret123", &u) == SQLITE_OK);
    CHECK(permission_allowed(&u, ACTION_SELL));
    CHECK(!permission_allowed(&u, ACTION_MANAGE_USERS));
    CHECK(user_set_password(db, id, "nouveau456") == SQLITE_OK);
    CHECK(auth_login(db, "paul", "nouveau456", &u) == SQLITE_OK);

    db_close(db);
    puts("OK : authentification");
    return 0;
}
