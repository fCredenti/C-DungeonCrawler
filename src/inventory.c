#include "../include/inventory.h"
#include "../include/player.h"
#include "../include/chest.h"
#include "../include/camera.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>

#include <stdio.h>
#include <string.h>

void inventory_init(Player *p)
{
    p->inventory_count = 0;
}

void inventory_add(Player *p, Item item)
{
    if (p->inventory_count >= MAX_INVENTORY_ITEMS) {
        SDL_Log("Inventario pieno!");
        return;
    }

    InventoryItem *slot = &p->inventory.items[p->inventory_count++];

    slot->item = item;
    slot->quantity = 1;
    slot->equipped = 0;

    SDL_Log("Aggiunto item tipo %d all'inventario", item.type);
}


void inventory_remove(Player *p, int index)
{
    if (index < 0 || index >= p->inventory_count)
        return;

    if (p->inventory.items[index].equipped)
        p->inventory.items[index].equipped = 0;

    for (int i = index; i < p->inventory_count - 1; i++)
        p->inventory.items[i] = p->inventory.items[i + 1];

    memset(&p->inventory.items[p->inventory_count - 1], 0, sizeof(InventoryItem));

    p->inventory_count--;
}


void inventory_equip(Player *p, int index)
{
    if (index < 0 || index >= p->inventory_count)
        return;

    InventoryItem *slot = &p->inventory.items[index];
    Item *item = &slot->item;


    if(item->type == ITEM_WEAPON && item->data) 
    {
        Weapon *new_weapon = (Weapon*) item->data;

        // Se non hai un'arma equipaggiata → equipaggia e basta
        if(p->sword == NULL)
        {
            p->sword = new_weapon;
            slot->equipped = 1;
            SDL_Log("Equipaggiata arma: %s", new_weapon->name);
            return;
        }

        // ---- Se arrivi qui, hai già un'arma equipaggiata → SCAMBIO ----
        Weapon *old_weapon = p->sword;

        // 1) trova lo slot dell’arma vecchia
        int old_index = -1;
        for(int i = 0; i < p->inventory_count; i++) {
            if(p->inventory.items[i].item.type == ITEM_WEAPON &&
            p->inventory.items[i].item.data == old_weapon)
            {
                old_index = i;
                break;
            }
        }

        // 2) metti la nuova arma in mano
        p->sword = new_weapon;

        // 3) metti la vecchia arma nello slot della nuova
        p->inventory.items[index].item.data = old_weapon;

        // 4) metti la nuova arma nello slot della vecchia
        if(old_index != -1)
            p->inventory.items[old_index].item.data = new_weapon;

        // aggiorna il flag "equipped"
        p->inventory.items[index].equipped = 1;
        if(old_index != -1)
            p->inventory.items[old_index].equipped = 0;

        SDL_Log("Scambiate armi: %s ↔ %s",
                new_weapon->name, old_weapon->name);
    }else if(item->type == ITEM_ARMOR && item->data) 
    {
        Armor *new_armor = (Armor*) item->data;

        // Se non hai armatura → equipaggia
        if (p->armor == NULL) {
            p->armor = new_armor;
            slot->equipped = 1;
            SDL_Log("Equipaggiata armatura: %s", new_armor->name);
            return;
        }

        // ---- Hai già un'armatura → SCAMBIO ----
        Armor *old_armor = p->armor;

        int old_index = -1;
        for (int i = 0; i < p->inventory_count; i++) {
            if (p->inventory.items[i].item.type == ITEM_ARMOR &&
                p->inventory.items[i].item.data == old_armor)
            {
                old_index = i;
                break;
            }
        }

        // Equipaggia la nuova
        p->armor = new_armor;

        // Scambia gli slot
        p->inventory.items[index].item.data = old_armor;
        if (old_index != -1)
            p->inventory.items[old_index].item.data = new_armor;

        // Aggiorna indicatori
        p->inventory.items[index].equipped = 1;
        if (old_index != -1)
            p->inventory.items[old_index].equipped = 0;

        SDL_Log("Scambio armature: %s ↔ %s",
            new_armor->name, old_armor->name);
    }else
    {
        SDL_Log("Non puoi equipaggiare questo oggetto");
    }
}



