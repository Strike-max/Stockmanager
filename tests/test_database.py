"""Lancer depuis la racine : python tests/test_database.py"""
import re, sqlite3
db = sqlite3.connect(":memory:", isolation_level=None)
for f in ("schema", "seed"):
    db.executescript(open(f"database/{f}.sql", encoding="utf-8").read())
def refused(sql):
    try:
        db.execute(sql)
    except sqlite3.DatabaseError:
        return
    raise AssertionError("aurait dû être refusé : " + sql)
refused("UPDATE batches SET quantity_remaining=-1 WHERE id=1")
refused("UPDATE products SET sale_price=10.5 WHERE id=1")
refused("INSERT INTO sales VALUES(9,1,'2026-02-30',0)")
refused("INSERT INTO sales VALUES(9,99,'2026-12-28',0)")
refused("INSERT INTO batches VALUES(9,1,1,3,NULL)")
refused("INSERT INTO batches VALUES(9,2,2,3,NULL)")
refused("DELETE FROM products WHERE id=1")
refused("UPDATE purchases SET status='commande' WHERE id=1")
refused("DELETE FROM stock_movements")
db.execute("INSERT INTO sales VALUES(1,2,'2026-12-28',4500)")
db.execute("INSERT INTO sale_items VALUES(1,1,1,1,4500)")
refused("INSERT INTO sale_batch_items VALUES(1,2,1)")
assert db.execute("PRAGMA foreign_key_check").fetchall() == []
assert db.execute("SELECT * FROM v_stock_ecarts").fetchall() == []
assert [r[0] for r in db.execute("SELECT status FROM v_stock_produits ORDER BY id")] == ["Faible","Rupture","Disponible"]
text = open("database/queries.sql", encoding="utf-8").read()
blocks = re.split(r"^-- @", text, flags=re.M)[1:]
for b in blocks:
    sql = b.split("\n", 1)[1]
    n = max([int(x) for x in re.findall(r"\?(\d)", sql)], default=0)
    db.execute("EXPLAIN " + sql, {str(i): 1 for i in range(1, n + 1)})
assert db.execute("UPDATE batches SET quantity_remaining=quantity_remaining-9 WHERE id=1 AND quantity_remaining>=9").rowcount == 0
print("OK : 10 refus attendus,", len(blocks), "requêtes valides")

# Scénario complet avec les requêtes nommées : achat, réception, vente.
Q = {b.split()[0]: b.split("\n", 1)[1] for b in blocks}
def run(name, *args):
    return db.execute(Q[name], {str(i + 1): a for i, a in enumerate(args)})
db.execute("BEGIN")
a = run("purchase_add", 1, 1).lastrowid
i = run("purchase_item_add", a, 2, 10, 1100, None).lastrowid
assert run("batch_add", i).rowcount == 0          # pas de lot avant réception
assert run("purchase_receive", a).rowcount == 1
lot = run("batch_add", i).lastrowid
run("movement_add", lot, 1, "entree", 10)
v = run("sale_add", 2).lastrowid
l = run("sale_item_add", v, 2, 4).lastrowid
assert run("batch_consume", 4, lot).rowcount == 1
run("sale_batch_add", l, lot, 4)
run("movement_add", lot, 2, "sortie", -4)
run("sale_total", v)
db.execute("COMMIT")
assert db.execute("SELECT total FROM sales WHERE id=?", (v,)).fetchone()[0] == 6000
assert db.execute("SELECT available FROM v_stock_produits WHERE id=2").fetchone()[0] == 6
assert db.execute("SELECT * FROM v_stock_ecarts").fetchall() == []
assert run("purchase_receive", a).rowcount == 0   # pas de double réception
print("OK : scénario achat puis vente")
