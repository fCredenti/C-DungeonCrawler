// src/player.c
#include "../include/player.h"
#include "../include/camera.h"
#include "../include/enemy.h"
#include "../include/chest.h"
#include "../include/map.h"
#include "../include/weapon.h"
#include "../include/inventory.h"
#include "../include/armor.h"

#include <SDL2/SDL_image.h>
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define TILE 16
#define SPEED 240.0f // pixel/sec

// --------------------- Utility: load texture ---------------------
static SDL_Texture* load_texture(SDL_Renderer *renderer, const char *path) {
    SDL_Surface *surf = IMG_Load(path);
    if (!surf) {
        SDL_Log("IMG_Load failed: %s", IMG_GetError());
        return NULL;
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    return tex;
}

// --------------------- Init ---------------------
void player_init(Player *p, SDL_Renderer *renderer, float x, float y) {
    p->max_hp = 100;
    p->hp = p->max_hp;
    p->x = x;
    p->y = y;
    p->vx = p->vy = 0;
    p->width = (int)(TILE * 1.5f);
    p->height = (int)(TILE * 1.5f);
    p->direction = -1;

    // Idle textures
    p->idle_textures[0] = load_texture(renderer, "../assets/character/idle/priest1.png");
    p->idle_textures[1] = load_texture(renderer, "../assets/character/idle/priest2.png");
    p->idle_textures[2] = load_texture(renderer, "../assets/character/idle/priest3.png");
    p->idle_textures[3] = load_texture(renderer, "../assets/character/idle/priest4.png");
    p->frame_count = 4;
    p->current_frame = 0;
    p->frame_timer = 0;
    p->frame_duration = 0.15f;

    // Attack
    p->attack_active = 0;
    p->attack_progress = 0.0f;
    p->attack_duration = 0.3f;
    p->attack_arc = 150.0f;

    // Knockback / invulnerability
    p->kb_x = p->kb_y = 0.0f;
    p->kb_timer = 0.0f;
    p->invincible_timer = 0.0f;
}

// --------------------- Attack trigger ---------------------
void player_attack(Player *p) {
    if (p->attack_active) return;

    p->attack_active = 1;
    p->attack_progress = 0.0f;

    // compute angle from velocity (fallback to right)
    float vx = p->vx;
    float vy = p->vy;
    if (vx == 0 && vy == 0) vx = 1.0f;

    p->attack_angle = atan2f(vy, vx) * 180.0f / M_PI;
}

// --------------------- Player takes damage (sets knockback & invul) ---------------------
void player_take_damage(Player *p, Enemy *e, Map *map) {
    if (p->invincible_timer > 0.0f) return;

    // center positions
    float px = p->x + p->width / 2.0f;
    float py = p->y + p->height / 2.0f;
    float ex = e->x + TILE / 2.0f;
    float ey = e->y + TILE / 2.0f;

    float dx = px - ex;
    float dy = py - ey;
    float dist = sqrtf(dx*dx + dy*dy);

    if (dist <= TILE) {
        // Imposta knockback (logica di collisione al movimento)
        float kb_strength = 100.0f; // pixels/sec
        if (dist == 0.0f) { dx = 1.0f; dist = 1.0f; } // evita div0

        p->kb_x = (dx / dist) * kb_strength;
        p->kb_y = (dy / dist) * kb_strength;
        p->kb_timer = 0.2f;

        // invulnerabilità
        p->invincible_timer = 0.6f;

        // riduci HP se vuoi (commentato per ora)
        if(p->armor != NULL) 
        {
            int damage = e->damage - p->armor->defense;
            if (damage > 0)
                p->hp -= damage;    
        }else
        {
            p->hp -= e->damage;
        }
    }
}

// --------------------- Update attack progress ---------------------
void update_attack(Player *p, float delta) {
    if (!p->attack_active) return;

    p->attack_progress += delta / p->attack_duration;
    if (p->attack_progress >= 1.0f) {
        p->attack_progress = 0.0f;
        p->attack_active = 0;
    }
}

// --------------------- Sword collision vs enemies ---------------------
void check_sword_collision(Player *p, Map *map, SDL_Renderer *renderer)
{
    if (!p->attack_active) return;

    const float range = 40.0f;

    for (int i = 0; i < enemy_count; i++) {
        Enemy *e = &enemies[i];
        if (!e->alive) continue;
        if (e->invincible_timer > 0.0f) continue;

        float dx = (e->x + TILE/2.0f) - (p->x + p->width/2.0f);
        float dy = (e->y + TILE/2.0f) - (p->y + p->height/2.0f);
        float dist = sqrtf(dx*dx + dy*dy);

        if (dist < range) {
            // Calcola danno
            int damage = weapon_get_damage(p->sword);
            e->hp -= damage;
            SDL_Color c = {255, 0, 0, 255};
            damage_popup_add(e->x + TILE/2, e->y, damage, c);

            // Effetti arma
            for (int j = 0; j < MAX_WEAPON_EFFECTS; j++) {
                if (p->sword->effects[j] == EFFECT_NONE) break;
                switch (p->sword->effects[j]) {
                    case EFFECT_FIRE:   e->fire_timer = 3.0f; break;
                    case EFFECT_POISON: e->poison_timer = 3.0f; break;
                    case EFFECT_LIFESTEAL: break;
                    case EFFECT_ICE:    e->ice_timer = 0.5f; break;
                    default: break;
                }
            }

            // knockback
            float kb_strength = 50.0f;
            if (dist == 0.0f) { dx = 1.0f; dist = 1.0f; }
            e->kb_x = (dx / dist) * kb_strength;
            e->kb_y = (dy / dist) * kb_strength;
            e->kb_timer = 0.2f;

            e->invincible_timer = 0.2f;

            if (e->hp <= 0) {
                e->alive = 0;
                weapon_add_exp(p->sword, e->exp);
                enemy_count--;
            }
        }
    }
}

// --------------------- Collision helper: checks whole bbox in tile coords ---------------------
static int player_can_move(Map *map, Player *p, float new_x, float new_y) {
    int left   = (int)floor(new_x / TILE);
    int right  = (int)floor((new_x + p->width - 1) / TILE);
    int top    = (int)floor(new_y / TILE);
    int bottom = (int)floor((new_y + p->height - 1) / TILE);

    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            if (!map_is_walkable(map, x, y))
                return 0;
        }
    }
    return 1;
}

