-- StockManager : schéma SQLite (>= 3.37). Montants en FCFA entiers, dates YYYY-MM-DD.
PRAGMA foreign_keys = ON;   -- à exécuter sur CHAQUE connexion
BEGIN;
CREATE TABLE users(
  id INTEGER PRIMARY KEY,
  username TEXT NOT NULL UNIQUE COLLATE NOCASE CHECK(trim(username) <> ''),
  password_hash TEXT NOT NULL,
  role TEXT NOT NULL CHECK(role IN ('admin','vendeur')),
  active INTEGER NOT NULL DEFAULT 1 CHECK(active IN (0,1))) STRICT;
CREATE TABLE categories(
  id INTEGER PRIMARY KEY,
  name TEXT NOT NULL UNIQUE COLLATE NOCASE CHECK(trim(name) <> '')) STRICT;
CREATE TABLE suppliers(
  id INTEGER PRIMARY KEY,
  name TEXT NOT NULL CHECK(trim(name) <> ''),
  phone TEXT, address TEXT) STRICT;
CREATE TABLE products(
  id INTEGER PRIMARY KEY,
  category_id INTEGER NOT NULL REFERENCES categories(id),
  name TEXT NOT NULL UNIQUE COLLATE NOCASE CHECK(trim(name) <> ''),
  sale_price INTEGER NOT NULL CHECK(sale_price >= 0),
  min_stock INTEGER NOT NULL DEFAULT 0 CHECK(min_stock >= 0),
  active INTEGER NOT NULL DEFAULT 1 CHECK(active IN (0,1))) STRICT;
CREATE TABLE purchases(
  id INTEGER PRIMARY KEY,
  supplier_id INTEGER NOT NULL REFERENCES suppliers(id),
  user_id INTEGER NOT NULL REFERENCES users(id),
  purchase_date TEXT NOT NULL CHECK(purchase_date IS date(purchase_date)),
  status TEXT NOT NULL DEFAULT 'commande' CHECK(status IN ('commande','recu','annule'))) STRICT;
CREATE TABLE purchase_items(
  id INTEGER PRIMARY KEY,
  purchase_id INTEGER NOT NULL REFERENCES purchases(id),
  product_id INTEGER NOT NULL REFERENCES products(id),
  quantity INTEGER NOT NULL CHECK(quantity > 0),
  unit_cost INTEGER NOT NULL CHECK(unit_cost >= 0),
  expiry_date TEXT CHECK(expiry_date IS date(expiry_date)),
  UNIQUE(id, product_id)) STRICT;
CREATE TABLE batches(
  id INTEGER PRIMARY KEY,
  product_id INTEGER NOT NULL REFERENCES products(id),
  purchase_item_id INTEGER UNIQUE,          -- UNIQUE : pas de double réception
  quantity_remaining INTEGER NOT NULL CHECK(quantity_remaining >= 0),
  expiry_date TEXT CHECK(expiry_date IS date(expiry_date)),
  FOREIGN KEY(purchase_item_id, product_id) REFERENCES purchase_items(id, product_id)) STRICT;
CREATE TABLE sales(
  id INTEGER PRIMARY KEY,
  user_id INTEGER NOT NULL REFERENCES users(id),
  sale_date TEXT NOT NULL CHECK(sale_date IS date(sale_date)),
  total INTEGER NOT NULL CHECK(total >= 0)) STRICT;
CREATE TABLE sale_items(
  id INTEGER PRIMARY KEY,
  sale_id INTEGER NOT NULL REFERENCES sales(id),
  product_id INTEGER NOT NULL REFERENCES products(id),
  quantity INTEGER NOT NULL CHECK(quantity > 0),
  unit_price INTEGER NOT NULL CHECK(unit_price >= 0)) STRICT;
CREATE TABLE sale_batch_items(
  sale_item_id INTEGER NOT NULL REFERENCES sale_items(id),
  batch_id INTEGER NOT NULL REFERENCES batches(id),
  quantity INTEGER NOT NULL CHECK(quantity > 0),
  PRIMARY KEY(sale_item_id, batch_id)) STRICT;
CREATE TABLE stock_movements(
  id INTEGER PRIMARY KEY,
  batch_id INTEGER NOT NULL REFERENCES batches(id),
  user_id INTEGER NOT NULL REFERENCES users(id),
  type TEXT NOT NULL CHECK(type IN ('entree','sortie','ajustement')),
  quantity INTEGER NOT NULL,                -- signée : + entrée, - sortie
  movement_date TEXT NOT NULL CHECK(movement_date IS date(movement_date)),
  CHECK(quantity <> 0 AND (type <> 'entree' OR quantity > 0)
        AND (type <> 'sortie' OR quantity < 0))) STRICT;
CREATE TABLE settings(key TEXT PRIMARY KEY, value TEXT NOT NULL) STRICT;

CREATE INDEX idx_products_category ON products(category_id);
CREATE INDEX idx_batches_fefo ON batches(product_id, expiry_date);
CREATE INDEX idx_purchases_supplier ON purchases(supplier_id);
CREATE INDEX idx_purchase_items_purchase ON purchase_items(purchase_id);
CREATE INDEX idx_sales_date ON sales(sale_date);
CREATE INDEX idx_sale_items_sale ON sale_items(sale_id);
CREATE INDEX idx_sale_batch_batch ON sale_batch_items(batch_id);
CREATE INDEX idx_movements_batch ON stock_movements(batch_id);

CREATE TRIGGER trg_lot_du_bon_produit BEFORE INSERT ON sale_batch_items
WHEN (SELECT product_id FROM batches WHERE id = NEW.batch_id)
  <> (SELECT product_id FROM sale_items WHERE id = NEW.sale_item_id)
BEGIN SELECT RAISE(ABORT, 'lot d''un autre produit'); END;
CREATE TRIGGER trg_achat_clos BEFORE UPDATE OF status ON purchases
WHEN OLD.status <> 'commande'
BEGIN SELECT RAISE(ABORT, 'achat déjà clos'); END;
CREATE TRIGGER trg_mouvement_fige_u BEFORE UPDATE ON stock_movements
BEGIN SELECT RAISE(ABORT, 'historique non modifiable'); END;
CREATE TRIGGER trg_mouvement_fige_d BEFORE DELETE ON stock_movements
BEGIN SELECT RAISE(ABORT, 'historique non modifiable'); END;

-- Disponible = lots non périmés (le lot reste vendable le jour de la péremption).
CREATE VIEW v_stock_produits AS
SELECT p.id, p.name, p.min_stock, COALESCE(SUM(b.quantity_remaining),0) AS available,
  CASE WHEN COALESCE(SUM(b.quantity_remaining),0) = 0 THEN 'Rupture'
       WHEN SUM(b.quantity_remaining) <= p.min_stock THEN 'Faible'
       ELSE 'Disponible' END AS status
FROM products p LEFT JOIN batches b ON b.product_id = p.id
  AND (b.expiry_date IS NULL OR b.expiry_date >= date('now','localtime'))
WHERE p.active = 1 GROUP BY p.id;
-- Doit toujours être vide : lots dont la quantité diffère de la somme des mouvements.
CREATE VIEW v_stock_ecarts AS
SELECT b.id AS batch_id, b.quantity_remaining, COALESCE(SUM(m.quantity),0) AS from_movements
FROM batches b LEFT JOIN stock_movements m ON m.batch_id = b.id
GROUP BY b.id HAVING b.quantity_remaining <> COALESCE(SUM(m.quantity),0);
COMMIT;
