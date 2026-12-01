#ifndef GAME_SYSTEM_H
#define GAME_SYSTEM_H

#include <stdbool.h>

#define GAME_MAX_LEVEL 50

typedef enum GamePhase {
    GAME_PLAYING,
    GAME_LEVEL_CLEAR,
    GAME_OVER,
    GAME_COMPLETE
} GamePhase;

typedef struct GameState {
    GamePhase phase;
    int level;
    int lives;
    int score;
    int enemiesKilled;
    int coins;
    int highScore;
    int enemiesToSpawn;
    int enemiesSpawned;
    float spawnTimer;
    float spawnInterval;
    float damageCooldown;
    float levelClearTimer;
} GameState;

void gameSystemInit(GameState *game);
void gameSystemStartRun(GameState *game);
void gameSystemUpdate(GameState *game, float deltaTime,
                      int screenWidth, int screenHeight,
                      float playerX, float playerY, float playerRadius);
void gameSystemDrawHUD(const GameState *game);

#endif
