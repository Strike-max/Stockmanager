#ifndef SUPPLIERS_H
#define SUPPLIERS_H
#include <stdint.h>
#include "database.h"

typedef struct {
    int64_t id;
    char name[128];
    char phone[32];
    char address[256];
} Supplier;

typedef void (*SupplierCallback)(const Supplier *s, void *ctx);

int supplier_add(sqlite3 *db, const Supplier *s, int64_t *new_id);
int supplier_update(sqlite3 *db, const Supplier *s);
int supplier_search(sqlite3 *db, const char *text, SupplierCallback cb, void *ctx);
#endif
