#include "../include/camera.h"
#include "../include/chest.h"
#include "../include/map.h"
#include "../include/armor.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SDL2/SDL_image.h>

#define MAX_ROOMS 20
#define ROOM_MIN 4
#define ROOM_MAX 12

typedef struct { int x, y, w, h; } Room;

/* -------------------------------------------------------------------------- */
/*                               CARVE DI BASE                                */
/* -------------------------------------------------------------------------- */

static void carve_room(Map *map, Room r) {
    for (int y = r.y; y < r.y + r.h; y++)
        for (int x = r.x; x < r.x + r.w; x++)
            if (x >= 0 && x < map->width && y >= 0 && y < map->height)
                map->tiles[y * map->width + x] = '.';
}

// Corridoi più spessi e con buffer laterale
static void carve_h(Map *map, int x1, int x2, int y, int thickness) {
    if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }

    int buffer = 1; // spazio intorno al corridoio

    for (int dy = -buffer; dy < thickness + buffer; dy++) {
        int yy = y + dy;
        if (yy < 0 || yy >= map->height) continue;

        for (int x = x1 - buffer; x <= x2 + buffer; x++) {
            if (x < 0 || x >= map->width) continue;

            // Corridoio vero e proprio
            if (dy >= 0 && dy < thickness)
                map->tiles[yy * map->width + x] = '.';
            else {
                // margine: lascia il muro originale o spazio vuoto
                if (map->tiles[yy * map->width + x] == '.')
                    map->tiles[yy * map->width + x] = '.';
            }
        }
    }
}

static void carve_v(Map *map, int y1, int y2, int x, int thickness) {
    if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }

    int buffer = 1; // spazio intorno al corridoio

    for (int dx = -buffer; dx < thickness + buffer; dx++) {
        int xx = x + dx;
        if (xx < 0 || xx >= map->width) continue;

        for (int y = y1 - buffer; y <= y2 + buffer; y++) {
            if (y < 0 || y >= map->height) continue;

            if (dx >= 0 && dx < thickness)
                map->tiles[y * map->width + xx] = '.';
            else {
                if (map->tiles[y * map->width + xx] == '.')
                    map->tiles[y * map->width + xx] = '.';
            }
        }
    }
}


static int hash_xy(int x, int y) {
    unsigned int h = x * 374761393u + y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (int)(h & 0x7FFFFFFF);
}

/* -------------------------------------------------------------------------- */
/*                                GENERAZIONE                                 */
/* -------------------------------------------------------------------------- */

static void thicken_walls(Map *map) {
    char *copy = malloc(map->width * map->height);
    memcpy(copy, map->tiles, map->width * map->height);

    for (int y = 1; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 1; x++) {
            if (copy[y * map->width + x] == '.') {
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = x + dx;
                        int ny = y + dy;
                        if (copy[ny * map->width + nx] == ' ') {
                            map->tiles[ny * map->width + nx] = '#';
                        }
                    }
                }
            }
        }
    }

    free(copy);
}


static int intersects_with_margin(Room *a, Room *b, int margin) {
    return (a->x - margin <= b->x + b->w + margin &&
            a->x + a->w + margin >= b->x - margin &&
            a->y - margin <= b->y + b->h + margin &&
            a->y + a->h + margin >= b->y - margin);
}

