#ifndef INVENTORY_H
#define INVENTORY_H

#include "item.h"
#include "weapon.h"
#include "camera.h"

#include <SDL2/SDL_ttf.h>

#define MAX_INVENTORY_ITEMS 40

struct Player; // forward declaration

typedef struct InventoryItem {
    Item item;      // Tipo + dati reali
    int quantity;   // Per pozioni/consumabili
    int equipped;   // 1 se equipaggiato
} InventoryItem;


typedef struct {
    InventoryItem items[MAX_INVENTORY_ITEMS];
    int count;
    int selected_index;
    int visible; // 0 = chiuso, 1 = aperto

    // slot speciali
    Weapon *equipped_weapon;
    Item *equipped_armor;
    Item *equipped_accessories[3];

    SDL_Texture *icon_weapon;
    SDL_Texture *icon_armor;
    SDL_Texture *icon_gear;
    SDL_Texture *icon_hp;
    SDL_Texture *icon_potions;

} Inventory;

void inventory_add(struct Player *p, Item item);
void inventory_remove(struct Player *p, int index);
void inventory_equip(struct Player *p, int index);
void inventory_init(struct Player *p);
void inventory_load_icons(SDL_Renderer *r, Inventory *ive);
void draw_inventory(SDL_Renderer *r, TTF_Font *font, Player *p);

#endif
