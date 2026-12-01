
#include "enemyManager.h"
#include "../bulletManager/bulletManager.h"

#include <math.h>
#include <stdlib.h>

#include <raylib.h>
#include <raymath.h>

typedef struct Enemy {
    EnemyType type;
    float x, y;
    float startX;
    float hoverY;
    float radius;
    float speed;
    float age;
    float fireTimer;
    int direction;
    struct Enemy *next;
} Enemy;

typedef struct EnemyProjectile {
    float x, y;
    float velocityX, velocityY;
    float radius;
    struct EnemyProjectile *next;
} EnemyProjectile;

static Enemy *enemies = NULL;
static EnemyProjectile *enemyProjectiles = NULL;

static void addEnemyProjectile(float x, float y,
                               float playerX, float playerY) {
    EnemyProjectile *p = malloc(sizeof *p);
    if (p == NULL) return;

    Vector2 direction = Vector2Normalize(
        (Vector2){playerX - x, playerY - y}
    );

    p->x = x;
    p->y = y;
    p->velocityX = direction.x * 260.0f;
    p->velocityY = direction.y * 260.0f;
    p->radius = 5.0f;

    p->next = enemyProjectiles;
    enemyProjectiles = p;
}

static void spawnEnemy(EnemyType type, int screenWidth) {
    Enemy *enemy = malloc(sizeof *enemy);
    if (enemy == NULL) return;

    enemy->type = type;
    enemy->age = 0.0f;
    enemy->fireTimer = 0.0f;
    enemy->direction = 1;

    switch (type) {
        case ENEMY_FAST:
            enemy->radius = 12.0f;
            enemy->speed = 180.0f;
            enemy->hoverY = 160.0f;
            enemy->y = -25.0f;
            break;

        case ENEMY_ZIGZAG:
            enemy->radius = 16.0f;
            enemy->speed = 220.0f;
            enemy->hoverY = (float)GetRandomValue(120, 300);
            enemy->y = enemy->hoverY;

            enemy->direction =
                GetRandomValue(0, 1) == 0 ? 1 : -1;

            enemy->x = enemy->direction == 1
                       ? -20.0f : screenWidth + 20.0f;
            break;

        case ENEMY_BASIC:
        default:
            enemy->radius = 20.0f;
            enemy->speed = 100.0f;
            enemy->hoverY = 110.0f;
            enemy->y = -25.0f;
            break;
    }

    if (type != ENEMY_ZIGZAG) {
        int margin = (int)enemy->radius;
        enemy->x = (float)GetRandomValue(
            margin, screenWidth - margin
        );
    }

    enemy->startX = enemy->x;

    enemy->next = enemies;
    enemies = enemy;
}

void spawner(float *spawnTimer, float spawnInterval,
             float deltaTime, int screenWidth) {
    *spawnTimer += deltaTime;

    if (*spawnTimer >= spawnInterval) {
        EnemyType type = (EnemyType)GetRandomValue(0, 2);
        spawnEnemy(type, screenWidth);
        *spawnTimer -= spawnInterval;
    }
}

