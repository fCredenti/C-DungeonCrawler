#include "../include/chest.h"
#include "../include/enemy.h"
#include "../include/player.h"
#include "../include/map.h"
#include "../include/camera.h"

#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif


// =====================================================
//               VARIABILI GLOBALI
// =====================================================

Chest chests[MAX_CHESTS];
int chest_count = 0;


// =====================================================
//               UTILS TEX
// =====================================================

static SDL_Texture* load_texture(SDL_Renderer *renderer, const char *path) {
    SDL_Surface *surf = IMG_Load(path);
    if (!surf) {
        SDL_Log("IMG_Load failed: %s", SDL_GetError());
        return NULL;
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    return tex;
}


// =====================================================
//               CARICAMENTO ANIMAZIONI CHEST
// =====================================================

void chest_load_textures(SDL_Renderer* renderer,
                         SDL_Texture* closed[],
                         SDL_Texture* opened[])
{
    char path[128];

    for(int i = 0; i < 4; i++)
    {
        snprintf(path, sizeof(path),
                 "../assets/dungeon/items/chest/chest_%d.png", i+1);
        closed[i] = load_texture(renderer, path);

        snprintf(path, sizeof(path),
                 "../assets/dungeon/items/chest/chest_open_%d.png", i+1);
        opened[i] = load_texture(renderer, path);
    }
}


// ======================================================
// SPAWN CHEST CON ARMI CASUALI
// ======================================================
// --- probabilità rarità (più è raro più è difficile da ottenere) ---
int chest_roll_item_rarity(int rarity) {
    int roll = rand() % 100;

    switch (rarity) {
        case 0: return 1;              // common = sempre ok
        case 1: return roll < 50;      // uncommon 50%
        case 2: return roll < 20;      // rare 20%
        case 3: return roll < 5;       // legendary 5%
    }
    return 0;
}

// --- ritorna indice arma in base alla rarità ---
int chest_roll_weapon_index(Weapon weapons[], int count)
{
    if (count <= 0) return 0;

    int idx;
    while (1) {
        idx = rand() % count;
        if (chest_roll_item_rarity(weapons[idx].rarity))
            return idx;
    }
}

// --- ritorna indice armatura in base alla rarità ---
int chest_roll_armor_index(Armor armors[], int count)
{
    if (count <= 0) return 0;

    int idx;
    while (1) {
        idx = rand() % count;
        if (chest_roll_item_rarity(armors[idx].rarity))
            return idx;
    }
}



// ======================================================
//                  CHEST SPAWN COMPLETO
// ======================================================
void chest_spawn(float x, float y,
                 SDL_Texture* tex_closed[],
                 SDL_Texture* tex_opened[],
                 int frame_count,
                 Weapon weapons[], int weapon_count,
                 Armor armors[], int armor_count)
{
    if (chest_count >= MAX_CHESTS) return;

    Chest *c = &chests[chest_count];

    c->x = x;
    c->y = y;
    c->opened = 0;
    c->item_count = 0;
    c->frame_count = frame_count;
    c->current_frame = 0;
    c->frame_timer = 0;
    c->frame_duration = 0.2f;

    for (int i = 0; i < frame_count; i++) {
        c->textures_closed[i] = tex_closed[i];
        c->textures_opened[i] = tex_opened[i];
    }

    // Da 1 a 4 item
    int num_items = 1 + rand() % 4;

    for (int added = 0; added < num_items; added++)
    {
        Item item;

        // 70% arma, 30% armor
        int choose_armor = (rand() % 100) < 30;

        // === ARMA ===
        if (!choose_armor || armor_count <= 0)
        {
            if (weapon_count > 0)
            {
                int idx = chest_roll_weapon_index(weapons, weapon_count);

                item.type = ITEM_WEAPON;
                item.data = (void*)&weapons[idx];

                chest_add_item(c, item);
                continue;
            }
        }

        // === ARMOR ===
        if (armor_count > 0)
        {
            int idx = chest_roll_armor_index(armors, armor_count);

            item.type = ITEM_ARMOR;
            item.data = (void*)&armors[idx];

            chest_add_item(c, item);
            continue;
        }
    }

    chest_count++;
}


// ======================================================
// SPAWN CHEST IN ROOM
// ======================================================
void chest_spawn_in_room(int room_x, int room_y, Map *map,Weapon weapons[], int weapon_count,SDL_Texture* tex_closed[], SDL_Texture* tex_opened[],int frame_count,Armor armors[], int armor_count)
{
    if (!map_is_walkable(map, room_x, room_y))
        return;

    chest_spawn(room_x * TILE, room_y * TILE,
                tex_closed, tex_opened, frame_count,
                weapons, weapon_count, armors, armor_count);

    printf("Chest spawned in room at tile (%d, %d)\n", room_x, room_y);
}





// =====================================================
//               AGGIUNTA ITEM ALLA CHEST
// =====================================================

void chest_add_item(Chest *c, Item item) {
    if(c->item_count >= MAX_CHEST_ITEMS) return;

    c->items[c->item_count].item = item;  // copia
    c->items[c->item_count].active = 0;
    c->items[c->item_count].picked = 0;
    c->items[c->item_count].vx = 0;
    c->items[c->item_count].vy = 0;

    c->item_count++;
}



// =====================================================
//           RILASCIO DEGLI ITEM A FONTANA
// =====================================================

void chest_release_items(Chest *c)
{
    float base_x = c->x + TILE/2;
    float base_y = c->y + TILE/2;

    const float min_radius = 32.0f;  // 1 tile
    const float max_radius = 96.0f;  // 3 tile

    for (int i = 0; i < c->item_count; i++)
    {
        ChestItem *it = &c->items[i];

        float angle = (rand() % 360) * (M_PI / 180.0f);
        float radius = min_radius + (rand() % (int)(max_radius - min_radius));

        float target_x = base_x + cosf(angle) * radius;
        float target_y = base_y + sinf(angle) * radius;

        it->x = base_x;
        it->y = base_y;

        it->vx = (target_x - base_x) / 12.0f;
        it->vy = (target_y - base_y) / 12.0f;

        it->active = 1;
        it->picked = 0;
    }
}




// =====================================================
//       UPDATE DEGLI ITEM (gravità / rallentamento)
// =====================================================

void chest_items_update(Chest *c, Map *map, float delta)
{
    for (int i = 0; i < c->item_count; i++)
    {
        ChestItem *it = &c->items[i];
        if (!it->active || it->picked) continue;

        float new_x = it->x + it->vx;
        float new_y = it->y + it->vy;

        // ---- COLLISIONE X ----
        if (map_is_walkable(map, (int)floor(new_x/TILE), (int)floor(it->y/TILE)))
        {
            it->x = new_x;
        }
        else
        {
            it->vx *= -0.35f;   // piccolo rimbalzo
        }

        // ---- COLLISIONE Y ----
        if (!map_is_walkable(map, (int)floor(it->x/TILE), (int)floor(new_y/TILE)))
        {
            it->y = new_y;
        }
        else
        {
            it->vy *= -0.35f;
        }

        // rallenta gradualmente
        it->vx *= 0.92f;
        it->vy *= 0.92f;

        if (fabs(it->vx) < 0.02f) it->vx = 0;
        if (fabs(it->vy) < 0.02f) it->vy = 0;
    }
}




// =====================================================
//             ANIMAZIONE CHEST (frame)
// =====================================================

void chest_update(float delta, Map *map)
{
    for(int i=0; i<chest_count; i++)
    {
        Chest *c = &chests[i];

        c->frame_timer += delta;
        if(c->frame_timer >= c->frame_duration)
        {
            c->frame_timer = 0;
            c->current_frame = (c->current_frame + 1) % c->frame_count;
        }
        if (c->opened) {
            c->anim_timer += delta; // se usi anim per apertura
            chest_items_update(c, map, delta);
        }

    }
}


// =====================================================
//     DISTANZA PLAYER → ITEM (per mostrare [E])
// =====================================================

int player_near_item(Player *p, ChestItem *it)
{
    float dx = (p->x + p->width/2)  - it->x;
    float dy = (p->y + p->height/2) - it->y;

    float dist = sqrtf(dx*dx + dy*dy);
    return dist < 28;
}

// =====================================================
//     Apri chest con “E”
// =====================================================
void handle_chest_interaction(Player *p)
{
    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    if (!keys[SDL_SCANCODE_E]) return;

    for(int i=0;i<chest_count;i++)
    {
        Chest *c = &chests[i];
        if (c->opened) continue;

        float dx = (p->x + p->width/2) - (c->x + TILE/2);
        float dy = (p->y + p->height/2) - (c->y + TILE/2);
        float dist = sqrtf(dx*dx + dy*dy);

        if (dist < 24) // distanza minima
        {
            c->opened = 1;
            chest_release_items(c);
            printf("Hai aperto una chest!\n");
        }
    }
}


// =====================================================
//      RACCOLTA ITEM CON “E”
// =====================================================

void chest_try_pick_item(Player *p)
{
    for(int i=0; i < chest_count; i++)
    {
        Chest *c = &chests[i];
        if(!c->opened) continue;

        for(int j=0; j < c->item_count; j++)
        {
            ChestItem *it = &c->items[j];
            if(!it->active || it->picked) continue;

            if(player_near_item(p, it))
            {
               Item *item = &it->item;

                switch (item->type)
                {
                    case ITEM_WEAPON:
                        inventory_add(p, *item);
                        break;

                    case ITEM_ARMOR:
                        inventory_add(p, *item);
                        break;

                    default:
                        SDL_Log("Raccolto item sconosciuto");
                        break;
                }
                it->picked = 1;

            }
        }
    }
}

// =====================================================
//      Scarta item [Q]
// =====================================================

void chest_try_drop_item(Player *p)
{
    for(int i=0; i < chest_count; i++)
    {
        Chest *c = &chests[i];
        if(!c->opened) continue;

        for(int j=0; j < c->item_count; j++)
        {
            ChestItem it = c->items[j];
            if(!it.active || it.picked) continue;

            if(player_near_item(p, &it))
            {
                it.picked = 1;
                SDL_Log("eliminato: %s", it.item.type);
                return;
            }
        }
    }
}



// =====================================================
//                       DRAW
// =====================================================
void draw_weapon_compare(SDL_Renderer *r, TTF_Font *font,
                         Weapon *current, Weapon *neww,
                         int x, int y)
{
    SDL_Color white = (SDL_Color){255,255,255,255};
    SDL_Color green = (SDL_Color){0,255,0,255};
    SDL_Color red   = (SDL_Color){255,0,0,255};

    // === Rarity colors ===
    SDL_Color col_cur = weapon_get_rarity_color(current->rarity);
    SDL_Color col_new = weapon_get_rarity_color(neww->rarity);

    // ===============================
    // 1) Nome arma attuale
    // ===============================
    SDL_Surface *s_cur = TTF_RenderText_Solid(font, current->name, col_cur);
    SDL_Texture *t_cur = SDL_CreateTextureFromSurface(r, s_cur);
    SDL_Rect r_cur = { x, y, s_cur->w*0.8, s_cur->h*0.8 };
    SDL_RenderCopy(r, t_cur, NULL, &r_cur);

    int offsetY = r_cur.h + 6;

    SDL_FreeSurface(s_cur);
    SDL_DestroyTexture(t_cur);

    // ===============================
    // 2) Nome nuova arma
    // ===============================
    SDL_Surface *s_new = TTF_RenderText_Solid(font, neww->name, col_new);
    SDL_Texture *t_new = SDL_CreateTextureFromSurface(r, s_new);
    SDL_Rect r_new = { x, y + offsetY, s_new->w*0.8, s_new->h*0.8 };
    SDL_RenderCopy(r, t_new, NULL, &r_new);

    offsetY += r_new.h + 10;

    SDL_FreeSurface(s_new);
    SDL_DestroyTexture(t_new);

    // ===============================
    // 3) Danno:  xx -> yy (verde/rosso)
    // ===============================
    int dmg_old = weapon_get_damage(current);
    int dmg_new = weapon_get_damage(neww);

    char dmg_txt[128];
    sprintf(dmg_txt, "%d dmg -> %d dmg", dmg_old, dmg_new);

    SDL_Color dmg_col = (dmg_new > dmg_old) ? green : red;

    SDL_Surface *s_dmg = TTF_RenderText_Solid(font, dmg_txt, dmg_col);
    SDL_Texture *t_dmg = SDL_CreateTextureFromSurface(r, s_dmg);
    SDL_Rect r_dmg = { x, y + offsetY, s_dmg->w*0.8, s_dmg->h*0.8 };
    SDL_RenderCopy(r, t_dmg, NULL, &r_dmg);

    offsetY += r_dmg.h + 10;

    SDL_FreeSurface(s_dmg);
    SDL_DestroyTexture(t_dmg);

    // ===============================
    // 4) Istruzioni E/Q
    // ===============================
    SDL_Surface *s_info = TTF_RenderText_Solid(font, "[E] Raccogli   [Q] Scarta", white);
    SDL_Texture *t_info = SDL_CreateTextureFromSurface(r, s_info);
    SDL_Rect r_info = { x, y + offsetY, s_info->w*0.8, s_info->h*0.8 };
    SDL_RenderCopy(r, t_info, NULL, &r_info);

    SDL_FreeSurface(s_info);
    SDL_DestroyTexture(t_info);
}



void chest_items_draw(Chest *c, SDL_Renderer *r,
                      Camera *cam, Player *p,
                      TTF_Font *font_small)
{
    float last_sy = -999; // ultima y disegnata
    for(int i=0; i < c->item_count; i++)
    {
        ChestItem it = c->items[i];
        if(!it.active || it.picked) continue;

        float sx = (it.x - cam->x) * cam->zoom;
        float sy = (it.y - cam->y) * cam->zoom;

        // evita sovrapposizione
        if(fabs(sy - last_sy) < 20) {
            sy = last_sy + 20;
        }

        last_sy = sy;

        SDL_Rect d = { sx, sy, 16*cam->zoom, 16*cam->zoom };
        switch (it.item.type)
        {
            case ITEM_WEAPON:
                Weapon *w = (Weapon*) it.item.data;
                SDL_RenderCopy(r, w->texture, NULL, &d);
                break;

            case ITEM_ARMOR:
                Armor *a = (Armor*) it.item.data;
                SDL_RenderCopy(r, a->texture, NULL, &d);
                break;

            default: break;

        }

        // HUD [E] Raccogli
        if (player_near_item(p, &it))
        {
            if (it.item.type == ITEM_WEAPON)
            {
                Weapon *w = (Weapon*) it.item.data;
                SDL_Color col = weapon_get_rarity_color(w->rarity);
                SDL_Surface *s_name = TTF_RenderText_Solid(font_small, w->name, col);
                SDL_Texture *t_name = SDL_CreateTextureFromSurface(r, s_name);
                SDL_Rect r_name = {sx-10, sy+25, s_name->w, s_name->h};
                SDL_RenderCopy(r, t_name, NULL, &r_name);
                SDL_FreeSurface(s_name);
                SDL_DestroyTexture(t_name);

                SDL_Color white = {255,255,255,255};
                SDL_Surface *s_e = TTF_RenderText_Solid(font_small, "[E] Raccogli", white);
                SDL_Texture *t_e = SDL_CreateTextureFromSurface(r, s_e);
                SDL_Rect r_e = {sx-5, sy+45, s_e->w, s_e->h};
                SDL_RenderCopy(r, t_e, NULL, &r_e);
                SDL_FreeSurface(s_e);
                SDL_DestroyTexture(t_e);
                
            }
            else if (it.item.type == ITEM_ARMOR)
            {
                Armor *a = (Armor*) it.item.data;
                SDL_Color col = weapon_get_rarity_color(a->rarity);
                SDL_Surface *s_name = TTF_RenderText_Solid(font_small, a->name, col);
                SDL_Texture *t_name = SDL_CreateTextureFromSurface(r, s_name);
                SDL_Rect r_name = {sx-10, sy+25, s_name->w, s_name->h};
                SDL_RenderCopy(r, t_name, NULL, &r_name);
                SDL_FreeSurface(s_name);
                SDL_DestroyTexture(t_name);

                // mostra  "[E] Raccogli"
                SDL_Color white = {255,255,255,255};
                SDL_Surface *s = TTF_RenderText_Solid(font_small, "[E] Raccogli", white);
                SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
                SDL_Rect rr = {sx-5, sy+45, s->w, s->h};
                SDL_RenderCopy(r, t, NULL, &rr);
                SDL_FreeSurface(s);
                SDL_DestroyTexture(t);
            }
        }

    }
}


void draw_chests(SDL_Renderer *renderer, Camera *cam,
                 Player *p, TTF_Font *font)
{
    for(int i=0; i<chest_count; i++)
    {
        Chest *c = &chests[i];

        float px = (c->x - cam->x) * cam->zoom;
        float py = (c->y - cam->y) * cam->zoom;

        SDL_Rect dest = { px, py, 16*cam->zoom, 16*cam->zoom };
        SDL_Texture *tex = (c->opened)
            ? c->textures_opened[c->current_frame]
            : c->textures_closed[c->current_frame];

        SDL_RenderCopy(renderer, tex, NULL, &dest);

        // item fontana
        if(c->opened)
            chest_items_draw(c, renderer, cam, p, font);

                // --- mostra [E] se il player è vicino alla chest ---
        float dx = (p->x + p->width/2) - (c->x + TILE/2);
        float dy = (p->y + p->height/2) - (c->y + TILE/2);
        float dist = sqrtf(dx*dx + dy*dy);

        if(dist < 24 && !c->opened)
        {
            SDL_Color white = {255, 255, 255, 255};
            SDL_Surface *surf = TTF_RenderText_Solid(font, "[E]", white);
            SDL_Texture *tex_e = SDL_CreateTextureFromSurface(renderer, surf);
            SDL_Rect r_e = { px, py - 15, surf->w, surf->h }; // leggermente sopra la chest
            SDL_RenderCopy(renderer, tex_e, NULL, &r_e);
            SDL_FreeSurface(surf);
            SDL_DestroyTexture(tex_e);
        }
    }
}

void chest_reset_all()
{
    memset(chests, 0, sizeof(chests));
    chest_count = 0;
}



