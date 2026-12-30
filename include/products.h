#ifndef PRODUCTS_H
#define PRODUCTS_H
#include <stdint.h>
#include "database.h"

typedef struct {
    int64_t id;           /* ignoré par product_add */
    int64_t category_id;
    char    name[128];
    int64_t sale_price;   /* FCFA */
    int     min_stock;
    int     active;       /* 0 = désactivé */
} Product;

typedef void (*ProductCallback)(const Product *p, void *ctx);

/* Renvoient SQLITE_OK ou un code d'erreur SQLite. */
int product_add(sqlite3 *db, const Product *p, int64_t *new_id);
int product_update(sqlite3 *db, const Product *p);
int product_get(sqlite3 *db, int64_t id, Product *out);
int product_search(sqlite3 *db, const char *text, ProductCallback cb, void *ctx);
int product_deactivate(sqlite3 *db, int64_t id);
#endif
