#include "../include/game.h"
#include <time.h>

int main(int argc, char **argv) {
    Game game;
    unsigned int seed = (argc >= 2) ? (unsigned int)atoi(argv[1]) : (unsigned int)time(NULL);

    if (!game_init(&game, "Dungeon Crawler SDL2", 800, 800, seed))
        return 1;

    game_run(&game);
    game_cleanup(&game);
    return 0;
}
