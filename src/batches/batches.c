#include "batches.h"
#include <string.h>
int batch_get(sqlite3 *db, int64_t id, Batch *out) {
    sqlite3_stmt *st = NULL;
    int rc = db_prepare(db, "SELECT id, product_id, quantity_remaining, expiry_date FROM batches WHERE id = ?1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, id);
        rc = sqlite3_step(st);
        if(rc==SQLITE_ROW){
            out->id = sqlite3_column_int64(st, 0);
            out->product_id = sqlite3_column_int64(st, 1);
            out->quantity_remaining = sqlite3_column_int(st, 2);
            const unsigned char *txt = sqlite3_column_text(st, 3);
            if(txt != NULL){
                strncpy(out->expiry_date, (const char *)txt, 10);
                out->expiry_date[10]='\0';
            } else{
                out ->expiry_date[0]='\0';
            }
             rc = SQLITE_OK;
    } else if (rc == SQLITE_DONE) {
        rc = SQLITE_NOTFOUND;
        }
sqlite3_finalize(st);
return rc;
    }