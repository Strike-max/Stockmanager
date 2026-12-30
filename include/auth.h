#ifndef AUTH_H
#define AUTH_H
#include <stdint.h>
#include "database.h"

#define PASSWORD_MIN 6

typedef struct {
    int64_t id;
    char username[64];
    char role[16];      /* "admin" ou "vendeur" */
} User;

/* A appeler une fois au lancement de l'application. */
int auth_init(void);
int user_create(sqlite3 *db, const char *username, const char *password,
                const char *role, int64_t *new_id);
int user_set_password(sqlite3 *db, int64_t id, const char *password);
/* SQLITE_AUTH si le nom ou le mot de passe est faux. */
int auth_login(sqlite3 *db, const char *username, const char *password, User *out);
#endif