void map_generate(Map *map, unsigned int seed, int min_start_w, int min_start_h, Weapon weapons[], Armor armors[]) 
{
    chest_reset_all();
    srand(seed);

    Room rooms[MAX_ROOMS];
    int room_count = 0;

    // --- Stanza iniziale ---
    Room start;
    start.w = (min_start_w > ROOM_MAX) ? min_start_w : ROOM_MAX;
    start.h = (min_start_h > ROOM_MAX) ? min_start_h : ROOM_MAX;

    if (start.w > map->width - 6) start.w = map->width - 6;
    if (start.h > map->height - 6) start.h = map->height - 6;

    start.x = 3 + rand() % (map->width - start.w - 6);
    start.y = 3 + rand() % (map->height - start.h - 6);

    carve_room(map, start);
    rooms[room_count++] = start;

    int attempts = 0;
    while (room_count < MAX_ROOMS && attempts < 1500) {
        attempts++;

        Room r;
        r.w = ROOM_MIN + rand() % (ROOM_MAX - ROOM_MIN + 1);
        r.h = ROOM_MIN + rand() % (ROOM_MAX - ROOM_MIN + 1);
        r.x = 3 + rand() % (map->width - r.w - 6);
        r.y = 3 + rand() % (map->height - r.h - 6);

        int ok = 1;
        for (int i = 0; i < room_count; i++) {
            if (intersects_with_margin(&r, &rooms[i], 3)) { ok = 0; break; }
        }
        if (!ok) continue;

        carve_room(map, r);

        // --- Collegamento ---
        int pcx = rooms[room_count - 1].x + rooms[room_count - 1].w / 2;
        int pcy = rooms[room_count - 1].y + rooms[room_count - 1].h / 2;
        int ncx = r.x + r.w / 2;
        int ncy = r.y + r.h / 2;

        if (rand() % 2) {
            carve_h(map, pcx, ncx, pcy, 3);
            carve_v(map, pcy, ncy, ncx, 3);
        } else {
            carve_v(map, pcy, ncy, pcx, 3);
            carve_h(map, pcx, ncx, ncy, 3);
        }

        rooms[room_count++] = r;
    }

    // --- Rimozione muri isolati ---
    for (int y = 1; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 1; x++) {
            if (map->tiles[y * map->width + x] == '#') {
                int dot = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++)
                        if (map->tiles[(y + dy) * map->width + (x + dx)] == '.')
                            dot++;
                if (dot >= 6)
                    map->tiles[y * map->width + x] = '.';
            }
        }
    }

    thicken_walls(map);

    map->start_x = start.x + start.w / 2;
    map->start_y = start.y + start.h / 2;

    // Trova una posizione valida per la scala
    int stair_x = 0, stair_y = 0;
    for (int tries = 0; tries < 1000; tries++) {
        int x = rand() % map->width;
        int y = rand() % map->height;
        if (map->tiles[y * map->width + x] == '.') {
            // Evita di metterla troppo vicina alla stanza di partenza
            if (abs(x - map->start_x) + abs(y - map->start_y) > 10) {
                stair_x = x;
                stair_y = y;
                break;
            }
        }
    }
    map->stair_x = stair_x;
    map->stair_y = stair_y;

    for (int i = 0; i < room_count; i++)
    {
        int cx = rooms[i].x + 1 + rand() % (rooms[i].w - 3);
        int cy = rooms[i].y + 1 + rand() % (rooms[i].h - 3);
        chest_spawn_in_room(cx, cy, map, weapons, MAX_WEAPONS, map->chest_closed, map->chest_opened, 4, armors, MAX_ARMOR);

    }

}

int map_get_tile(Map *map, int x, int y) 
{
    switch (map->tiles[y * map->width + x]) 
    {
        case '#': return 1;
        case '.': return 0;
        default: return -1;    
    }
}

/* -------------------------------------------------------------------------- */
/*                             INIT / CLEANUP                                  */
/* -------------------------------------------------------------------------- */

void map_init(Map *map, int w, int h, int tile_size) {
    map->width = w;
    map->height = h;
    map->tile_size = tile_size;
    map->tiles = malloc(w * h);
    memset(map->tiles, ' ', w * h);
    map->start_x = map->start_y = 0;
    map->floor_number +=1;
}

void map_free(Map *map) {
    if (map->tiles) free(map->tiles);
    for (int i = 0; i < 6; i++)
        if (map->floor[i]) SDL_DestroyTexture(map->floor[i]);
    if (map->stair) SDL_DestroyTexture(map->stair);
    for (int i = 0; i < 12; i++)
        if (map->walls[i]) SDL_DestroyTexture(map->walls[i]);
}

/* -------------------------------------------------------------------------- */
/*                              TILESET LOADING                                */
/* -------------------------------------------------------------------------- */

static SDL_Texture* load_texture(SDL_Renderer *r, const char *path) {
    SDL_Surface *surf = IMG_Load(path);
    if (!surf) {
        SDL_Log("IMG_Load error: %s", IMG_GetError());
        return NULL;
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);
    return tex;
}

void map_load_tilesets(Map *map, SDL_Renderer *r) {
    char path[256];
    for (int i = 0; i < 6; i++) {
        snprintf(path, sizeof(path), "../assets/dungeon/floor/floor_%d.png", i + 1);
        map->floor[i] = load_texture(r, path);
    }
    map->stair = load_texture(r, "../assets/dungeon/floor/stair.png");

    const char *wall_files[12] = {
        "../assets/dungeon/muri/muro_alto_1.png",
        "../assets/dungeon/muri/muro_alto_2.png",
        "../assets/dungeon/muri/muro_angolo_alto_sinistra.png",
        "../assets/dungeon/muri/muro_angolo_basso_destra.png",
        "../assets/dungeon/muri/muro_angolo_basso_sinistra.png",
        "../assets/dungeon/muri/muro_basso_1.png",
        "../assets/dungeon/muri/muro_basso_2.png",
        "../assets/dungeon/muri/muro_destra_1.png",
        "../assets/dungeon/muri/muro_destra_2.png",
        "../assets/dungeon/muri/muro_sinistra_1.png",
        "../assets/dungeon/muri/muro_sinistra_2.png",
        "../assets/dungeon/muri/muro_angolo_alto_destra.png"
    };
    for (int i = 0; i < 12; i++)
        map->walls[i] = load_texture(r, wall_files[i]);
}

