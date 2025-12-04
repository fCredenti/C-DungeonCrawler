
#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "map.h"
#include "player.h"
#include "camera.h"
#include "enemy.h"
#include "weapon.h"
#include "armor.h"

typedef struct 
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    TTF_Font *hud_font;
    int running;

    Map map;
    Player player;
    Camera cam;
    Enemy enemies[MAX_ENEMIES];
    Weapon weapons[MAX_WEAPONS];
    Armor armors[MAX_ARMOR];
    int enemy_count;

    unsigned int last_time;
} Game;

int game_init(Game *game, const char *title, int w, int h, unsigned int seed);
void game_run(Game *game);
void game_cleanup(Game *game);

#endif