bool updateEnemies(float deltaTime, int screenWidth, int screenHeight,
                   float playerX, float playerY, float playerRadius) {
    bool playerWasHit = false;
    Enemy **link = &enemies;

    while (*link != NULL) {
        Enemy *enemy = *link;
        enemy->age += deltaTime;

        // Enemy movement
        if (enemy->type == ENEMY_ZIGZAG) {
            // Hard enemy: moves sideways while going downward.
            enemy->x += enemy->speed *
                        enemy->direction * deltaTime;

            enemy->y += enemy->speed * 0.5f * deltaTime;

            // Reverse horizontal direction at screen edges.
            if (enemy->x <= enemy->radius) {
                enemy->direction = 1;
            }
            else if (enemy->x >= screenWidth - enemy->radius) {
                enemy->direction = -1;
            }
        }
        else {
            // Easy and Medium enemies continuously move downward.
            enemy->y += enemy->speed * deltaTime;

            if (enemy->type == ENEMY_FAST) {
                // Medium enemy: faster side-to-side movement.
                enemy->x = enemy->startX +
                           sinf(enemy->age * 1.8f) * 70.0f;
            }
            else {
                // Easy enemy: gentle side-to-side movement.
                enemy->x = enemy->startX +
                           sinf(enemy->age * 0.8f) * 30.0f;
            }

            enemy->x = Clamp(
                enemy->x,
                enemy->radius,
                screenWidth - enemy->radius
            );
        }

        // Enemy projectiles
        enemy->fireTimer += deltaTime;

        if (enemy->fireTimer >= 1.3f) {
            addEnemyProjectile(
                enemy->x,
                enemy->y + enemy->radius,
                playerX,
                playerY
            );

            enemy->fireTimer -= 1.3f;
        }

        // Check collision with player's bullets.
        if (consumeBulletAt(enemy->x, enemy->y, enemy->radius)) {
            *link = enemy->next;
            free(enemy);
            continue;
        }

        // Check collision with player.
        if (CheckCollisionCircles(
                (Vector2){playerX, playerY}, playerRadius,
                (Vector2){enemy->x, enemy->y}, enemy->radius)) {
            playerWasHit = true;
        }

        // Remove enemies that leave the bottom of the screen.
        bool outsideScreen =
            enemy->y - enemy->radius > screenHeight;

        if (outsideScreen) {
            *link = enemy->next;
            free(enemy);
        }
        else {
            link = &enemy->next;
        }
    }

    // Update enemy projectiles.
    EnemyProjectile **pLink = &enemyProjectiles;

    while (*pLink != NULL) {
        EnemyProjectile *p = *pLink;

        p->x += p->velocityX * deltaTime;
        p->y += p->velocityY * deltaTime;

        bool hitPlayer = CheckCollisionCircles(
            (Vector2){playerX, playerY}, playerRadius,
            (Vector2){p->x, p->y}, p->radius
        );

        if (hitPlayer) {
            playerWasHit = true;
        }

        bool outside =
            p->x < -p->radius ||
            p->x > screenWidth + p->radius ||
            p->y < -p->radius ||
            p->y > screenHeight + p->radius;

        if (outside || hitPlayer) {
            *pLink = p->next;
            free(p);
        }
        else {
            pLink = &p->next;
        }
    }

    return playerWasHit;
}

void drawEnemies(void) {
    Enemy *enemy = enemies;

    while (enemy != NULL) {
        Color color = GREEN;

        switch (enemy->type) {
            case ENEMY_FAST:
                color = ORANGE;
                break;

            case ENEMY_ZIGZAG:
                color = PURPLE;
                break;

            case ENEMY_BASIC:
            default:
                color = GREEN;
                break;
        }

        DrawCircle(
            (int)enemy->x,
            (int)enemy->y,
            (int)enemy->radius,
            color
        );

        enemy = enemy->next;
    }

    EnemyProjectile *p = enemyProjectiles;

    while (p != NULL) {
        DrawCircle(
            (int)p->x,
            (int)p->y,
            (int)p->radius,
            YELLOW
        );

        p = p->next;
    }
}

void checkIfGameOver(float deltaTime, int screenWidth,
                     int screenHeight, float player_X,
                     float player_Y, float radius,
                     bool *gameOver) {
    if (!*gameOver &&
        updateEnemies(deltaTime, screenWidth, screenHeight,
                      player_X, player_Y, radius)) {
        *gameOver = true;
    }
}

void freeEnemies(void) {
    while (enemies != NULL) {
        Enemy *next = enemies->next;
        free(enemies);
        enemies = next;
    }

    while (enemyProjectiles != NULL) {
        EnemyProjectile *next = enemyProjectiles->next;
        free(enemyProjectiles);
        enemyProjectiles = next;
    }
}
