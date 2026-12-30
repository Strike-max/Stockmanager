#ifndef PERMISSIONS_H
#define PERMISSIONS_H
#include "auth.h"

typedef enum {
    ACTION_SELL,
    ACTION_VIEW_STOCK,
    ACTION_EDIT_CATALOG,   /* produits, catégories, fournisseurs */
    ACTION_EDIT_STOCK,
    ACTION_MANAGE_USERS
} Action;

/* Renvoie 1 si autorisé, 0 sinon. */
int permission_allowed(const User *u, Action a);
#endif