void draw_inventory_slot(SDL_Renderer *r, SDL_Texture *sprite, SDL_Rect slot, int selected) {
    // sfondo slot
    SDL_SetRenderDrawColor(r, 70, 70, 70, 255);
    SDL_RenderFillRect(r, &slot);

    // bordo
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_RenderDrawRect(r, &slot);

    // highlight se selezionato
    if(selected) {
        SDL_SetRenderDrawColor(r, 255, 255, 0, 255);
        SDL_Rect highlight = { slot.x-2, slot.y-2, slot.w+4, slot.h+4 };
        SDL_RenderDrawRect(r, &highlight);
    }

    // sprite oggetto
    if(sprite) {
        int texW, texH;
        SDL_QueryTexture(sprite, NULL, NULL, &texW, &texH);

        float scale = 1.0f;
        if(texW > slot.w-8 || texH > slot.h-8)
            scale = (float)(slot.w-8) / (float)((texW > texH) ? texW : texH);

        SDL_Rect dst;
        dst.w = (int)(texW * scale);
        dst.h = (int)(texH * scale);
        dst.x = slot.x + (slot.w - dst.w)/2;
        dst.y = slot.y + (slot.h - dst.h)/2;

        SDL_RenderCopy(r, sprite, NULL, &dst);
    }
}

