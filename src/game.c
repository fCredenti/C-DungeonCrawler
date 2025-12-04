#include "../include/game.h"
#include "../include/utils.h"
#include "../include/camera.h"
#include "../include/map.h"
#include "../include/enemy.h"
#include "../include/weapon.h"
#include "../include/chest.h"
#include "../include/armor.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <SDL_ttf.h>
#include <SDL_image.h>


#define MAX_DYNAMIC_ENEMIES 30   // massimo nemici totali in mappa
#define ENEMY_SPAWN_INTERVAL 1.0f // ogni secondoi spawn di un nemico

int game_init(Game *game, const char *title, int w, int h, unsigned int seed)
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 0;
    if (IMG_Init(IMG_INIT_PNG) == 0) SDL_Log("Errore IMG_Init: %s", IMG_GetError()); 

    game->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED,
                                    SDL_WINDOWPOS_CENTERED, w, h, 0);
    if (!game->window) return 0;

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_ACCELERATED);
    if (!game->renderer) return 0;

    game->running = 1;

    if (TTF_Init() == -1) {
    printf("Errore TTF_Init: %s\n", TTF_GetError());
    exit(1);
    }

    game->hud_font = TTF_OpenFont("../assets/font/ByteBounce.ttf", 24);
    if (!game->hud_font) {
        printf("Errore caricamento font: %s\n", TTF_GetError());
    }

    // inizializza mappa PRIMA di caricare textures che la usano
    map_init(&game->map, 200, 120, 16);
    map_load_tilesets(&game->map, game->renderer);
    map_load_decorations(&game->map, game->renderer);

    // carica le textures delle chest SOLO DOPO che la struct map è inizializzata
    chest_load_textures(game->renderer, game->map.chest_closed, game->map.chest_opened);

    // carica tutte le armi (texture ecc.) PRIMA di generare la mappa/chest
    weapon_load_all_swords(game->weapons, game->renderer);

    // carica le texture delle armature
    armor_load_all(game->armors, game->renderer);

    // ora genera la mappa: inside map_generate puoi spawnare chest usando game->weapons correttamente
    map_generate(&game->map, seed, w / 16, h / 16, game->weapons, game->armors);

    // camera
    game->cam.width = w;
    game->cam.height = h;
    game->cam.x = 0;
    game->cam.y = 0;
    game->cam.zoom = 2;

    // player al centro della prima stanza
    float px = (game->map.start_x + 0.5f) * TILE;
    float py = (game->map.start_y + 0.5f) * TILE;
    player_init(&game->player, game->renderer, px, py);
    inventory_load_icons(game->renderer, &game->player.inventory);
    game->player.sword = &game->weapons[0];
    // inizializza nemici
    srand(seed);
    enemy_count = 0; // inizialmente nessun nemico
    game->last_time = SDL_GetTicks();
    return 1;
}

// spawn singolo nemico casuale
void spawn_enemy(SDL_Renderer* renderer, Map* map) {
    if (enemy_count >= MAX_DYNAMIC_ENEMIES) return;

    int rx, ry;
    do {
        rx = rand() % map->width;
        ry = rand() % map->height;
    } while (!map_is_walkable(map, rx, ry));

    float ex = rx * TILE + TILE / 2;
    float ey = ry * TILE + TILE / 2;

    EnemyType type = rand() % 4; // uno dei 4 tipi
    enemy_spawn(&enemies[enemy_count], map, type, renderer);
    enemies[enemy_count].x = ex;
    enemies[enemy_count].y = ey;

    enemy_count++;
}


void draw_floor_number(SDL_Renderer *renderer, TTF_Font *font, Map *map) {
    char text[32];
    snprintf(text, sizeof(text), "Piano %d", map->floor_number);

    SDL_Color white = {255, 255, 255, 255};

    SDL_Surface *surface = TTF_RenderText_Solid(font, text, white);
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);

    SDL_Rect dst = {20, 20, surface->w, surface->h};
    SDL_RenderCopy(renderer, texture, NULL, &dst);

    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}


void game_run(Game *game)
{
    SDL_Event e;
    float spawn_timer = 0.0f; // timer per spawn nemici

    while (game->running) {
        unsigned int current_time = SDL_GetTicks();
        float delta = (current_time - game->last_time) / 1000.0f;
        game->last_time = current_time;

        spawn_timer += delta;
        if (spawn_timer >= ENEMY_SPAWN_INTERVAL) {
            spawn_enemy(game->renderer, &game->map);
            spawn_timer = 0.0f;
        }

        // --- Eventi ---
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) game->running = 0;
            if (e.type == SDL_MOUSEWHEEL) {
                if (e.wheel.y > 0) game->cam.zoom += 1;
                else if (e.wheel.y < 0) game->cam.zoom -= 1;
                if (game->cam.zoom < 1) game->cam.zoom = 1;
                if (game->cam.zoom > 4) game->cam.zoom = 4;
            }
            player_handle_input(&game->player, &e);
        }

        player_update(&game->player, &game->map, delta, game->renderer);
        // Aggiorna chest
        chest_update(delta, &game->map);

        // Controlla interazione player-chest
         handle_chest_interaction(&game->player);


        check_stair(&game->player, &game->map, game->weapons, game->armors);

        for (int i = 0; i < enemy_count; i++) {
            enemy_update(&enemies[i], &game->player, &game->map ,delta);

            // collisione base (danno)
            float dx = fabsf(enemies[i].x - game->player.x);
            float dy = fabsf(enemies[i].y - game->player.y);
            float dist = sqrtf(dx*dx + dy*dy);

            if (dist < 20) 
            {
                printf("Il player è stato colpito da un nemico!\n");
            }
        }

        camera_update(&game->cam, &game->player, &game->map, delta);

        // --- Render ---
        SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 255);
        SDL_RenderClear(game->renderer);

        map_draw(&game->map, game->renderer, &game->cam);
        player_draw(&game->player, game->renderer, &game->cam);

        for (int i = 0; i < enemy_count; i++)
            enemy_draw(&enemies[i], game->renderer, &game->map, &game->cam, game->hud_font);
        
        

        draw_chests(game->renderer, &game->cam, &game->player, game->hud_font);
        if(game->player.inventory_visible) draw_inventory(game->renderer, game->hud_font, &game->player);
        draw_floor_number(game->renderer, game->hud_font, &game->map);
        
        SDL_RenderPresent(game->renderer);
        SDL_Delay(16);
    }
}
void game_cleanup(Game *game)
{
    // libera tutte le texture dei nemici
    for (int i = 0; i < enemy_count; i++) {
        enemy_free(&enemies[i]);
    }

    // resetta il contatore nemici
    enemy_count = 0;

    // libera mappa
    map_free(&game->map);
    
    // distrugge renderer e finestra
    if (game->renderer) SDL_DestroyRenderer(game->renderer);
    if (game->window) SDL_DestroyWindow(game->window);
    TTF_CloseFont(game->hud_font);
    TTF_Quit();

    // chiude SDL
    SDL_Quit();
}
