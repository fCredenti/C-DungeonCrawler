#ifndef CAMERA_H
#define CAMERA_H

#include <SDL2/SDL.h>
#include "map.h"   // serve per la map

// 🔹 Dichiaro che esiste Player, ma non la definisco
typedef struct Player Player;

typedef struct Camera {
    float x, y;
    int width, height;
    int zoom;
} Camera;

void camera_init(Camera *cam, int screen_w, int screen_h);
void camera_update(Camera *cam, Player *player, Map *map, float delta);

#endif // CAMERA_H
