// weapon.c
#include "../include/weapon.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SDL2/SDL_image.h>


// =======================================
// Funzioni base
// =======================================
Weapon weapon_create(const char *name, SDL_Texture *texture,
                     int base_damage, Rarity rarity,
                     WeaponEffect effects[])
{
    Weapon w;
    memset(&w, 0, sizeof(Weapon)); // pulizia totale

    strncpy(w.name, name, sizeof(w.name));

    w.texture = texture;
    w.base_damage = base_damage;
    w.rarity = rarity;

    w.level = 1;
    w.exp = 0.0f;
    w.exp_to_next = 100.0f;
    w.effect_count = 0;

    for (int i = 0; i < MAX_WEAPON_EFFECTS; i++)
    {
        if (effects[i] == EFFECT_NONE)
            break;

        w.effects[w.effect_count++] = effects[i];
    }

    return w;
}


void weapon_add_effect(Weapon *w, WeaponEffect effect) {
    if (w->effect_count >= MAX_WEAPON_EFFECTS) return;
    w->effects[w->effect_count++] = effect;
}

// Esempio: calcolo danno effettivo in base al livello e rarità
int weapon_get_damage(Weapon *w) {
    float multiplier = 1.0f;
    switch (w->rarity) {
        case RARITY_COMMON:    multiplier = 1.0f; break;
        case RARITY_UNCOMMON:  multiplier = 1.1f; break;
        case RARITY_RARE:      multiplier = 1.25f; break;
        case RARITY_EPIC:      multiplier = 1.5f; break;
        case RARITY_LEGENDARY: multiplier = 2.0f; break;
    }
    return (int)(w->base_damage * multiplier * (1.0f + 0.1f * (w->level - 1)));
}

// Aggiunge EXP e gestisce il level up
void weapon_add_exp(Weapon *w, float amount) {
    w->exp += amount;
    while (w->exp >= w->exp_to_next) {
        w->exp -= w->exp_to_next;
        w->level++;
        w->exp_to_next = 100.0f * powf(1.25f, w->level - 1); // scala EXP necessaria per il prossimo livello
        printf("Arma '%s' è salita al livello %d!\n", w->name, w->level);
    }
}

// Colore della rarità
SDL_Color weapon_get_rarity_color(Rarity rarity) {
    switch(rarity) {
        case RARITY_COMMON:    return (SDL_Color){200, 200, 200, 255};
        case RARITY_UNCOMMON:  return (SDL_Color){0, 255, 0, 255};
        case RARITY_RARE:      return (SDL_Color){0, 128, 255, 255};
        case RARITY_EPIC:      return (SDL_Color){180, 0, 255, 255};
        case RARITY_LEGENDARY: return (SDL_Color){255, 165, 0, 255};
        default:               return (SDL_Color){255, 255, 255, 255};
    }
}

// =======================================
// Funzione helper: carica tutte le spade da array di path
// =======================================

