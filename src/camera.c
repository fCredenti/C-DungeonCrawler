// src/camera.c
#include "../include/camera.h"
#include "../include/player.h"

static float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

void camera_update(Camera *cam, Player *player, Map *map, float delta)
{
    const float SPEED = 8.0f;

    // Dimensione visibile (dipende dallo zoom)
    float visible_w = cam->width  / cam->zoom;
    float visible_h = cam->height / cam->zoom;

    // Target: player al centro dello schermo
    float target_x = player->x - visible_w * 0.5f;
    float target_y = player->y - visible_h * 0.5f;

    // Smooth lerp
    cam->x = cam->x + (target_x - cam->x) * SPEED * delta;
    cam->y = cam->y + (target_y - cam->y) * SPEED * delta;

    // Limiti della mappa in pixel
    float map_w_px = map->width * map->tile_size;
    float map_h_px = map->height * map->tile_size;

    // CASO 1: la camera è più grande della mappa → centrala
    if (visible_w > map_w_px)
    {
        cam->x = (map_w_px - visible_w) * 0.5f;
    }
    else
    {
        if (cam->x < 0) cam->x = 0;
        if (cam->x + visible_w > map_w_px)
            cam->x = map_w_px - visible_w;
    }

    if (visible_h > map_h_px)
    {
        cam->y = (map_h_px - visible_h) * 0.5f;
    }
    else
    {
        if (cam->y < 0) cam->y = 0;
        if (cam->y + visible_h > map_h_px)
            cam->y = map_h_px - visible_h;
    }
}

