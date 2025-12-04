#include "../include/enemy.h"
#include "../include/camera.h"
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#define M_PI 3.14159265358979323846
Enemy enemies[MAX_ENEMIES];
DamagePopup dmg_popups[MAX_DAMAGE_POPUPS];
int enemy_count = 0;

// ====================== Utils ======================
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


// ====================== Spawn singolo ======================
void enemy_spawn(Enemy* e, Map* map, EnemyType type, SDL_Renderer* renderer) {
    // posizione casuale in mappa walkable
    int x, y;

    do {
        x = rand() % map->width;
        y = rand() % map->height;

        // pos in pixel
        float px = x * TILE;
        float py = y * TILE;

        // spawn valido?
        // 1. tile walkable
        // 2. hitbox intera valida
    } while (!map_is_walkable(map, x, y) ||
             !enemy_can_move(e, map, x * TILE, y * TILE));

    e->x = x * TILE;
    e->y = y * TILE;

    e->alive = 1;
    e->type = type;
    e->max_hp = e->hp = 50 + rand() % 100;       // HP casuali 3-5
    e->speed = 40 + rand() % 60;              // velocità casuale 40-100
    e->frame_count = ENEMY_FRAMES;
    e->current_frame = 0;
    e->frame_timer = 0;
    e->frame_duration = 0.2f;
    e->exp = 5 + rand() % 10;
    e->damage = 5 + rand() % 10;

    // direzione casuale
    float angle = ((float)(rand() % 360)) * M_PI / 180.0f;
    e->vx = cosf(angle);
    e->vy = sinf(angle);

    // carica texture
    char path[128];
    const char* type_name;
    switch(type) {
        case ENEMY_SKELETON: type_name = "skeleton"; break;
        case ENEMY_SKELETON2: type_name = "skeleton2"; break;
        case ENEMY_SKULL: type_name = "skull"; break;
        case ENEMY_VAMPIRE: type_name = "vampire"; break;
    }

    for(int i=0; i<ENEMY_FRAMES; i++) {
        snprintf(path, sizeof(path), "../assets/enemy/%s/%s_%d.png", type_name, type_name, i+1);
        e->textures[i] = load_texture(renderer, path);
    }

    e->healt[0] = load_texture(renderer, "../assets/enemy/health/life_0.png");
    e->healt[1] = load_texture(renderer, "../assets/enemy/health/life_1.png");
    e->healt[2] = load_texture(renderer, "../assets/enemy/health/life_2.png");
    e->healt[3] = load_texture(renderer, "../assets/enemy/health/life_3.png");
    e->healt[4] = load_texture(renderer, "../assets/enemy/health/life_4.png");
    e->healt[5] = load_texture(renderer, "../assets/enemy/health/life_5.png");

}

// ====================== Spawn multiplo ======================
void enemies_init(SDL_Renderer* renderer, Map* map) {
    enemy_count = 10; // ad esempio 10 nemici
    for(int i=0; i<enemy_count; i++) {
        EnemyType type = rand() % 4;
        enemy_spawn(&enemies[i], map, type, renderer);
    }
}

// ====================== Movimento ======================
int enemy_can_move(Enemy* e, Map* map, float nx, float ny) {
    if(e->type == ENEMY_SKULL) return 1; // volanti ignorano muri
    if (e->frozen == 1) return 0;
    
    int left = (int)floor(nx/TILE);
    int right = (int)floor((nx + TILE -1)/TILE);
    int top = (int)floor(ny/TILE);
    int bottom = (int)floor((ny + TILE -1)/TILE);

    for(int y=top; y<=bottom; y++) {
        for(int x=left; x<=right; x++) {
            if(!map_is_walkable(map,x,y)) return 0;
        }
    }
    return 1;
}

void damage_popups_update(float delta)
{
    for (int i = 0; i < MAX_DAMAGE_POPUPS; i++)
    {
        if (dmg_popups[i].timer > 0.0f)
        {
            dmg_popups[i].timer -= delta;
            dmg_popups[i].x += dmg_popups[i].vx * delta;
            dmg_popups[i].y += dmg_popups[i].vy * delta;
            dmg_popups[i].scale += delta * 0.5f;   // ingrandimento leggero
            // accel. verticale ridotta
            dmg_popups[i].vy += 0; // oppure -10 se vuoi lieve accelerazione
        }
    }
}


