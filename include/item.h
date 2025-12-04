#ifndef ITEM_H
#define ITEM_H

typedef enum {
    ITEM_WEAPON,
    ITEM_ARMOR,
    ITEM_GEAR,
    ITEM_POTION,
    ITEM_MAGIC,
    // altri tipi in futuro
} ItemType;

typedef struct Item {
    ItemType type;
    void *data;    // essendo void puo puntare a tutto 
} Item;

#endif
