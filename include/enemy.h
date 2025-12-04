#ifndef ENEMY_H
#define ENEMY_H

#include "../include/player.h"
#include "../include/map.h"
#include <SDL2/SDL.h>

#define MAX_ENEMIES 200
#define ENEMY_FRAMES 4
#define TILE 16

#define MAX_DAMAGE_POPUPS 200

typedef struct {
    float x, y;           // posizione assoluta (pixel)
    float vx, vy;         // movimento
    float scale;          // scalatura
    float timer;          // tempo restante
    int value;            // danno
    SDL_Color color;      // colore
} DamagePopup;

extern DamagePopup dmg_popups[MAX_DAMAGE_POPUPS];

typedef enum {
    ENEMY_SKELETON = 0,
    ENEMY_SKELETON2,
    ENEMY_SKULL,
    ENEMY_VAMPIRE
} EnemyType;

typedef struct Enemy {
    float x, y;
    float vx, vy;
    int alive;
    int hp;
    int max_hp;
    float speed;
    float exp;
    EnemyType type;

    SDL_Texture* textures[ENEMY_FRAMES];
    SDL_Texture* healt[6];
    int frame_count;
    int current_frame;
    float frame_timer;
    float frame_duration;

    float kb_x, kb_y;       // vettore knockback
    float kb_timer;         // tempo rimasto knockback
    float invincible_timer; // tempo di invulnerabilità

    float poison_timer;
    float fire_timer;
    float ice_timer;
    float poison_accum;
    float fire_accum;
    float ice_accum;


    int frozen; // effetto gelo

    int damage;


} Enemy;

// Gestione nemici globali
extern Enemy enemies[MAX_ENEMIES];
extern int enemy_count;

void enemies_init(SDL_Renderer* renderer, Map* map);
void enemy_spawn(Enemy* e, Map* map, EnemyType type, SDL_Renderer* renderer);
void enemy_update(Enemy* e, Player* p, Map* map, float delta);
void enemy_draw(Enemy* e, SDL_Renderer* renderer, Map* map, Camera* cam, TTF_Font* font);
int enemy_can_move(Enemy* e, Map* map, float new_x, float new_y);
void enemy_free(Enemy* e);
void damage_popup_add(float x, float y, int value, SDL_Color color);



#endif
