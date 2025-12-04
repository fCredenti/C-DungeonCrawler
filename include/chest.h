// chest.h
#ifndef CHEST_H
#define CHEST_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "weapon.h"
#include "player.h"
#include "item.h"

#define MAX_CHEST_ITEMS 8
#define MAX_CHESTS 64

typedef struct {
    Item item;
    float x, y;          // posizione assoluta nella mappa
    float vx, vy;        // velocità quando "salta fuori"
    int picked;          // 0 = ancora a terra, 1 = preso
    int active;          // 1 = l’item esiste ed è renderizzabile
} ChestItem;


typedef struct Chest {
    float x, y;
    int opened;
    int frame_count;
    int current_frame;
    float frame_timer;
    float frame_duration;
    float anim_timer;

    SDL_Texture *textures_closed[4];
    SDL_Texture *textures_opened[4];

    ChestItem items[MAX_CHEST_ITEMS];
    int item_count;
} Chest;

extern Chest chests[MAX_CHESTS];
extern int chest_count;

// Funzioni
void chest_load_textures(SDL_Renderer* renderer, SDL_Texture* closed[], SDL_Texture* opened[]);
void chest_spawn(float x, float y, SDL_Texture* tex_closed[], SDL_Texture* tex_opened[],int frame_count,Weapon weapons[], int weapon_count,Armor armors[], int armor_count);
void chest_spawn_in_room(int room_x, int room_y, Map *map,Weapon weapons[], int weapon_count,SDL_Texture* tex_closed[], SDL_Texture* tex_opened[],int frame_count,Armor armors[], int armor_count);
void chest_add_item(Chest *c, Item item);
void chest_update(float delta, Map *map);
void draw_chests(SDL_Renderer *renderer, Camera *cam, Player *p, TTF_Font *font);
int player_near_chest_item(Player *p, ChestItem *item, Chest *c);
void chest_try_pick_item(Player *p);
void chest_try_drop_item(Player *p);
void handle_chest_interaction(Player *p);
void chest_reset_all();

#endif
