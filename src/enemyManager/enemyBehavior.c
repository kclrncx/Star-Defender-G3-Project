#include "enemyManager.h"
#include "../bulletManager/bulletManager.h"
#include <math.h>
#include <stdlib.h>

#include <raylib.h>
#include <raymath.h>

#define HOVER_DISTANCE 60.0f
#define HOVER_SPEED 3.0f
#define MAX_COIN_DROPS 64
#define COIN_DROP_CHANCE 35
#define COIN_RADIUS 8.0f
#define COIN_FALL_SPEED 90.0f

typedef struct Enemy {
    EnemyType type;
    EnemyMovement movement;
    float x;
    float y;
    float startX;
    float hoverY;
    float radius;
    float speed;
    float age;
    float fireTimer;
    int direction;
    int health;
    int maxHealth;
    int points;
    struct Enemy *next;
} Enemy;

typedef struct EnemyProjectile {
    float x;
    float y;
    float velocityX;
    float velocityY;
    float radius;
    struct EnemyProjectile *next;
} EnemyProjectile;

typedef struct Coin {
    float x;
    float y;
    bool active;
} Coin;

static Enemy *enemies = NULL;
static EnemyProjectile *enemyProjectiles = NULL;
static Coin coinDrops[MAX_COIN_DROPS] = {0};

static void spawnCoin(float x, float y) {
    for (int i = 0; i < MAX_COIN_DROPS; i++) {
        if (!coinDrops[i].active) {
            coinDrops[i].x = x;
            coinDrops[i].y = y;
            coinDrops[i].active = true;
            return;
        }
    }
}

static void addEnemyProjectile(float x, float y,
                               float playerX, float playerY) {
    EnemyProjectile *projectile = malloc(sizeof *projectile);
    if (projectile == NULL) return;

    Vector2 direction = Vector2Normalize(
        (Vector2){playerX - x, playerY - y}
    );

    projectile->x = x;
    projectile->y = y;
    projectile->velocityX = direction.x * 260.0f;
    projectile->velocityY = direction.y * 260.0f;
    projectile->radius = 5.0f;

    projectile->next = enemyProjectiles;
    enemyProjectiles = projectile;
}

static void spawnEnemy(EnemyType type, int screenWidth, int screenHeight) {
    Enemy *enemy = malloc(sizeof *enemy);
    if (enemy == NULL) return;

    enemy->type = type;
    enemy->movement = (EnemyMovement)GetRandomValue(0, 2);
    enemy->age = 0.0f;
    enemy->fireTimer = 0.0f;
    enemy->direction = 1;

    // Enemy type controls size, speed, health, and score value.
    switch (type) {
        case ENEMY_FAST:
            enemy->radius = 12.0f;
            enemy->speed = 220.0f;
            enemy->health = 1;
            enemy->points = 15;
            break;

        case ENEMY_ZIGZAG:
            enemy->radius = 16.0f;
            enemy->speed = 140.0f;
            enemy->health = 2;
            enemy->points = 30;
            break;

        case ENEMY_BASIC:
        default:
            enemy->radius = 20.0f;
            enemy->speed = 100.0f;
            enemy->health = 1;
            enemy->points = 10;
            break;
    }
    enemy->maxHealth = enemy->health;

    int lowestHoverY = (int)enemy->radius + 10;
    int highestHoverY = screenHeight / 2;
    if (highestHoverY < lowestHoverY) {
        highestHoverY = lowestHoverY;
    }
    enemy->hoverY = (float)GetRandomValue(lowestHoverY, highestHoverY);

    if (enemy->movement == ENEMY_PASSBY) {
        bool enterFromLeft = GetRandomValue(0, 1) == 0;
        enemy->x = enterFromLeft ? -enemy->radius : screenWidth + enemy->radius;
        enemy->y = (float)GetRandomValue(
            (int)enemy->radius,
            screenHeight - (int)enemy->radius
        );
        enemy->direction = enterFromLeft ? 1 : -1;
        enemy->speed += 100.0f;
    } else {
        int margin = (int)enemy->radius;
        enemy->x = (float)GetRandomValue(margin, screenWidth - margin);
        enemy->y = -enemy->radius;
    }

    enemy->startX = enemy->x;

    // Put the new enemy at the front of the linked list.
    enemy->next = enemies;
    enemies = enemy;
}

void spawnRandomEnemy(int screenWidth, int screenHeight) {
    EnemyType type = (EnemyType)GetRandomValue(0, 2);
    spawnEnemy(type, screenWidth, screenHeight);
}

