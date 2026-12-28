# Modèle de la base StockManager

```mermaid
erDiagram
  categories ||--o{ products : classe
  suppliers ||--o{ purchases : fournit
  users ||--o{ purchases : saisit
  purchases ||--o{ purchase_items : contient
  products ||--o{ purchase_items : concerne
  purchase_items ||--o| batches : cree
  products ||--o{ batches : possede
  users ||--o{ sales : realise
  sales ||--o{ sale_items : contient
  products ||--o{ sale_items : concerne
  sale_items ||--o{ sale_batch_items : consomme
  batches ||--o{ sale_batch_items : fournit
  batches ||--o{ stock_movements : trace
  users ||--o{ stock_movements : effectue
```
La table `settings` est indépendante.

## Transactions à respecter dans le code C
- **Vente** : `BEGIN IMMEDIATE` ; vente, lignes, puis pour chaque lot FEFO : `batch_consume`, `sale_batch_items`, `movement_add` (quantité négative) ; `COMMIT`, ou `ROLLBACK` à la moindre erreur ou si le stock manque.
- **Réception** : `BEGIN IMMEDIATE` ; `purchase_receive`, puis un lot et un mouvement d'entrée par ligne ; `COMMIT`.

## Limites (à garantir par le code)
La base ne vérifie pas que le total d'une vente égale la somme de ses lignes, ni que chaque changement de lot a son mouvement (contrôler avec `v_stock_ecarts`). Les permissions sont vérifiées en C.

## Hypothèses à valider
Un lot périmé n'est pas vendable ; le stock est « Faible » si disponible ≤ seuil ; les quantités sont entières (pas de vente au poids) ; deux produits ne peuvent pas porter le même nom.