static SDL_Texture* load_texture(SDL_Renderer* renderer, const char* path) {
    SDL_Surface* surf = IMG_Load(path);
    if (!surf) {
        SDL_Log("IMG_Load failed: %s", SDL_GetError());
        return NULL;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    return tex;
}

//=========================================================
// Funzione helper: carica tutte le spade da array di path
//=========================================================
void weapon_load_all_swords(Weapon weapons[], SDL_Renderer* renderer) 
{
    weapons[0]  = weapon_create("Fire Saber",        load_texture(renderer, "../assets/character/sword/sword_1.png"),  10, RARITY_COMMON,     (WeaponEffect[]){EFFECT_FIRE, EFFECT_NONE});
    weapons[1]  = weapon_create("Star Sword",        load_texture(renderer, "../assets/character/sword/sword_2.png"),  12, RARITY_COMMON,   (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[2]  = weapon_create("Ice Sword",         load_texture(renderer, "../assets/character/sword/sword_3.png"),  15, RARITY_COMMON,       (WeaponEffect[]){EFFECT_ICE, EFFECT_NONE});
    weapons[3]  = weapon_create("Poisonus",          load_texture(renderer, "../assets/character/sword/sword_4.png"),  18, RARITY_COMMON,       (WeaponEffect[]){EFFECT_POISON, EFFECT_NONE});
    weapons[4]  = weapon_create("Solar Swing",       load_texture(renderer, "../assets/character/sword/sword_5.png"),  20, RARITY_COMMON,  (WeaponEffect[]){EFFECT_FIRE, EFFECT_NONE});
    weapons[5]  = weapon_create("Moonlight",         load_texture(renderer, "../assets/character/sword/sword_6.png"),  11, RARITY_COMMON,     (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[6]  = weapon_create("Cursed Relic",      load_texture(renderer, "../assets/character/sword/sword_7.png"),  14, RARITY_COMMON,   (WeaponEffect[]){EFFECT_LIFESTEAL, EFFECT_NONE});
    weapons[7]  = weapon_create("Divine Relic",      load_texture(renderer, "../assets/character/sword/sword_8.png"),  16, RARITY_COMMON,       (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[8]  = weapon_create("Rose Blade",        load_texture(renderer, "../assets/character/sword/sword_9.png"),  17, RARITY_COMMON,       (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[9]  = weapon_create("Elegant Edge",      load_texture(renderer, "../assets/character/sword/sword_10.png"), 19, RARITY_COMMON,      (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[10] = weapon_create("Power Strike",      load_texture(renderer, "../assets/character/sword/sword_11.png"), 21, RARITY_COMMON,      (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[11] = weapon_create("Natural Blade",    load_texture(renderer, "../assets/character/sword/sword_12.png"), 23, RARITY_UNCOMMON, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[12] = weapon_create("Fragmented",       load_texture(renderer, "../assets/character/sword/sword_13.png"), 25, RARITY_UNCOMMON, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[13] = weapon_create("Magic Blade",      load_texture(renderer, "../assets/character/sword/sword_14.png"), 27, RARITY_UNCOMMON, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[14] = weapon_create("Wingfull",         load_texture(renderer, "../assets/character/sword/sword_15.png"), 29, RARITY_UNCOMMON, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[15] = weapon_create("Knight Pale",      load_texture(renderer, "../assets/character/sword/sword_16.png"), 31, RARITY_UNCOMMON, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[16] = weapon_create("Zappy",            load_texture(renderer, "../assets/character/sword/sword_17.png"), 33, RARITY_UNCOMMON, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[17] = weapon_create("Justice Scale",    load_texture(renderer, "../assets/character/sword/sword_18.png"), 35, RARITY_RARE, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[18] = weapon_create("Many Blade",       load_texture(renderer, "../assets/character/sword/sword_19.png"), 37, RARITY_RARE, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[19] = weapon_create("Glowing Stick",    load_texture(renderer, "../assets/character/sword/sword_20.png"), 39, RARITY_RARE, (WeaponEffect[]){EFFECT_FIRE, EFFECT_NONE}); // tema luce/fuoco
    weapons[20] = weapon_create("Dragon Slayer",    load_texture(renderer, "../assets/character/sword/sword_21.png"), 41, RARITY_RARE, (WeaponEffect[]){EFFECT_FIRE, EFFECT_NONE});
    weapons[21] = weapon_create("Guardian",         load_texture(renderer, "../assets/character/sword/sword_22.png"), 43, RARITY_EPIC, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[22] = weapon_create("Sinister Edge",    load_texture(renderer, "../assets/character/sword/sword_23.png"), 45, RARITY_EPIC, (WeaponEffect[]){EFFECT_POISON, EFFECT_NONE});
    weapons[23] = weapon_create("Ancient",          load_texture(renderer, "../assets/character/sword/sword_24.png"), 47, RARITY_EPIC, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[24] = weapon_create("Ceremonial",       load_texture(renderer, "../assets/character/sword/sword_25.png"), 49, RARITY_EPIC, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[25] = weapon_create("Royal",            load_texture(renderer, "../assets/character/sword/sword_26.png"), 51, RARITY_LEGENDARY, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
    weapons[26] = weapon_create("Ocean Shell",      load_texture(renderer, "../assets/character/sword/sword_27.png"), 53, RARITY_LEGENDARY, (WeaponEffect[]){EFFECT_ICE, EFFECT_NONE}); // tema acqua/ghiaccio
    weapons[27] = weapon_create("Jewish Blade",     load_texture(renderer, "../assets/character/sword/sword_28.png"), 55, RARITY_LEGENDARY, (WeaponEffect[]){EFFECT_NONE, EFFECT_NONE});
}
// =======================================
// Prende la spada randomica in base alla rarità
// =======================================
int random_rarity() 
{
    int roll = rand() % 100;  // 0..99
    if (roll < 45)  return rand() % 10;
    if (roll < 60)  return 10 + rand() % 6;
    if (roll < 85)  return 16+ rand() % 4;
    if (roll < 95)  return 20 + rand() % 4;
    if (roll < 99)  return 24 + rand() % 3;
    return 27;
}


// =======================================
// Pulisce tutte le texture delle spade
// =======================================

void weapon_free_all(Weapon weapons[], int count) {
    for (int i = 0; i < count; i++) {
        if (weapons[i].texture)
            SDL_DestroyTexture(weapons[i].texture);
    }
}
