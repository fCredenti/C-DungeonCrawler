// weapon.h
#pragma once
#include <SDL2/SDL.h>

#include "rarity.h"

#define MAX_WEAPON_EFFECTS 4
#define MAX_WEAPONS 28


typedef enum {
    EFFECT_NONE = 0,
    EFFECT_FIRE,
    EFFECT_POISON,
    EFFECT_LIFESTEAL,
    EFFECT_ICE
} WeaponEffect;

typedef struct {
    char name[64];
    SDL_Texture *texture;      // sprite della spada
    int base_damage;           // danno base
    Rarity rarity;       // rarità
    WeaponEffect effects[MAX_WEAPON_EFFECTS]; // effetti speciali
    int effect_count;          // numero effetti attivi
    int level;                 // livello arma
    float exp;                 // EXP accumulata
    float exp_to_next;         // EXP necessaria per il livello successivo
} Weapon;

// =======================================
// Funzioni per gestire le armi
// =======================================

// Crea una nuova arma
Weapon weapon_create(const char *name, SDL_Texture *texture, int base_damage, Rarity rarity, WeaponEffect effects[]) ;

// Aggiunge un effetto speciale all'arma
void weapon_add_effect(Weapon *w, WeaponEffect effect);

// Calcola il danno effettivo (puoi aggiungere bonus da effetti o livello)
int weapon_get_damage(Weapon *w);

// Aggiunge EXP all'arma, gestendo eventuale level up
void weapon_add_exp(Weapon *w, float amount);

// Restituisce il colore della rarità (utile per HUD)
SDL_Color weapon_get_rarity_color(Rarity rarity);

// carica tutte le spade nell’array
void weapon_load_all_swords(Weapon weapons[], SDL_Renderer* renderer);

// libera la memoria delle texture
void weapon_free_all(Weapon weapons[], int count);

// Restituisce una spada casuale
int random_rarity();
