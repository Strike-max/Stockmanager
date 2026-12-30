#include <stdio.h>
#include <string.h>
#include <sodium.h>
#include "auth.h"

int auth_init(void)
{
    return sodium_init() < 0 ? SQLITE_ERROR : SQLITE_OK;
}

/* Transforme le mot de passe en empreinte impossible à relire. */
static int hash_password(const char *password, char hash[crypto_pwhash_STRBYTES])
{
    if (!password || strlen(password) < PASSWORD_MIN) return SQLITE_MISUSE;
    if (crypto_pwhash_str(hash, password, strlen(password),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0)
        return SQLITE_NOMEM;
    return SQLITE_OK;
}

int user_create(sqlite3 *db, const char *username, const char *password,
                const char *role, int64_t *new_id)
{
    char hash[crypto_pwhash_STRBYTES];
    sqlite3_stmt *st;
    int rc = hash_password(password, hash);
    if (rc != SQLITE_OK) return rc;

    rc = db_prepare(db,
        "INSERT INTO users(username,password_hash,role) VALUES (?1,?2,?3);", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_text(st, 1, username, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, hash, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 3, role, -1, SQLITE_TRANSIENT);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && new_id) *new_id = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(st);
    return rc;
}

int user_set_password(sqlite3 *db, int64_t id, const char *password)
{
    char hash[crypto_pwhash_STRBYTES];
    sqlite3_stmt *st;
    int rc = hash_password(password, hash);
    if (rc != SQLITE_OK) return rc;

    rc = db_prepare(db, "UPDATE users SET password_hash=?2 WHERE id=?1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_int64(st, 1, id);
    sqlite3_bind_text(st, 2, hash, -1, SQLITE_TRANSIENT);
    rc = db_step_done(db, st);
    if (rc == SQLITE_OK && sqlite3_changes(db) != 1) rc = SQLITE_NOTFOUND;
    sqlite3_finalize(st);
    return rc;
}

int auth_login(sqlite3 *db, const char *username, const char *password, User *out)
{
    sqlite3_stmt *st;
    int rc = db_prepare(db,
        "SELECT id, password_hash, role, username FROM users "
        "WHERE username = ?1 AND active = 1;", &st);
    if (rc != SQLITE_OK) return rc;
    sqlite3_bind_text(st, 1, username, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        const char *hash = (const char *)sqlite3_column_text(st, 1);
        if (crypto_pwhash_str_verify(hash, password, strlen(password)) == 0) {
            out->id = sqlite3_column_int64(st, 0);
            snprintf(out->role, sizeof out->role, "%s",
                     (const char *)sqlite3_column_text(st, 2));
            snprintf(out->username, sizeof out->username, "%s",
                     (const char *)sqlite3_column_text(st, 3));
            rc = SQLITE_OK;
        } else {
            rc = SQLITE_AUTH;
        }
    } else if (rc == SQLITE_DONE) {
        rc = SQLITE_AUTH;
    }
    sqlite3_finalize(st);
    return rc;
}
