#ifndef SALES_H
#define SALES_H
#include <stdint.h>
#include "auth.h"

#define CART_MAX 100

typedef struct { int64_t product_id; int quantity; } CartLine;
typedef struct { CartLine lines[CART_MAX]; int count; } Cart;  /* init : Cart c = {0}; */

typedef void (*SaleCallback)(int64_t id, const char *date, const char *user,
                             int64_t total, void *ctx);

int cart_add(Cart *c, int64_t product_id, int quantity);
int cart_remove(Cart *c, int64_t product_id);
int cart_total(sqlite3 *db, const Cart *c, int64_t *total);
/* Tout réussit ou rien n'est enregistré. */
int sale_validate(sqlite3 *db, const User *u, const Cart *c,
                  int64_t *sale_id, int64_t *total);
int sale_history(sqlite3 *db, SaleCallback cb, void *ctx);
#endif
