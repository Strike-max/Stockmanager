-- Données de TEST. Le hash '!' interdit la connexion tant que Demanou n'a pas fixé le hachage.
PRAGMA foreign_keys = ON;
BEGIN;
INSERT INTO users(id,username,password_hash,role) VALUES (1,'admin','!','admin'),(2,'vendeur','!','vendeur');
INSERT INTO categories VALUES (1,'Alimentation'),(2,'Hygiène');
INSERT INTO suppliers VALUES (1,'Fournisseur test',NULL,NULL);
INSERT INTO products(id,category_id,name,sale_price,min_stock) VALUES
 (1,1,'Riz 5 kg',4500,10),(2,1,'Huile 1 L',1500,12),(3,2,'Savon',350,20);
INSERT INTO purchases VALUES (1,1,1,'2026-12-01','recu');
INSERT INTO purchase_items VALUES (1,1,1,3,3800,'2027-06-30'),(2,1,3,54,250,NULL);
INSERT INTO batches VALUES (1,1,1,3,'2027-06-30'),(2,3,2,54,NULL);
INSERT INTO stock_movements(batch_id,user_id,type,quantity,movement_date) VALUES
 (1,1,'entree',3,'2026-12-01'),(2,1,'entree',54,'2026-12-01');
INSERT INTO settings VALUES ('currency','FCFA'),('expiry_alert_days','30');
COMMIT;
