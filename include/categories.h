#ifndef CATEGORIES_H
#define CATEGORIES_H
#include <stdint.h>
#include "database.h"

typedef struct {
    int64_t id;
    char name[128];
} Category;

typedef void (*CategoryCallback)(const Category *c, void *ctx);

/* Renvoient SQLITE_OK ou un code d'erreur SQLite. */
int category_add(sqlite3 *db, const char *name, int64_t *new_id);
int category_rename(sqlite3 *db, int64_t id, const char *name);
int category_list(sqlite3 *db, CategoryCallback cb, void *ctx);
#endif