void enemy_update(Enemy* e, Player* p, Map* map, float delta)
{
    if(!e->alive) return;

    // ===== Knockback =====
    if (e->kb_timer > 0.0f)
    {
        float nx = e->x + e->kb_x * delta;
        float ny = e->y + e->kb_y * delta;

        // Controllo collisioni durante knockback
        if (enemy_can_move(e, map, nx, e->y))
            e->x = nx;

        if (enemy_can_move(e, map, e->x, ny))
            e->y = ny;

        e->kb_timer -= delta;
        return; // ignora movimento normale
    }


    // ===== Invulnerabilità =====
    if(e->invincible_timer > 0.0f)
        e->invincible_timer -= delta;

   // ===== EFFETTI =====

    // --- VELENO ---
    if (e->poison_timer > 0.0f)
    {
        e->poison_timer -= delta;

        e->poison_accum += 1.0f * delta; // 1 DPS

        if (e->poison_accum >= 1.0f) {
            int dmg = (int)e->poison_accum;
            e->poison_accum -= dmg;

            e->hp -= dmg;

            SDL_Color green = {0,255,0,255};
            damage_popup_add(e->x + TILE/2, e->y, dmg, green);
        }
    }


    // --- FUOCO ---
    if (e->fire_timer > 0.0f)
    {
        e->fire_timer -= delta;

        e->fire_accum += 2.0f * delta; // 2 DPS

        if (e->fire_accum >= 1.0f) {
            int dmg = (int)e->fire_accum;
            e->fire_accum -= dmg;

            e->hp -= dmg;

            SDL_Color orange = {255,140,0,255};
            damage_popup_add(e->x + TILE/2, e->y, dmg, orange);
        }
    }

    // --- GHIACCIO ---
    if (e->ice_timer > 0.0f)
    {
        e->ice_timer -= delta;
        e->frozen = 1;

        e->ice_accum += 0.5f * delta; // 0.5 DPS

        if (e->ice_accum >= 1.0f) {
            int dmg = (int)e->ice_accum;
            e->ice_accum -= dmg;

            e->hp -= dmg;

            SDL_Color cyan = {100,180,255,255};
            damage_popup_add(e->x + TILE/2, e->y, dmg, cyan);
        }
    }
    else {
        e->frozen = 0;
    }



    if(e->hp <= 0) {
        e->alive = 0;
        return;
    }

    // ===== Movimento verso player =====
    float dx = p->x - e->x;
    float dy = p->y - e->y;
    float dist = sqrtf(dx*dx + dy*dy);

    float target_vx = e->vx;
    float target_vy = e->vy;

    if(dist < 10*TILE && !e->frozen) { // raggio rilevamento e non congelato
        target_vx = dx / dist;
        target_vy = dy / dist;
    }

    float nx = e->x + target_vx * e->speed * delta;
    float ny = e->y + target_vy * e->speed * delta;

    if(enemy_can_move(e,map,nx,e->y)) e->x = nx;
    else {
        float angle = ((float)(rand()%360)) * M_PI/180.0f;
        e->vx = cosf(angle);
        e->vy = sinf(angle);
    }

    if(enemy_can_move(e,map,e->x,ny)) e->y = ny;
    else {
        float angle = ((float)(rand()%360)) * M_PI/180.0f;
        e->vx = cosf(angle);
        e->vy = sinf(angle);
    }

    // ===== Animazione =====
    e->frame_timer += delta;
    if(e->frame_timer >= e->frame_duration) {
        e->frame_timer = 0;
        e->current_frame = (e->current_frame + 1) % e->frame_count;
    }

    damage_popups_update(delta);
}


