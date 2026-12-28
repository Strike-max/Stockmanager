# Dictionnaire des données

CLE = clé primaire. Contraintes détaillées : voir `database/schema.sql`.

## users : Comptes
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| username | TEXT | oui |  |
| password_hash | TEXT | oui |  |
| role | TEXT | oui |  |
| active | INTEGER | oui |  |

## categories : Catégories
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| name | TEXT | oui |  |

## suppliers : Fournisseurs
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| name | TEXT | oui |  |
| phone | TEXT | non |  |
| address | TEXT | non |  |

## products : Catalogue
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| category_id | INTEGER | oui | → categories.id |
| name | TEXT | oui |  |
| sale_price | INTEGER | oui |  |
| min_stock | INTEGER | oui |  |
| active | INTEGER | oui |  |

## purchases : Achats
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| supplier_id | INTEGER | oui | → suppliers.id |
| user_id | INTEGER | oui | → users.id |
| purchase_date | TEXT | oui |  |
| status | TEXT | oui |  |

## purchase_items : Lignes d'achat
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| purchase_id | INTEGER | oui | → purchases.id |
| product_id | INTEGER | oui | → products.id |
| quantity | INTEGER | oui |  |
| unit_cost | INTEGER | oui |  |
| expiry_date | TEXT | non |  |

## batches : Lots en stock
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| product_id | INTEGER | oui | → products.id |
| purchase_item_id | INTEGER | non | → purchase_items.id |
| quantity_remaining | INTEGER | oui |  |
| expiry_date | TEXT | non |  |

## sales : Ventes
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| user_id | INTEGER | oui | → users.id |
| sale_date | TEXT | oui |  |
| total | INTEGER | oui |  |

## sale_items : Lignes de vente
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| sale_id | INTEGER | oui | → sales.id |
| product_id | INTEGER | oui | → products.id |
| quantity | INTEGER | oui |  |
| unit_price | INTEGER | oui |  |

## sale_batch_items : Lots consommés par une vente
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| sale_item_id | INTEGER | oui | CLE → sale_items.id |
| batch_id | INTEGER | oui | CLE → batches.id |
| quantity | INTEGER | oui |  |

## stock_movements : Historique du stock
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| id | INTEGER | oui | CLE  |
| batch_id | INTEGER | oui | → batches.id |
| user_id | INTEGER | oui | → users.id |
| type | TEXT | oui |  |
| quantity | INTEGER | oui |  |
| movement_date | TEXT | oui |  |

## settings : Paramètres
| Colonne | Type | Obligatoire | Clé |
|---|---|---|---|
| key | TEXT | oui | CLE  |
| value | TEXT | oui |  |