bool updateEnemies(float deltaTime, int screenWidth, int screenHeight,
                   float playerX, float playerY, float playerRadius,
                   int *score, int *enemiesKilled, int *coinsCollected) {
    bool playerWasHit = false;
    Enemy **enemyLink = &enemies;

    while (*enemyLink != NULL) {
        Enemy *enemy = *enemyLink;
        enemy->age += deltaTime;

        if (enemy->movement == ENEMY_NORMAL) {
            enemy->y += enemy->speed * deltaTime;
        } else if (enemy->movement == ENEMY_HOVER) {
            // Descend to the assigned height, then stay there and sway.
            if (enemy->y < enemy->hoverY) {
                enemy->y += enemy->speed * deltaTime;
                if (enemy->y > enemy->hoverY) {
                    enemy->y = enemy->hoverY;
                }
            }

            enemy->x = Clamp(
                enemy->startX + sinf(enemy->age * HOVER_SPEED) * HOVER_DISTANCE,
                enemy->radius,
                screenWidth - enemy->radius
            );
        } else if (enemy->movement == ENEMY_PASSBY) {
            enemy->x += enemy->speed * enemy->direction * deltaTime;
        }

        // Keep the existing enemy shooting behavior for all movement modes.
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

        if (consumeBulletAt(enemy->x, enemy->y, enemy->radius)) {
            enemy->health--;

            if (enemy->health <= 0) {
                if (score != NULL) *score += enemy->points;
                if (enemiesKilled != NULL) (*enemiesKilled)++;
                if (GetRandomValue(1, 100) <= COIN_DROP_CHANCE) {
                    spawnCoin(enemy->x, enemy->y);
                }
                *enemyLink = enemy->next;
                free(enemy);
                continue;
            }
        }

        if (CheckCollisionCircles(
                (Vector2){playerX, playerY}, playerRadius,
                (Vector2){enemy->x, enemy->y}, enemy->radius)) {
            playerWasHit = true;
        }

        // Remove enemies after they leave the window in their movement direction.
        bool leftOrRight = enemy->movement == ENEMY_PASSBY &&
            (enemy->x < -enemy->radius ||
             enemy->x > screenWidth + enemy->radius);
        bool belowScreen = enemy->movement != ENEMY_PASSBY &&
            enemy->y - enemy->radius > screenHeight;

        if (leftOrRight || belowScreen) {
            *enemyLink = enemy->next;
            free(enemy);
        } else {
            enemyLink = &enemy->next;
        }
    }

    EnemyProjectile **projectileLink = &enemyProjectiles;

    while (*projectileLink != NULL) {
        EnemyProjectile *projectile = *projectileLink;

        projectile->x += projectile->velocityX * deltaTime;
        projectile->y += projectile->velocityY * deltaTime;

        if (CheckCollisionCircles(
                (Vector2){playerX, playerY}, playerRadius,
                (Vector2){projectile->x, projectile->y},
                projectile->radius)) {
            playerWasHit = true;
        }

        bool outsideWindow =
            projectile->x < -projectile->radius ||
            projectile->x > screenWidth + projectile->radius ||
            projectile->y < -projectile->radius ||
            projectile->y > screenHeight + projectile->radius;

        if (outsideWindow || playerWasHit) {
            *projectileLink = projectile->next;
            free(projectile);
        } else {
            projectileLink = &projectile->next;
        }
    }

    // Coins use a fixed-size array rather than another linked list.
    for (int i = 0; i < MAX_COIN_DROPS; i++) {
        Coin *coin = &coinDrops[i];
        if (!coin->active) continue;

        coin->y += COIN_FALL_SPEED * deltaTime;

        if (CheckCollisionCircles(
                (Vector2){playerX, playerY}, playerRadius,
                (Vector2){coin->x, coin->y}, COIN_RADIUS)) {
            coin->active = false;
            if (coinsCollected != NULL) (*coinsCollected)++;
        } else if (coin->y - COIN_RADIUS > screenHeight) {
            coin->active = false;
        }
    }

    return playerWasHit;
}

void drawEnemies(void) {
    Enemy *enemy = enemies;

    while (enemy != NULL) {
        Color color = RED;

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

        DrawCircle((int)enemy->x, (int)enemy->y,
                   (int)enemy->radius, color);

        int barWidth = 40;
        int barHeight = 5;
        int barX = (int)enemy->x - barWidth / 2;
        int barY = (int)(enemy->y + enemy->radius + 4.0f);
        float healthRatio = (float)enemy->health / enemy->maxHealth;

        DrawRectangle(barX, barY, barWidth, barHeight, DARKGRAY);
        DrawRectangle(barX, barY, (int)(barWidth * healthRatio),
                      barHeight, GREEN);

        enemy = enemy->next;
    }

    EnemyProjectile *projectile = enemyProjectiles;

    while (projectile != NULL) {
        DrawCircle((int)projectile->x, (int)projectile->y,
                   (int)projectile->radius, YELLOW);
        projectile = projectile->next;
    }
}

void drawCoins(void) {
    for (int i = 0; i < MAX_COIN_DROPS; i++) {
        if (coinDrops[i].active) {
            DrawCircle((int)coinDrops[i].x, (int)coinDrops[i].y,
                       (int)COIN_RADIUS, GOLD);
        }
    }
}

int getActiveEnemyCount(void) {
    int count = 0;
    Enemy *enemy = enemies;

    while (enemy != NULL) {
        count++;
        enemy = enemy->next;
    }

    return count;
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

    for (int i = 0; i < MAX_COIN_DROPS; i++) {
        coinDrops[i].active = false;
    }
}