// --------------------- Update per frame ---------------------
void player_update(Player *p, Map *map, float delta, SDL_Renderer *renderer) 
{
    // Invulnerability timer
    if (p->invincible_timer > 0.0f)
        p->invincible_timer -= delta;

    // Knockback processing (preemptive)
    if (p->kb_timer > 0.0f) 
    {
        float dt = delta;
        float nx = p->x + p->kb_x * dt;
        float ny = p->y + p->kb_y * dt;

        // check movement axis-separated (prevents corner clipping)
        if (player_can_move(map, p, nx, p->y)) p->x = nx;
        if (player_can_move(map, p, p->x, ny)) p->y = ny;

        p->kb_timer -= dt;
        return; // ignore regular input while knocked back
    }

    // Check collisions with enemies (may set knockback)
    for (int i = 0; i < enemy_count; i++) {
        if (enemies[i].alive)
            player_take_damage(p, &enemies[i], map);
    }

    // Input (continuous)
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    p->vx = p->vy = 0;
    if (keys[SDL_SCANCODE_W]) p->vy = -SPEED;
    if (keys[SDL_SCANCODE_S]) p->vy =  SPEED;
    if (keys[SDL_SCANCODE_A]) p->vx = -SPEED;
    if (keys[SDL_SCANCODE_D]) p->vx =  SPEED;

    float new_x = p->x + p->vx * delta;
    float new_y = p->y + p->vy * delta;

    if (player_can_move(map, p, new_x, p->y)) p->x = new_x;
    if (player_can_move(map, p, p->x, new_y)) p->y = new_y;

    // animation idle
    p->frame_timer += delta;
    if (p->frame_timer >= p->frame_duration) {
        p->frame_timer = 0;
        p->current_frame = (p->current_frame + 1) % p->frame_count;
    }

    // attack update and checks
    update_attack(p, delta);
    check_sword_collision(p, map, renderer);
}

// --------------------- Draw attack (unchanged but cleaned) ---------------------
void draw_attack(Player *p, SDL_Renderer *renderer, Camera *cam)
{
    Weapon *weapon = p->sword;
    if (!p->attack_active || !weapon || !weapon->texture) return;

    float px = (p->x - cam->x) * cam->zoom;
    float py = (p->y - cam->y) * cam->zoom;

    float sword_w = 22 * cam->zoom;
    float sword_h = 28 * cam->zoom;

    float pivot_x = 12;
    float pivot_y = 32;

    SDL_Point center = { (int)(pivot_x * cam->zoom), (int)(pivot_y * cam->zoom) };

    SDL_Rect dest = {
        (int)(px + p->width * cam->zoom / 2 - center.x),
        (int)(py + p->height * cam->zoom / 2 - center.y),
        (int)sword_w,
        (int)sword_h
    };

    float base_start = 0.0f, base_end = 0.0f;
    switch (p->direction) {
        case 2:  base_start = 270.0f; base_end = 90.0f; break;
        case -2: base_start = 90.0f;  base_end = 270.0f; break;
        case -1: base_start = 0.0f;   base_end = 180.0f; break;
        case 1:  base_start = 180.0f; base_end = 0.0f; break;
        default: base_start = 0.0f; base_end = 180.0f; break;
    }

    float s = base_start, e = base_end;
    if (e < s) e += 360.0f;

    float t = p->attack_progress;
    float ease = t * t * (3 - 2 * t);
    float final_angle = s + ease * (e - s);

    SDL_RenderCopyEx(renderer, weapon->texture, NULL, &dest, final_angle, &center, SDL_FLIP_NONE);
}

