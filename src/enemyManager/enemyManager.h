#ifndef ENEMY_MANAGER_H
#define ENEMY_MANAGER_H

#include <stdbool.h>
#include "../bulletManager/bulletManager.h"

typedef enum EnemyType {
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_ZIGZAG,
    ENEMY_BOSS_SCOUT,
    ENEMY_BOSS_BRUTE,
    ENEMY_BOSS_WARDEN,
    ENEMY_BOSS_FINAL
} EnemyType;

typedef enum EnemyMovement {
    ENEMY_NORMAL,
    ENEMY_HOVER,
    ENEMY_PASSBY,
    ENEMY_RETURN
} EnemyMovement;

void spawnRandomEnemy(int screenWidth, int screenHeight,
                      int difficulty, int bossesDefeated);
void spawnBoss(int level, int difficulty, int bossesDefeated,
               int screenWidth, int screenHeight);

bool updateEnemies(float deltaTime, int screenWidth, int screenHeight,
                   float playerX, float playerY, float playerRadius,
                   int *score, int *enemiesKilled, int *bossesDefeated,
                   int level, int difficulty);
void updateDrops(float deltaTime, int screenHeight,
                 float playerX, float playerY, float playerRadius,
                 int *coinsCollected, int *lives, int *maxLives,
                 float *rapidFireTimer, float *spreadShotTimer,
                 float *piercingTimer, float *shieldTimer);
int getActiveEnemyCount(void);
int getActiveBossCount(void);
bool getNearestEnemyPosition(float x, float y, const void *excludeEnemy,
                             float *targetX, float *targetY);

void drawEnemies(void);
void drawCoins(void);
void loadEnemyImages(void);
void unloadEnemyImages(void);
void freeEnemies(void);

#endif
