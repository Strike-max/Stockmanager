#include <string.h>
#include "permissions.h"

int permission_allowed(const User *u, Action a)
{
    if (!u) return 0;
    if (strcmp(u->role, "admin") == 0) return 1;
    if (strcmp(u->role, "vendeur") == 0)
        return a == ACTION_SELL || a == ACTION_VIEW_STOCK;
    return 0;
}