// --------------------- Draw player ---------------------
void player_draw(Player *p, SDL_Renderer *renderer, Camera *cam)
{
    SDL_Texture *tex = p->idle_textures[p->current_frame];

    SDL_Rect dest = {
        (int)((p->x - cam->x) * cam->zoom),
        (int)((p->y - cam->y) * cam->zoom),
        (int)(p->width * cam->zoom),
        (int)(p->height * cam->zoom)
    };

    SDL_RenderCopyEx(renderer, tex, NULL, &dest, 0, NULL,
                     p->direction == 1 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);

    // invul flash
    if (p->invincible_timer > 0.0f) {
        float t = p->invincible_timer;
        float freq = 10.0f;
        float flash = (sinf(t * freq * 2 * M_PI) * 0.5f + 0.5f) * 255.0f;
        Uint8 alpha = (Uint8)flash;

        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(tex, 255, 255, 255);
        SDL_SetTextureAlphaMod(tex, alpha);

        SDL_RenderCopyEx(renderer, tex, NULL, &dest, 0, NULL,
                         p->direction == 1 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);

        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureColorMod(tex, 255, 255, 255);
        SDL_SetTextureAlphaMod(tex, 255);
    }

    // draw attack
    draw_attack(p, renderer, cam);
}

// --------------------- Input handling (improved) ---------------------
void player_handle_input(Player *p, SDL_Event *e)
{
    int pressed = (e->type == SDL_KEYDOWN);

    switch (e->key.keysym.sym) {
        case SDLK_w:
            p->vy = pressed ? -SPEED : (p->vy < 0 ? 0 : p->vy);
            if (pressed) p->direction = 2;
            break;
        case SDLK_s:
            p->vy = pressed ? SPEED : (p->vy > 0 ? 0 : p->vy);
            if (pressed) p->direction = -2;
            break;
        case SDLK_a:
            p->vx = pressed ? -SPEED : (p->vx < 0 ? 0 : p->vx);
            if (pressed) p->direction = 1;
            break;
        case SDLK_d:
            p->vx = pressed ? SPEED : (p->vx > 0 ? 0 : p->vx);
            if (pressed) p->direction = -1;
            break;
        case SDLK_SPACE:
            if (pressed) player_attack(p);
            break;

        // ------------------------------------------------
        // Interazioni con chest
        case SDLK_e:
            if (pressed)
            {
                printf("E inventario: %d selezionato: %d\n", p->inventory_visible, p->inventory_selected);
                if(p->inventory_visible)
                    inventory_equip(p, p->inventory_selected);
                else
                    chest_try_pick_item(p);
            }
            break;

        case SDLK_q:
            if (pressed) 
            {
                printf("Q inventario: %d selezionato: %d\n", p->inventory_visible, p->inventory_selected);
                if(p->inventory_visible)
                    inventory_remove(p, p->inventory_selected);
                else
                    chest_try_pick_item(p);
            }
            
            break;

        // ------------------------------------------------
        // Inventario
        case SDLK_i:
            if (pressed) p->inventory_visible = !p->inventory_visible;
            break;

        
        case SDLK_UP:
            if(pressed && p->inventory_visible) 
            {
               int prev = p->inventory_selected;
               if(prev-5 < 0) prev = 0;
               p->inventory_selected = prev-5;
            }
            break;

        case SDLK_DOWN:
            if(pressed && p->inventory_visible) 
            {
                if(p->inventory_selected+5 >= p->inventory_count) 
                    p->inventory_selected = p->inventory_selected;
                else
                    p->inventory_selected += 5;
            }
            break;

        case SDLK_LEFT:
            if(pressed && p->inventory_visible)
            {   
                if(p->inventory_selected - 1 < 0)
                    p->inventory_selected = 0;
                else
                    p->inventory_selected -= 1;
            }
            break;

        case SDLK_RIGHT:
            if(pressed && p->inventory_visible) 
            {
                if(p->inventory_selected + 1 >= p->inventory_count) 
                    p->inventory_selected = p->inventory_selected;
                else
                    p->inventory_selected += 1;
            }
            break;



        default: break;
    }
}

// --------------------- Stair check ---------------------
void check_stair(Player *p, Map *map, Weapon weapons[], Armor armors[])
{
    // converto il CENTRO del player in coordinate tile
    int px = (int)((p->x + p->width/2) / map->tile_size);
    int py = (int)((p->y + p->height/2) / map->tile_size);

    if (px == map->stair_x && py == map->stair_y)
    {
        printf("Scendi al piano %d → %d\n", map->floor_number, map->floor_number + 1);

        map_init(map, map->width, map->height, map->tile_size);
        map_generate(map, rand(), 5, 10, weapons, armors);

        p->x = map->start_x * map->tile_size;
        p->y = map->start_y * map->tile_size;

        memset(enemies, 0, sizeof(Enemy) * MAX_ENEMIES);
        enemy_count = 0;
    }
}


// --------------------- Cleanup ---------------------
void player_free(Player *p) {
    for (int i = 0; i < p->frame_count; i++)
        if (p->idle_textures[i]) SDL_DestroyTexture(p->idle_textures[i]);
}
