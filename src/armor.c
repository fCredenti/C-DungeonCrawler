#include "../include/armor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SDL2/SDL_image.h>

// =======================================
// Creazione armatura
// =======================================
Armor armor_create(const char* name,  SDL_Texture *texture, int defense, Rarity rarity)
{
    Armor a;
    memset(&a, 0, sizeof(Armor));

    strncpy(a.name, name, sizeof(a.name)-1);
    a.name[sizeof(a.name)-1] = '\0';

    a.texture = texture;
    a.defense = defense;
    a.rarity = rarity;

    return a;
}

// =======================================
// Recupera difesa
// =======================================
int armor_get_defense(Armor *a) 
{
    if (!a) return 0;
    float multiplier = 1.0f;
    switch(a->rarity) {
        case RARITY_COMMON:    multiplier=1.0f; break;
        case RARITY_UNCOMMON:  multiplier=1.1f; break;
        case RARITY_RARE:      multiplier=1.25f; break;
        case RARITY_EPIC:      multiplier=1.5f; break;
        case RARITY_LEGENDARY: multiplier=2.0f; break;
    }
    return (int)(a->defense * multiplier );
}

// =======================================
// Colore rarità
// =======================================
SDL_Color armor_get_rarity_color(Rarity rarity) {
    switch(rarity) {
        case RARITY_COMMON:    return (SDL_Color){200,200,200,255};
        case RARITY_UNCOMMON:  return (SDL_Color){0,255,0,255};
        case RARITY_RARE:      return (SDL_Color){0,128,255,255};
        case RARITY_EPIC:      return (SDL_Color){180,0,255,255};
        case RARITY_LEGENDARY: return (SDL_Color){255,165,0,255};
        default: return (SDL_Color){255,255,255,255};
    }
}

// =======================================
// Free
// =======================================
void armor_free(Armor *a) {
    if(!a) return;
    if(a->texture) SDL_DestroyTexture(a->texture);
}

// =======================================
// Carica texture
// =======================================
SDL_Texture* armor_load_texture(SDL_Renderer *renderer, const char *path) {
    SDL_Surface *surf = IMG_Load(path);
    if(!surf) {
        SDL_Log("IMG_Load fallita: %s", SDL_GetError());
        return NULL;
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    return tex;
}

// =======================================
// Carica tutte le armature
// =======================================
void armor_load_all(Armor armors[], SDL_Renderer *renderer) 
{
    armors[0] = armor_create("Tunica", armor_load_texture(renderer,"../assets/character/armor/armor_0.png"), 1, RARITY_COMMON);
    armors[1] = armor_create("Tunica da viandante", armor_load_texture(renderer,"../assets/character/armor/armor_1.png"), 2, RARITY_COMMON);
    armors[2] = armor_create("Copper chestplate", armor_load_texture(renderer,"../assets/character/armor/armor_2.png"), 2, RARITY_UNCOMMON);
    armors[3] = armor_create("Iron chestplate", armor_load_texture(renderer,"../assets/character/armor/armor_3.png"), 3, RARITY_UNCOMMON);
    armors[4] = armor_create("Gold chestplate", armor_load_texture(renderer,"../assets/character/armor/armor_4.png"), 4, RARITY_RARE);
    armors[5] = armor_create("Iron armor", armor_load_texture(renderer,"../assets/character/armor/armor_5.png"), 5, RARITY_RARE);
    armors[6] = armor_create("Steel armor", armor_load_texture(renderer,"../assets/character/armor/armor_6.png"), 6, RARITY_EPIC);
    armors[7] = armor_create("Winzard armor", armor_load_texture(renderer,"../assets/character/armor/armor_7.png"), 7, RARITY_EPIC);
    armors[8] = armor_create("Samurai Armor", armor_load_texture(renderer,"../assets/character/armor/armor_8.png"), 8, RARITY_LEGENDARY);
    armors[8] = armor_create("Leggendary Armor", armor_load_texture(renderer,"../assets/character/armor/armor_9.png"), 9, RARITY_LEGENDARY);

}
