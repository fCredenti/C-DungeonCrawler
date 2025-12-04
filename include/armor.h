#ifndef ARMOR_H
#define ARMOR_H

#include <SDL2/SDL.h>
#include "rarity.h"

#define MAX_ARMOR 10

typedef struct {
    char name[64];
    int defense;               // valore di difesa dell’armatura
    Rarity rarity;
    SDL_Texture *texture;
} Armor;

// Funzioni
Armor armor_create(const char* name, SDL_Texture *texture ,int defense, Rarity rarity);
void armor_free(Armor *armor);
int armor_get_defense(Armor *armor);
void armor_load_all(Armor armors[], SDL_Renderer *renderer) ;

#endif