// ====================== Disegno ======================
void damage_popups_draw(SDL_Renderer* renderer, Camera* cam, TTF_Font* font)
{
    for (int i = 0; i < MAX_DAMAGE_POPUPS; i++)
    {
        DamagePopup *dp = &dmg_popups[i];
        if (dp->timer > 0.0f)
        {
            char buf[16];
            sprintf(buf, "%d", dp->value);

            SDL_Surface* surf = TTF_RenderText_Solid(font, buf, dp->color);
            if (!surf) continue;

            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);

            // Applica posizione e zoom della camera
            float px = (dp->x - cam->x) * cam->zoom;
            float py = (dp->y - cam->y) * cam->zoom;

            // Lampeggio (opzionale)
            float t = 1.0f - dp->timer / 1.5f;
            Uint8 flash = (Uint8)(255 * (sinf(t * 10.0f) * 0.5f + 0.5f));
            SDL_SetTextureAlphaMod(tex, flash);

            // Scala con zoom
            float scale = dp->scale * cam->zoom;

            SDL_Rect dst = {
                (int)(px - surf->w * scale / 2),
                (int)(py - surf->h * scale / 2),
                (int)(surf->w * scale),
                (int)(surf->h * scale)
            };

            SDL_RenderCopy(renderer, tex, NULL, &dst);

            SDL_FreeSurface(surf);
            SDL_DestroyTexture(tex);
        }
    }
}



void enemy_draw(Enemy* e, SDL_Renderer* renderer, Map* map, Camera* cam, TTF_Font* font) 
{
    if (!e->alive) return;

    float px = (e->x - cam->x) * cam->zoom;
    float py = (e->y - cam->y) * cam->zoom;

    SDL_Rect dest = {
        (int)px,
        (int)py,
        TILE * cam->zoom,
        TILE * cam->zoom
    };

    // === COLORAZIONE EFFETTI ===
    Uint8 r = 255, g = 255, b = 255;
    float freq = 5.0f;

    if (e->fire_timer > 0.0f) {
        float t = e->fire_timer;
        float intensity = (sinf(t * freq * 2 * M_PI) * 0.5f + 0.5f);
        r = 255;
        g = (Uint8)(100 + 155 * (1.0f - intensity));
        b = (Uint8)(0 + 255 * (1.0f - intensity));
    }
    else if (e->poison_timer > 0.0f) {
        float t = e->poison_timer;
        float intensity = (sinf(t * freq * 2 * M_PI) * 0.5f + 0.5f);
        r = (Uint8)(100 + 155 * (1.0f - intensity));
        g = 255;
        b = (Uint8)(100 + 155 * (1.0f - intensity));
    }
    else if (e->ice_timer > 0.0f) {
        float t = e->ice_timer;
        float intensity = (sinf(t * freq * 2 * M_PI) * 0.5f + 0.5f);
        r = (Uint8)(100 + 155 * (1.0f - intensity));
        g = (Uint8)(100 + 155 * (1.0f - intensity));
        b = 255;
    }

    SDL_SetTextureColorMod(e->textures[e->current_frame], r, g, b);
    SDL_RenderCopy(renderer, e->textures[e->current_frame], NULL, &dest);
    SDL_SetTextureColorMod(e->textures[e->current_frame], 255, 255, 255);

    // === BARRA VITA ===
    float ratio = (float)e->hp / (float)e->max_hp;

    // clamp
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;

    // converte in indice 0–5
    int index = (int)(ratio * 5 + 0.5f);  // +0.5 per rounding
    if (index < 0) index = 0;
    if (index > 5) index = 5;

    // posizione e dimensioni icona HP
    SDL_Rect hp_icon = {
        dest.x - 5,
        dest.y - 12,   // sopra al nemico
        40,            // larghezza icona
        10             // altezza icona
    };

    // disegna la texture
    SDL_RenderCopy(renderer, e->healt[index], NULL, &hp_icon);

    damage_popups_draw(renderer, cam, font);
}


void damage_popup_add(float x, float y, int value, SDL_Color color)
{
    for (int i = 0; i < MAX_DAMAGE_POPUPS; i++)
    {
        if (dmg_popups[i].timer <= 0.0f)
        {
            dmg_popups[i].x = x + (rand()%6 - 3); // piccolo offset orizzontale
            dmg_popups[i].y = y;
            dmg_popups[i].vx = 0;       // quasi fermo
            dmg_popups[i].vy = -15;     // sale lentamente (pixel/sec)
            dmg_popups[i].scale = 0.5f;
            dmg_popups[i].timer = 1.5; // durata
            dmg_popups[i].value = value;
            dmg_popups[i].color = color;
            return;
        }
    }
}




// ====================== Libera textures ======================
void enemy_free(Enemy *e)
{
    for (int i = 0; i < ENEMY_FRAMES; i++)
        if (e->textures[i]) SDL_DestroyTexture(e->textures[i]);
}


