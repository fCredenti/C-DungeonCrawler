#ifndef MAP_H
#define MAP_H

#include "weapon.h"
#include "armor.h"

#include <SDL2/SDL.h>

typedef struct {
    int width, height;
    char *tiles;

    int start_x, start_y;

    SDL_Texture *floor[6];   // floor_1..6
    SDL_Texture *stair;      // scala
    SDL_Texture *walls[12];  // muri diversi
    SDL_Texture *decor_floor[2];
    SDL_Texture *decor_upper[2];
    SDL_Texture *decor_left[2];
    SDL_Texture* chest_closed[4];
    SDL_Texture* chest_opened[4];

    int stair_x, stair_y;
    int tile_size;          // 16
    int floor_number;
} Map;

struct Camera;  // forward declaration

void map_init(Map *map, int w, int h, int tile_size);
void map_free(Map *map);
void map_load_tilesets(Map *map, SDL_Renderer *r);
void map_generate(Map *map, unsigned int seed, int min_start_w, int min_start_h, Weapon weapons[], Armor armors[]);
void map_load_decorations(Map *map, SDL_Renderer *r);
int  map_is_walkable(Map *map, int x, int y);
void map_draw(Map *map, SDL_Renderer *renderer, struct Camera *cam);
int map_get_tile(Map *map, int x, int y);

#endif
