#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include "map.h"
#include "weapon.h"
#include "armor.h"
#include "inventory.h"


// 🔹 Dichiaro che esiste Camera per evitare cicli di includione
typedef struct Camera Camera;

typedef struct Player {
    float x, y;      // posizione
    float vx, vy;    // velocità
    int width, height;

    // Animazione idle
    SDL_Texture *idle_textures[4];
    int frame_count;
    int current_frame;
    float frame_timer;
    float frame_duration;
    int direction;   // 1 = sinistra, -1 = destra ,2 = sopra, -2 = sotto

    // Oggetti
    Inventory inventory;
    int inventory_count;
    int inventory_selected;  // indice item selezionato
    int inventory_visible;   // 0/1 per apri/chiudi inventario
    Weapon *sword;           // arma equipaggiata
    Armor *armor;            // armatura equipaggiata

    // Spada
    int attack_active;
    float attack_progress;  // 0.0 → 1.0
    float attack_duration;  // durata attacco in secondi
    float attack_angle;     // direzione dell'attacco
    float attack_arc;       // arco in gradi (es. 60°)

    float kb_x, kb_y;       // vettore knockback
    float kb_timer;         // tempo rimasto knockback
    float invincible_timer; // tempo di invulnerabilità

    int hp;                 // vita
    int max_hp;             // vita massima
    

} Player;

// Funzioni
void player_init(Player *p, SDL_Renderer *renderer, float x, float y);
void player_update(Player *p, Map *map, float delta, SDL_Renderer *renderer) ;
void player_draw(Player *p, SDL_Renderer *renderer, Camera *cam);
void player_free(Player *p);
void player_handle_input(Player *p, SDL_Event *e) ;
void player_attack(Player *p);
void check_stair(Player *p, Map *map, Weapon weapons[], Armor armors[]);

#endif // PLAYER_H
