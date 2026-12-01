
#ifndef ENEMY_H
#define ENEMY_H

#include <stdbool.h>

#define SMALL_ENEMY_POINTS 10
#define LARGE_ENEMY_POINTS 30

#define SMALL_ENEMY_HEALTH 1
#define LARGE_ENEMY_HEALTH 2

typedef enum EnemyType {
    ENEMY_SMALL,
    ENEMY_LARGE
} EnemyType;

typedef enum EnemyMovement {
    ENEMY_NORMAL,
    ENEMY_HOVER,
    ENEMY_PASSBY
} EnemyMovement;

typedef struct Enemy {
    int id;
    EnemyType type;

    EnemyMovement movement;

    float originX;
    float elapsed;
    int direction;

    float x;
    float y;

    float speed;
    float radius;

    int health;
    int points;

    struct Enemy *next;
} Enemy;

typedef struct EnemyList {
    Enemy *head;
    int count;
    int nextID;
} EnemyList;

void enemyListInit(EnemyList *list);

Enemy *createEnemy(EnemyList *list, EnemyType type,
                   float x, float y);

void insertEnemy(EnemyList *list, Enemy *newEnemy);

void spawnEnemy(EnemyList *list, int screenWidth);

void updateEnemies(EnemyList *list, float deltaTime,
                   int screenWidth, int screenHeight);

int hitEnemy(EnemyList *list, float bulletX, float bulletY);

void removeEnemy(EnemyList *list, int id);

void drawEnemies(EnemyList *list);

void freeEnemies(EnemyList *list);

#endif
