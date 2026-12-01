
#include <raylib.h>
#include <stdlib.h>
#include <math.h>
#include "enemy.h"

#define SMALL_ENEMY_SPEED 100.0f
#define LARGE_ENEMY_SPEED 60.0f
#define HOVER_DISTANCE 60.0f
#define HOVER_SPEED 3.0f

void enemyListInit(EnemyList *list) {
    list->head = NULL;
    list->count = 0;
    list->nextID = 1;
}

Enemy *createEnemy(EnemyList *list, EnemyType type,
                   float x, float y) {
    Enemy *newEnemy = malloc(sizeof(Enemy));

    if (newEnemy == NULL) {
        return NULL;
    }

    newEnemy->id = list->nextID++;
    newEnemy->type = type;
    newEnemy->x = x;
    newEnemy->y = y;
    newEnemy->originX = x;
    newEnemy->elapsed = 0.0f;
    newEnemy->direction = 1;
    newEnemy->movement = ENEMY_NORMAL;
    newEnemy->next = NULL;

    if (type == ENEMY_SMALL) {
        newEnemy->speed = SMALL_ENEMY_SPEED;
        newEnemy->radius = 12.0f;
        newEnemy->health = SMALL_ENEMY_HEALTH;
        newEnemy->points = SMALL_ENEMY_POINTS;
    } else {
        newEnemy->speed = LARGE_ENEMY_SPEED;
        newEnemy->radius = 20.0f;
        newEnemy->health = LARGE_ENEMY_HEALTH;
        newEnemy->points = LARGE_ENEMY_POINTS;
    }

    return newEnemy;
}

void insertEnemy(EnemyList *list, Enemy *newEnemy) {
    if (newEnemy == NULL) {
        return;
    }

    newEnemy->next = list->head;
    list->head = newEnemy;
    list->count++;
}

void spawnEnemy(EnemyList *list, int screenWidth) {
    if (screenWidth <= 40) {
        return;
    }

    EnemyType type = GetRandomValue(0, 1) == 0
                     ? ENEMY_SMALL : ENEMY_LARGE;

    EnemyMovement movement =
        (EnemyMovement)GetRandomValue(0, 2);

    float x;
    float y;

    if (movement == ENEMY_PASSBY) {
        int side = GetRandomValue(0, 1);

        if (side == 0) {
            x = -20.0f;
        } else {
            x = screenWidth + 20.0f;
        }

        y = (float)GetRandomValue(100, 500);
    } else {
        x = (float)GetRandomValue(20, screenWidth - 20);
        y = -20.0f;
    }

    Enemy *newEnemy = createEnemy(list, type, x, y);

    if (newEnemy == NULL) {
        return;
    }

    newEnemy->movement = movement;

    if (movement == ENEMY_PASSBY) {
        newEnemy->direction = (x < 0) ? 1 : -1;
        newEnemy->speed += 100.0f;
    }

    insertEnemy(list, newEnemy);
}

void updateEnemies(EnemyList *list, float deltaTime,
                   int screenWidth, int screenHeight) {
    Enemy **link = &list->head;

    while (*link != NULL) {
        Enemy *enemy = *link;

        enemy->elapsed += deltaTime;

        if (enemy->movement == ENEMY_NORMAL) {
            enemy->y += enemy->speed * deltaTime;
        }
        else if (enemy->movement == ENEMY_HOVER) {
            enemy->y += enemy->speed * deltaTime;

            enemy->x = enemy->originX +
                sinf(enemy->elapsed * HOVER_SPEED)
                * HOVER_DISTANCE;
        }
        else if (enemy->movement == ENEMY_PASSBY) {
            enemy->x += enemy->speed *
                        enemy->direction * deltaTime;
        }

        bool shouldRemove = false;

        if (enemy->movement == ENEMY_PASSBY) {
            if (enemy->x < -enemy->radius ||
                enemy->x > screenWidth + enemy->radius) {
                shouldRemove = true;
            }
        } else if (enemy->y - enemy->radius > screenHeight) {
            shouldRemove = true;
        }

        if (shouldRemove) {
            *link = enemy->next;
            free(enemy);
            list->count--;
        } else {
            link = &enemy->next;
        }
    }
}

int hitEnemy(EnemyList *list, float bulletX, float bulletY) {
    Enemy **link = &list->head;

    while (*link != NULL) {
        Enemy *enemy = *link;

        if (CheckCollisionCircles(
                (Vector2){bulletX, bulletY}, 5.0f,
                (Vector2){enemy->x, enemy->y}, enemy->radius)) {

            enemy->health--;

            if (enemy->health <= 0) {
                int earnedPoints = enemy->points;

                *link = enemy->next;
                free(enemy);
                list->count--;

                return earnedPoints;
            }

            return 0;
        }

        link = &enemy->next;
    }

    return 0;
}

void removeEnemy(EnemyList *list, int id) {
    Enemy **link = &list->head;

    while (*link != NULL) {
        Enemy *enemy = *link;

        if (enemy->id == id) {
            *link = enemy->next;
            free(enemy);
            list->count--;
            return;
        }

        link = &enemy->next;
    }
}

void drawEnemies(EnemyList *list) {
    Enemy *enemy = list->head;

    while (enemy != NULL) {
        Color enemyColor = enemy->type == ENEMY_SMALL
                           ? GREEN : RED;

        DrawCircle((int)enemy->x, (int)enemy->y,
                   (int)enemy->radius, enemyColor);

        enemy = enemy->next;
    }
}

void freeEnemies(EnemyList *list) {
    Enemy *current = list->head;

    while (current != NULL) {
        Enemy *next = current->next;
        free(current);
        current = next;
    }

    list->head = NULL;
    list->count = 0;
}
