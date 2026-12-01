#ifndef ENEMY_MANAGER_H
#define ENEMY_MANAGER_H

#include <stdbool.h>

typedef enum EnemyType {
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_ZIGZAG
} EnemyType;

typedef enum EnemyMovement {
    ENEMY_NORMAL,
    ENEMY_HOVER,
    ENEMY_PASSBY
} EnemyMovement;

void spawnRandomEnemy(int screenWidth, int screenHeight);

bool updateEnemies(float deltaTime, int screenWidth, int screenHeight,
                   float playerX, float playerY, float playerRadius,
                   int *score, int *enemiesKilled, int *coinsCollected);
int getActiveEnemyCount(void);

void drawEnemies(void);
void drawCoins(void);
void freeEnemies(void);

#endif
