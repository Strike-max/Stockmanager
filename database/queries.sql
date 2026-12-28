-- Requêtes préparées : lier ?1, ?2... avec sqlite3_bind_*. Une requête par bloc "-- @nom".
-- @login
SELECT id, password_hash, role FROM users WHERE username = ?1 AND active = 1;
-- @product_search
SELECT p.id, p.name, c.name, p.sale_price, p.active FROM products p
JOIN categories c ON c.id = p.category_id WHERE p.name LIKE '%'||?1||'%' ORDER BY p.name;
-- @product_add
INSERT INTO products(category_id,name,sale_price,min_stock) VALUES (?1,?2,?3,?4);
-- @product_disable
UPDATE products SET active = 0 WHERE id = ?1;
-- @stock_list
SELECT id, name, available, min_stock, status FROM v_stock_produits ORDER BY name;
-- @low_stock
SELECT name, available, min_stock, status FROM v_stock_produits WHERE status <> 'Disponible';
-- @fefo_batches
SELECT id, quantity_remaining, expiry_date FROM batches
WHERE product_id = ?1 AND quantity_remaining > 0
  AND (expiry_date IS NULL OR expiry_date >= date('now','localtime'))
ORDER BY expiry_date IS NULL, expiry_date, id;
-- @batch_consume  (vérifier sqlite3_changes() == 1, sinon ROLLBACK)
UPDATE batches SET quantity_remaining = quantity_remaining - ?1
WHERE id = ?2 AND ?1 > 0 AND quantity_remaining >= ?1;
-- @movement_add
INSERT INTO stock_movements(batch_id,user_id,type,quantity,movement_date)
VALUES (?1,?2,?3,?4,date('now','localtime'));
-- @purchase_receive  (vérifier sqlite3_changes() == 1, puis créer les lots)
UPDATE purchases SET status = 'recu' WHERE id = ?1 AND status = 'commande';
-- @dashboard
SELECT (SELECT COUNT(*) FROM products WHERE active = 1),
  (SELECT COUNT(*) FROM sales WHERE sale_date = date('now','localtime')),
  (SELECT COALESCE(SUM(total),0) FROM sales WHERE sale_date = date('now','localtime')),
  (SELECT COUNT(*) FROM v_stock_produits WHERE status <> 'Disponible');
-- @expiring  (?1 = nombre de jours ; inclut les lots déjà périmés)
SELECT p.name, b.quantity_remaining, b.expiry_date FROM batches b
JOIN products p ON p.id = b.product_id
WHERE b.quantity_remaining > 0 AND b.expiry_date <= date('now','localtime','+'||?1||' days')
ORDER BY b.expiry_date;
-- @movement_history
SELECT m.movement_date, p.name, m.type, m.quantity, u.username FROM stock_movements m
JOIN batches b ON b.id = m.batch_id JOIN products p ON p.id = b.product_id
JOIN users u ON u.id = m.user_id ORDER BY m.id DESC LIMIT ?1;
-- ===== Produits et catégories =====
-- @product_get
SELECT id, category_id, name, sale_price, min_stock, active FROM products WHERE id = ?1;
-- @product_update
UPDATE products SET category_id=?2, name=?3, sale_price=?4, min_stock=?5 WHERE id=?1;
-- @product_enable
UPDATE products SET active = 1 WHERE id = ?1;
-- @category_list
SELECT id, name FROM categories ORDER BY name;
-- @category_add
INSERT INTO categories(name) VALUES (?1);
-- @category_update
UPDATE categories SET name=?2 WHERE id=?1;
-- ===== Fournisseurs =====
-- @supplier_search
SELECT id, name, phone, address FROM suppliers WHERE name LIKE '%'||?1||'%' ORDER BY name;
-- @supplier_add
INSERT INTO suppliers(name,phone,address) VALUES (?1,?2,?3);
-- @supplier_update
UPDATE suppliers SET name=?2, phone=?3, address=?4 WHERE id=?1;
-- ===== Utilisateurs =====
-- @user_list
SELECT id, username, role, active FROM users ORDER BY username;
-- @user_add
INSERT INTO users(username,password_hash,role) VALUES (?1,?2,?3);
-- @user_update
UPDATE users SET username=?2, role=?3, active=?4 WHERE id=?1;
-- @user_password
UPDATE users SET password_hash=?2 WHERE id=?1;
-- ===== Achats =====
-- @purchase_add
INSERT INTO purchases(supplier_id,user_id,purchase_date) VALUES (?1,?2,date('now','localtime'));
-- @purchase_item_add
INSERT INTO purchase_items(purchase_id,product_id,quantity,unit_cost,expiry_date) VALUES (?1,?2,?3,?4,?5);
-- @purchase_items
SELECT i.id, i.product_id, p.name, i.quantity, i.unit_cost, i.expiry_date
FROM purchase_items i JOIN products p ON p.id=i.product_id WHERE i.purchase_id=?1;
-- @purchase_history
SELECT a.id, a.purchase_date, s.name, a.status FROM purchases a
JOIN suppliers s ON s.id=a.supplier_id ORDER BY a.id DESC;
-- @purchase_cancel
UPDATE purchases SET status='annule' WHERE id=?1 AND status='commande';
-- @batch_add  (?1 = ligne d'un achat reçu)
INSERT INTO batches(product_id,purchase_item_id,quantity_remaining,expiry_date)
SELECT i.product_id, i.id, i.quantity, i.expiry_date FROM purchase_items i
JOIN purchases a ON a.id=i.purchase_id WHERE i.id=?1 AND a.status='recu';
-- @batch_adjust  (?1 signé ; puis movement_add type 'ajustement')
UPDATE batches SET quantity_remaining = quantity_remaining + ?1
WHERE id=?2 AND quantity_remaining + ?1 >= 0;
-- @batch_list
SELECT b.id, p.name, b.quantity_remaining, b.expiry_date FROM batches b
JOIN products p ON p.id=b.product_id ORDER BY p.name, b.expiry_date;
-- ===== Ventes =====
-- @sale_add
INSERT INTO sales(user_id,sale_date,total) VALUES (?1,date('now','localtime'),0);
-- @sale_item_add  (le prix est lu dans le catalogue ; produit actif seulement)
INSERT INTO sale_items(sale_id,product_id,quantity,unit_price)
SELECT ?1, id, ?3, sale_price FROM products WHERE id=?2 AND active=1;
-- @sale_batch_add
INSERT INTO sale_batch_items(sale_item_id,batch_id,quantity) VALUES (?1,?2,?3);
-- @sale_total
UPDATE sales SET total=(SELECT COALESCE(SUM(quantity*unit_price),0) FROM sale_items WHERE sale_id=?1) WHERE id=?1;
-- @sale_history
SELECT s.id, s.sale_date, u.username, s.total FROM sales s
JOIN users u ON u.id=s.user_id ORDER BY s.id DESC;
-- @sale_lines
SELECT p.name, i.quantity, i.unit_price FROM sale_items i
JOIN products p ON p.id=i.product_id WHERE i.sale_id=?1;
-- ===== Paramètres =====
-- @setting_get
SELECT value FROM settings WHERE key=?1;
-- @setting_set
INSERT INTO settings(key,value) VALUES (?1,?2) ON CONFLICT(key) DO UPDATE SET value=excluded.value;
