# Base de données StockManager : guide pour l'équipe
Terminal MSYS2 UCRT64, à la racine :

    pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,sqlite3,python}
    sqlite3 stockmanager.db ".read database/schema.sql" ".read database/seed.sql"   # une seule fois
    python tests/test_database.py
    gcc -Wall -Wextra -Iinclude tests/test_database.c src/database/database.c -lsqlite3 -o test_db && ./test_db

- Requêtes : `database/queries.sql` (une par bloc `-- @nom`). Les copier dans le module C, avec `sqlite3_bind_*`.
- Après un UPDATE ou un INSERT ... SELECT conditionnel, vérifier `sqlite3_changes(db) == 1`, sinon `db_rollback`.
- Achats et ventes : dans une transaction (voir `docs/modele_base_de_donnees.md`).
- Une base par application ; l'interface n'écrit aucune requête SQL.
- Toute modification du schéma passe par GHOST.
