#ifndef BATCHES_H
#define BATCHES_H
#include <stdint.h>
#include "database.h"

typedef struct {
    int64_t id;
    int64_t product_id;
    int quantity_remaining;
    char expiry_date[11];
} Batch;
int batch_get (sqlite3 *db, int64_t id, Batch *out);
/* Crée un lot et son mouvement d'entrée. */
int batch_create (sqlite3 *db, int64_t product_id, int quantity, const char *expiry_date, int64_t purchase_item_id, int64_t user_id, int64_t *batch_id);
#endif 