void map_load_decorations(Map *map, SDL_Renderer *r) {
    map->decor_floor[0] = load_texture(r, "../assets/dungeon/decorazioni/floor_dec_1.png");
    map->decor_floor[1] = load_texture(r, "../assets/dungeon/decorazioni/floor_dec_2.png");

    map->decor_upper[0] = load_texture(r, "../assets/dungeon/decorazioni/upper_wall_dec_1.png");
    map->decor_upper[1] = load_texture(r, "../assets/dungeon/decorazioni/upper_wall_dec_2.png");

    map->decor_left[0]  = load_texture(r, "../assets/dungeon/decorazioni/wall_left_side_dec.png");
    map->decor_left[1]  = load_texture(r, "../assets/dungeon/decorazioni/wall_side_dec_1.png");
}

/* -------------------------------------------------------------------------- */
/*                               DRAW MAP                                      */
/* -------------------------------------------------------------------------- */

int map_is_walkable(Map *map, int tx, int ty)
{
    if (tx < 0 || ty < 0 || tx >= map->width || ty >= map->height)
        return 0;


    char tile = map->tiles[ty * map->width + tx];
    return tile == '.';  
}



static int choose_wall_index(Map *m, int x, int y) {
    int N = (y > 0 && m->tiles[(y - 1) * m->width + x] == '.');
    int S = (y < m->height - 1 && m->tiles[(y + 1) * m->width + x] == '.');
    int W = (x > 0 && m->tiles[y * m->width + (x - 1)] == '.');
    int E = (x < m->width - 1 && m->tiles[y * m->width + (x + 1)] == '.');

    // Nessun pavimento vicino → muro isolato
    if (!N && !S && !W && !E) return 11; // muro_angolo_alto_destra.png

    // Angoli
    if (N && !S && W && !E) return 11;   // sopra + sinistra → muro_angolo_alto_sinistra.png
    if (N && !S && !W && E) return 2;  // sopra + destra → muro_angolo_alto_destra.png
    if (!N && S && W && !E) return 3;   // sotto + sinistra → muro_angolo_basso_sinistra.png
    if (!N && S && !W && E) return 4;   // sotto + destra → muro_angolo_basso_destra.png

    // Bordi singoli
    if (N && !S && !W && !E) return 0;  // solo sopra → muro_alto_1.png
    if (!N && S && !W && !E) return 1;  // solo sotto → muro_basso_1.png
    if (!N && !S && W && !E) return 9;  // solo a sinistra → muro_sinistra_1.png
    if (!N && !S && !W && E) return 7;  // solo a destra → muro_destra_1.png

    // Orizzontali / verticali
    if (!N && !S && W && E) return 8;   // sinistra + destra → muro_destra_2.png / muro_sinistra_2.png
    if (N && S && !W && !E) return 0;   // sopra + sotto → muro_alto_1.png / muro_basso_1.png

    // T aperte
    if (N && S && W && !E) return 10;   // sopra + sotto + sinistra → muro_sinistra_2.png
    if (N && S && !W && E) return 6;    // sopra + sotto + destra → muro_basso_2.png

    return 11; // Default
}

void map_draw(Map *map, SDL_Renderer *renderer, Camera *cam) 
{
    const int TS = map->tile_size;
    const float Z = cam->zoom;
    SDL_Rect dst = {0, 0, (int)(TS * Z), (int)(TS * Z)};
    int tiles_x = cam->width  / (TS * Z) + 2;
    int tiles_y = cam->height / (TS * Z) + 2;
    int sx = cam->x / TS;
    int sy = cam->y / TS;
    int ex = sx + tiles_x;
    int ey = sy + tiles_y;

    for (int y = sy; y < ey; y++) {
        for (int x = sx; x < ex; x++) {
            if (x < 0 || y < 0 || x >= map->width || y >= map->height) continue;
            char t = map->tiles[y * map->width + x];
            dst.x = (int)((x * TS - cam->x) * Z);
            dst.y = (int)((y * TS - cam->y) * Z);

            if (t == '.') {
                int idx = (x + y) % 6;
                SDL_RenderCopy(renderer, map->floor[idx], NULL, &dst);
                int h = hash_xy(x, y) % 100;
                if (h < 2) {
                    int d = hash_xy(x + 5, y + 3) % 2;
                    SDL_RenderCopy(renderer, map->decor_floor[d], NULL, &dst);
                }
            }

            if (t == '#') {
                int wallIdx = choose_wall_index(map, x, y);
                SDL_RenderCopy(renderer, map->walls[wallIdx], NULL, &dst);
                int h = hash_xy(x, y) % 100;
                if (h < 4) {
                    int u = hash_xy(x + 12, y - 4) % 2;
                    SDL_RenderCopy(renderer, map->decor_upper[u], NULL, &dst);
                }
            }
            // Disegna la scala
            SDL_Rect dst_stair = 
            {
                (int)((map->stair_x * map->tile_size - cam->x) * Z),
                (int)((map->stair_y * map->tile_size - cam->y) * Z),
                (int)(map->tile_size * Z),
                (int)(map->tile_size * Z)
            };
            if (map->stair)
                SDL_RenderCopy(renderer, map->stair, NULL, &dst_stair);

        }
    }
}