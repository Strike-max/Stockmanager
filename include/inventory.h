#ifndef INVENTORY_H
#define INVENTORY_H
#include <stdint.h>
#include "database.h"

#define STOCK_INSUFFICIENT 1000

/* Retire la quantité des lots (FEFO), note les lots utilisés et les mouvements.
   N'ouvre pas de transaction : l'appelant doit le faire. */
int stock_remove_fefo(sqlite3 *db, int64_t product_id, int quantity,
                      int64_t sale_item_id, int64_t user_id);
#endif
