#ifndef GAME_SYSTEM_H
#define GAME_SYSTEM_H

#include <stdbool.h>
#include "../bulletManager/bulletManager.h"

#define GAME_MAX_LEVEL 50

typedef enum GamePhase {
    GAME_MENU,
    GAME_SETTINGS,
    GAME_PLAYING,
    GAME_PAUSED,
    GAME_LEVEL_CLEAR,
    GAME_OVER,
    GAME_COMPLETE
} GamePhase;
typedef enum GameMode { MODE_EASY, MODE_NORMAL, MODE_HARD, MODE_NIGHTMARE } GameMode;

typedef struct GameState {
    GamePhase phase;
    int level;
    int lives;
    int maxLives;
    int score;
    int enemiesKilled;
    int coins;
    int highScore;
    int storedCoins;
    GameMode mode;
    bool useArrowKeys;
    GamePhase settingsReturnPhase;
    int enemiesToSpawn;
    int enemiesMinimum;
    int enemiesSpawned;
    int killsAtLevelStart;
    int scoreThreshold;
    int bossesDefeated;
    bool bossActive;
    BulletSkill selectedSkill;
    int skillLevels[3];
    float skillActiveTimer;
    float skillCooldownTimer;
    float rapidFireTimer;
    float spreadShotTimer;
    float piercingTimer;
    float shieldTimer;
    float spawnTimer;
    float spawnInterval;
    float damageCooldown;
    float hitEffectTimer;
    float levelClearTimer;
} GameState;

void gameSystemInit(GameState *game);
void gameSystemStartRun(GameState *game);
void gameSystemUpdate(GameState *game, float deltaTime,
                      int screenWidth, int screenHeight,
                      float playerX, float playerY, float playerRadius);
void gameSystemDrawHUD(const GameState *game);
void gameSystemDrawMenu(const GameState *game);
void gameSystemLoadStorage(GameState *game);
void gameSystemSaveStorage(const GameState *game);

#endif