void draw_item_info(SDL_Renderer *r, TTF_Font *font, int startX, int startY, InventoryItem *item) 
{
    SDL_Color white  = {255,255,255,255};
    SDL_Color yellow = {255,255,0,255};
    int padding = 4;
    int lineHeight = 20;

    if(item && item->item.type == ITEM_WEAPON && item->item.data) 
    {
        Weapon *w = (Weapon*) item->item.data;

        // -------------------------
        // RARITÀ ARMA
        // -------------------------
        const char* rarity_name;
        SDL_Color rarity_color;

        switch(w->rarity) {
            case RARITY_COMMON:    rarity_name = "Comune";      rarity_color = (SDL_Color){255,255,255,255}; break;
            case RARITY_UNCOMMON:  rarity_name = "Non Comune";  rarity_color = (SDL_Color){50,255,50,255};  break;
            case RARITY_RARE:      rarity_name = "Rara";        rarity_color = (SDL_Color){50,150,255,255}; break;
            case RARITY_EPIC:      rarity_name = "Epica";       rarity_color = (SDL_Color){180,50,255,255}; break;
            case RARITY_LEGENDARY: rarity_name = "Leggendaria"; rarity_color = (SDL_Color){255,200,0,255};  break;
            default:               rarity_name = "Sconosciuta"; rarity_color = (SDL_Color){255,255,255,255}; break;
        }

        int info_lines = 1 + 1 + w->effect_count + 3;  
        SDL_Rect bg = { startX, startY, 260, 30 + (lineHeight * info_lines) };
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0,0,0,180);
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawColor(r, 255,255,255,255);
        SDL_RenderDrawRect(r, &bg);

        SDL_Surface *s;
        SDL_Texture *t;
        SDL_Rect r_text = { startX + padding, startY + padding, 0, 0 };

        // Disegna rarità
        s = TTF_RenderText_Solid(font, rarity_name, rarity_color);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;

        // Disegna nome
        s = TTF_RenderText_Solid(font, w->name, yellow);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;

        // Danno base
        char buf[128];
        snprintf(buf, sizeof(buf), "Danno: %d", weapon_get_damage(w));
        s = TTF_RenderText_Solid(font, buf, white);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;

        // Effetti
        for(int i=0;i<w->effect_count;i++) {
            const char *effect_name = "Nessuno";
            switch(w->effects[i]) {
                case EFFECT_FIRE:     effect_name = "Fuoco"; break;
                case EFFECT_ICE:      effect_name = "Ghiaccio"; break;
                case EFFECT_POISON:   effect_name = "Veleno"; break;
                case EFFECT_LIFESTEAL:effect_name = "AssorbiVita"; break;
                default: break;
            }
            snprintf(buf, sizeof(buf), "Effetto: %s", effect_name);
            s = TTF_RenderText_Solid(font, buf, white);
            t = SDL_CreateTextureFromSurface(r, s);
            r_text.w = s->w; r_text.h = s->h;
            SDL_RenderCopy(r, t, NULL, &r_text);
            SDL_FreeSurface(s); SDL_DestroyTexture(t);
            r_text.y += lineHeight;
        }

        // Livello arma
        snprintf(buf, sizeof(buf), "Livello: %d", w->level);
        s = TTF_RenderText_Solid(font, buf, yellow);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;

        // EXP
        snprintf(buf, sizeof(buf), "EXP: %.0f / %.0f", w->exp, w->exp_to_next);
        s = TTF_RenderText_Solid(font, buf, white);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;

        // Barra EXP
        float ratio = w->exp / w->exp_to_next;
        if(ratio < 0) ratio = 0;
        if(ratio > 1) ratio = 1;
        SDL_Rect bar_bg = { startX + padding, r_text.y, 240, 12 };
        SDL_Rect bar_fg = { bar_bg.x, bar_bg.y, (int)(bar_bg.w * ratio), bar_bg.h };
        SDL_SetRenderDrawColor(r, 40, 40, 40, 255);
        SDL_RenderFillRect(r, &bar_bg);
        SDL_SetRenderDrawColor(r, 70, 255, 70, 255);
        SDL_RenderFillRect(r, &bar_fg);
        SDL_SetRenderDrawColor(r, 255,255,255,255);
        SDL_RenderDrawRect(r, &bar_bg);
    }
    else if(item && item->item.type == ITEM_ARMOR && item->item.data) 
    {
        Armor *a = (Armor*) item->item.data;

        // -------------------------
        // RARITÀ ARMATURA
        // -------------------------
        const char* rarity_name;
        SDL_Color rarity_color;

        switch(a->rarity) {
            case RARITY_COMMON:    rarity_name = "Comune";      rarity_color = (SDL_Color){255,255,255,255}; break;
            case RARITY_UNCOMMON:  rarity_name = "Non Comune";  rarity_color = (SDL_Color){50,255,50,255};  break;
            case RARITY_RARE:      rarity_name = "Rara";        rarity_color = (SDL_Color){50,150,255,255}; break;
            case RARITY_EPIC:      rarity_name = "Epica";       rarity_color = (SDL_Color){180,50,255,255}; break;
            case RARITY_LEGENDARY: rarity_name = "Leggendaria"; rarity_color = (SDL_Color){255,200,0,255};  break;
            default:               rarity_name = "Sconosciuta"; rarity_color = (SDL_Color){255,255,255,255}; break;
        }

        int info_lines = 2;  // rarità + nome + difesa
        SDL_Rect bg = { startX, startY, 260, 30 + (lineHeight * info_lines) };
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0,0,0,180);
        SDL_RenderFillRect(r, &bg);
        SDL_SetRenderDrawColor(r, 255,255,255,255);
        SDL_RenderDrawRect(r, &bg);

        SDL_Surface *s;
        SDL_Texture *t;
        SDL_Rect r_text = { startX + padding, startY + padding, 0, 0 };

        // Disegna rarità
        s = TTF_RenderText_Solid(font, rarity_name, rarity_color);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;

        // Disegna nome armatura
        s = TTF_RenderText_Solid(font, a->name, yellow);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;

        // Difesa base
        char buf[128];
        snprintf(buf, sizeof(buf), "Difesa: %d", a->defense);
        s = TTF_RenderText_Solid(font, buf, white);
        t = SDL_CreateTextureFromSurface(r, s);
        r_text.w = s->w; r_text.h = s->h;
        SDL_RenderCopy(r, t, NULL, &r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        r_text.y += lineHeight;
    }
}


// ========================== DISEGNO PLAYER E ARMA ==========================
void draw_player_stats(SDL_Renderer *r, TTF_Font *font, Player *p, SDL_Rect *box) 
{
    int winW, winH;
    SDL_GetRendererOutputSize(r, &winW, &winH);

    SDL_Color white = {255,255,255,255};
    SDL_Color yellow = {255,255,0,255};
    int padding = 8;
    int barH = 16;

    // -------------------------
    // BOX PRINCIPALE PLAYER
    // -------------------------
    int statsW = 320;
    int statsH = 80;
    int statsX = box->x + 10;
    int statsY = box->y + 10;

    SDL_Rect stats_bg = { statsX, statsY, statsW, statsH };
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0,0,0,180);
    SDL_RenderFillRect(r, &stats_bg);
    SDL_SetRenderDrawColor(r, 255,255,255,255);
    SDL_RenderDrawRect(r, &stats_bg);

    // Titolo "Player"
    SDL_Surface *s = TTF_RenderText_Solid(font, "Player", white);
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    SDL_Rect r_text = { statsX + padding, statsY + padding, s->w, s->h };
    SDL_RenderCopy(r, t, NULL, &r_text);
    SDL_FreeSurface(s); SDL_DestroyTexture(t);

    // -------------------------
    // BARRA HP PLAYER
    // -------------------------
    int barX = statsX + 36;
    int barY = statsY + 28;
    int barW = statsW / 2;

    SDL_Rect hp_bg = { barX, barY, barW, barH };
    SDL_SetRenderDrawColor(r, 80,0,0,255);
    SDL_RenderFillRect(r, &hp_bg);

    float hp_ratio = (float)p->hp / (float)p->max_hp;
    if(hp_ratio < 0) hp_ratio = 0; if(hp_ratio > 1) hp_ratio = 1;
    SDL_Rect hp_fg = { barX, barY, (int)(barW * hp_ratio), barH };
    SDL_SetRenderDrawColor(r, 255,0,0,255);
    SDL_RenderFillRect(r, &hp_fg);
    SDL_SetRenderDrawColor(r, 255,255,255,255);
    SDL_RenderDrawRect(r, &hp_bg);

    if(p->inventory.icon_hp) {
        int texW, texH;
        SDL_QueryTexture(p->inventory.icon_hp, NULL, NULL, &texW, &texH);
        float scale = (float)barH / (float)texH;
        SDL_Rect dst = { statsX + 7, barY, (int)(texW*scale), barH };
        SDL_RenderCopy(r, p->inventory.icon_hp, NULL, &dst);
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "%d / %d", p->hp, p->max_hp);
    s = TTF_RenderText_Solid(font, buf, white);
    t = SDL_CreateTextureFromSurface(r,s);
    SDL_QueryTexture(t,NULL,NULL,&r_text.w,&r_text.h);
    r_text.x = barX + barW + 4; r_text.y = barY - 2;
    SDL_RenderCopy(r,t,NULL,&r_text);
    SDL_FreeSurface(s); SDL_DestroyTexture(t);

    int currentY = statsY + statsH + 10; // Y corrente sotto il box player

    // -------------------------
    // BOX ARMA EQUIPAGGIATA
    // -------------------------
    if(p->sword) 
    {
        Weapon *w = p->sword;
        int wBoxW = statsW;
        int wBoxH = 140;
        int wBoxX = statsX;
        int wBoxY = currentY; 

        SDL_Rect wBox = { wBoxX, wBoxY, wBoxW, wBoxH };
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0,0,0,180);
        SDL_RenderFillRect(r,&wBox);
        SDL_SetRenderDrawColor(r,255,255,255,255);
        SDL_RenderDrawRect(r,&wBox);

        int lineY = wBoxY + padding;

        // Nome arma
        s = TTF_RenderText_Solid(font, w->name, yellow);
        t = SDL_CreateTextureFromSurface(r,s);
        r_text = (SDL_Rect){ wBoxX + padding, lineY, s->w, s->h };
        SDL_RenderCopy(r,t,NULL,&r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        lineY += 24;

        // Danno
        snprintf(buf,sizeof(buf),"Danno: %d", weapon_get_damage(w));
        s = TTF_RenderText_Solid(font, buf, white);
        t = SDL_CreateTextureFromSurface(r,s);
        r_text = (SDL_Rect){ wBoxX + padding, lineY, s->w, s->h };
        SDL_RenderCopy(r,t,NULL,&r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        lineY += 24;

        // Effetti
        for(int i=0;i<w->effect_count;i++) {
            const char *effect_name = "Nessuno";
            switch(w->effects[i]) {
                case EFFECT_FIRE: effect_name="Fuoco"; break;
                case EFFECT_ICE: effect_name="Ghiaccio"; break;
                case EFFECT_POISON: effect_name="Veleno"; break;
                case EFFECT_LIFESTEAL: effect_name="AssorbiVita"; break;
            }
            snprintf(buf,sizeof(buf),"Effetto: %s",effect_name);
            s = TTF_RenderText_Solid(font, buf, white);
            t = SDL_CreateTextureFromSurface(r,s);
            r_text = (SDL_Rect){ wBoxX + padding, lineY, s->w, s->h };
            SDL_RenderCopy(r,t,NULL,&r_text);
            SDL_FreeSurface(s); SDL_DestroyTexture(t);
            lineY += 24;
        }

        // Livello arma
        snprintf(buf,sizeof(buf),"Livello: %d", w->level);
        s = TTF_RenderText_Solid(font, buf, yellow);
        t = SDL_CreateTextureFromSurface(r,s);
        r_text = (SDL_Rect){ wBoxX + padding, lineY, s->w, s->h };
        SDL_RenderCopy(r,t,NULL,&r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        lineY += 24;

        // Barra EXP arma
        float ratio = w->exp / w->exp_to_next;
        if(ratio<0) ratio=0; if(ratio>1) ratio=1;
        SDL_Rect exp_bg = { wBoxX + padding, lineY, wBoxW - 2*padding, 12 };
        SDL_Rect exp_fg = { exp_bg.x, exp_bg.y, (int)((wBoxW - 2*padding) * ratio), exp_bg.h };
        SDL_SetRenderDrawColor(r,40,40,40,255);
        SDL_RenderFillRect(r,&exp_bg);
        SDL_SetRenderDrawColor(r,70,255,70,255);
        SDL_RenderFillRect(r,&exp_fg);
        SDL_SetRenderDrawColor(r,255,255,255,255);
        SDL_RenderDrawRect(r,&exp_bg);

        snprintf(buf,sizeof(buf),"EXP: %.0f / %.0f", w->exp, w->exp_to_next);
        s = TTF_RenderText_Solid(font, buf, white);
        t = SDL_CreateTextureFromSurface(r,s);
        r_text = (SDL_Rect){ wBoxX + padding, lineY - 2, s->w, s->h };
        SDL_RenderCopy(r,t,NULL,&r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);

        currentY = wBoxY + wBoxH + 10; // aggiorna Y corrente per l'armatura
    }

    // -------------------------
    // BOX ARMATURA EQUIPAGGIATA
    // -------------------------
    if(p->armor)
    {
        Armor *a = p->armor;
        int aBoxW = statsW;
        int aBoxH = 100; // altezza box armatura
        int aBoxX = statsX;
        int aBoxY = currentY;

        SDL_Rect aBox = { aBoxX, aBoxY, aBoxW, aBoxH };
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0,0,0,180);
        SDL_RenderFillRect(r,&aBox);
        SDL_SetRenderDrawColor(r,255,255,255,255);
        SDL_RenderDrawRect(r,&aBox);

        int lineY = aBoxY + padding;

        // Nome armatura
        s = TTF_RenderText_Solid(font, a->name, yellow);
        t = SDL_CreateTextureFromSurface(r,s);
        r_text = (SDL_Rect){ aBoxX + padding, lineY, s->w, s->h };
        SDL_RenderCopy(r,t,NULL,&r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        lineY += 24;

        // Difesa base
        snprintf(buf,sizeof(buf),"Difesa: %d", a->defense);
        s = TTF_RenderText_Solid(font, buf, white);
        t = SDL_CreateTextureFromSurface(r,s);
        r_text = (SDL_Rect){ aBoxX + padding, lineY, s->w, s->h };
        SDL_RenderCopy(r,t,NULL,&r_text);
        SDL_FreeSurface(s); SDL_DestroyTexture(t);
        lineY += 24;
    }
}




void draw_inventory(SDL_Renderer *r, TTF_Font *font, Player *p) 
{
    if(!p->inventory_visible) return;

    int winW, winH;
    SDL_GetRendererOutputSize(r, &winW, &winH);

    int padding = 8;
    int slot_size = 48;

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 200);
    SDL_Rect bg = {0, 0, winW, winH};
    SDL_RenderFillRect(r, &bg);

    int grid_cols = 5;
    int startX = 50;
    int startY = 50;

    // --- slot normali ---
    for(int i=0;i<MAX_INVENTORY_ITEMS;i++) {
        int row = i / grid_cols;
        int col = i % grid_cols;
        SDL_Rect slot = { startX + col*(slot_size+padding),
                          startY + row*(slot_size+padding),
                          slot_size, slot_size };

        Item *item = &p->inventory.items[i].item;
        SDL_Texture *sprite = NULL;
        if(item->type == ITEM_WEAPON && item->data)
            sprite = ((Weapon*)item->data)->texture;
        
        if(item->type == ITEM_ARMOR && item->data)
            sprite = ((Armor*)item->data)->texture;

        draw_inventory_slot(r, sprite, slot, i == p->inventory_selected);
    }

    // --- slot speciali a destra (arma, armatura, 3 gear) ---
    int rightX = winW - slot_size - 50;
    int specialY = 50;

    // SLOT ARMA
    SDL_Rect slot_weapon = { rightX, specialY, slot_size, slot_size };
    draw_inventory_slot(r, p->sword ? p->sword->texture : NULL, slot_weapon, 0);
    if(p->inventory.icon_weapon) {
        int texW, texH;
        SDL_QueryTexture(p->inventory.icon_weapon, NULL, NULL, &texW, &texH);
        float scale = (texW > slot_size-8 || texH > slot_size-8) ? (float)(slot_size-8) / (float)((texW>texH)?texW:texH) : 1.0f;
        SDL_Rect dst = { slot_weapon.x + slot_size + 10,
                         slot_weapon.y + (slot_size - (int)(texH*scale))/2,
                         (int)(texW*scale),
                         (int)(texH*scale) };
        SDL_RenderCopy(r, p->inventory.icon_weapon, NULL, &dst);
    }

    // SLOT ARMATURA
    SDL_Rect slot_armor = { rightX, specialY + (slot_size+padding), slot_size, slot_size };

    draw_inventory_slot(r, p->armor ? p->armor->texture : NULL,slot_armor,0);

    if(p->inventory.icon_armor) {
        int texW, texH;
        SDL_QueryTexture(p->inventory.icon_armor, NULL, NULL, &texW, &texH);
        float scale = (texW > slot_size-8 || texH > slot_size-8) ? (float)(slot_size-8) / (float)((texW>texH)?texW:texH) : 1.0f;
        SDL_Rect dst = { slot_armor.x + slot_size + 10,
                         slot_armor.y + (slot_size - (int)(texH*scale))/2,
                         (int)(texW*scale),
                         (int)(texH*scale) };
        SDL_RenderCopy(r, p->inventory.icon_armor, NULL, &dst);
    }

    // SLOT GEAR 1
    SDL_Rect slot_gear1 = { rightX, specialY + 2*(slot_size+padding), slot_size, slot_size };
    draw_inventory_slot(r, NULL, slot_gear1, 0);
    if(p->inventory.icon_potions) {
        int texW, texH;
        SDL_QueryTexture(p->inventory.icon_potions, NULL, NULL, &texW, &texH);
        float scale = (texW > slot_size-8 || texH > slot_size-8) ? (float)(slot_size-8) / (float)((texW>texH)?texW:texH) : 1.0f;
        SDL_Rect dst = { slot_gear1.x + slot_size + 10,
                         slot_gear1.y + (slot_size - (int)(texH*scale))/2,
                         (int)(texW*scale),
                         (int)(texH*scale) };
        SDL_RenderCopy(r, p->inventory.icon_potions, NULL, &dst);
    }

    // SLOT GEAR 2
    //SDL_Rect slot_gear2 = { rightX, specialY + 3*(slot_size+padding), slot_size, slot_size };
    //draw_inventory_slot(r, NULL, slot_gear2, 0);
    //if(p->inventory.icon_gear) {
    //    int texW, texH;
    //    SDL_QueryTexture(p->inventory.icon_gear, NULL, NULL, &texW, &texH);
    //    float scale = (texW > slot_size-8 || texH > slot_size-8) ? (float)(slot_size-8) / (float)((texW>texH)?texW:texH) : 1.0f;
    //    SDL_Rect dst = { slot_gear2.x + slot_size + 10,
    //                     slot_gear2.y + (slot_size - (int)(texH*scale))/2,
    //                     (int)(texW*scale),
    //                     (int)(texH*scale) };
    //    SDL_RenderCopy(r, p->inventory.icon_gear, NULL, &dst);
    //}

    // SLOT GEAR 3
    //SDL_Rect slot_gear3 = { rightX, specialY + 4*(slot_size+padding), slot_size, slot_size };
    //draw_inventory_slot(r, NULL, slot_gear3, 0);
    //if(p->inventory.icon_gear) {
    //    int texW, texH;
    //    SDL_QueryTexture(p->inventory.icon_gear, NULL, NULL, &texW, &texH);
    //    float scale = (texW > slot_size-8 || texH > slot_size-8) ? (float)(slot_size-8) / (float)((texW>texH)?texW:texH) : 1.0f;
    //    SDL_Rect dst = { slot_gear3.x + slot_size + 10,
    //                     slot_gear3.y + (slot_size - (int)(texH*scale))/2,
    //                     (int)(texW*scale),
    //                     (int)(texH*scale) };
    //    SDL_RenderCopy(r, p->inventory.icon_gear, NULL, &dst);
    // }

    // --- rettangolo statistiche giocatore (Player) ---
    int statsX = startX + (grid_cols + 1)*(slot_size + padding); // dopo la griglia
    int statsY = startY + 6*(slot_size + padding);
    int statsW = 350;
    int statsH = 360;

    SDL_Rect stats_bg = { statsX, statsY, statsW, statsH };
    SDL_SetRenderDrawColor(r, 0,0,0,180);
    SDL_RenderFillRect(r, &stats_bg);
    SDL_SetRenderDrawColor(r, 255,255,255,255);
    SDL_RenderDrawRect(r, &stats_bg);
    draw_player_stats(r, font, p, &stats_bg);

    // --- info oggetto selezionato ---
    if(p->inventory_selected >= 0 && p->inventory_selected < p->inventory_count) {
        InventoryItem *selected_item = &p->inventory.items[p->inventory_selected];
        
        draw_item_info(r, font, startX + (grid_cols + 1)*(slot_size+padding), startY , selected_item);
    }
}





void inventory_load_icons(SDL_Renderer *r, Inventory *ive)
{
    SDL_Surface *surf;

    surf = IMG_Load("../assets/character/inventory/weapon.png");
    ive->icon_weapon = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);

    surf = IMG_Load("../assets/character/inventory/armor.png");
    ive->icon_armor= SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);

    surf = IMG_Load("../assets/character/inventory/gear.png");
    ive->icon_gear = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);

    surf = IMG_Load("../assets/character/inventory/hp.png");
    ive->icon_hp = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);


    surf = IMG_Load("../assets/character/inventory/potions.png");
    ive->icon_potions = SDL_CreateTextureFromSurface(r, surf);
    SDL_FreeSurface(surf);
}

void inventory_free_icons(Inventory *ive)
{
    if(ive->icon_weapon) SDL_DestroyTexture(ive->icon_weapon);
    if(ive->icon_armor)  SDL_DestroyTexture(ive->icon_armor);
    if(ive->icon_gear)   SDL_DestroyTexture(ive->icon_gear);
}
