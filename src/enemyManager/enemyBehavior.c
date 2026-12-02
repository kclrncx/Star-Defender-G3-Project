#include "enemyManager.h"
#include "../bulletManager/bulletManager.h"
#include "../gameSystem/gameSystem.h"
#include <math.h>
#include <stdlib.h>

#include <raylib.h>
#include <raymath.h>

#define HOVER_DISTANCE 60.0f
#define HOVER_SPEED 3.0f
#define CENTER_LANE_MIN 0.25f
#define CENTER_LANE_MAX 0.75f
#define COIN_DROP_CHANCE 35
#define COIN_RADIUS 8.0f
#define COIN_FALL_SPEED 90.0f
#define MAX_DROPS 128
#define HEART_LIFETIME 6.5f
#define HEART_RADIUS 9.0f
#define ENEMY_HEART_DROP_CHANCE 12
#define MAX_ENEMY_PROJECTILES 24

typedef struct Enemy {
    EnemyType type;
    EnemyMovement movement;
    float x;
    float y;
    float startX;
    float hoverY;
    float returnX;
    float radius;
    float speed;
    float age;
    float fireTimer;
    int direction;
    int health;
    int maxHealth;
    int points;
    int bossLevel;
    bool isBoss;
    float fireInterval;
    float projectileSpeed;
    float staticEffectTimer;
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

typedef enum DropType {
    DROP_COIN,
    DROP_HEAL,
    DROP_LIFE_UPGRADE,
    DROP_RAPID_FIRE,
    DROP_SPREAD_SHOT,
    DROP_PIERCING,
    DROP_SHIELD
} DropType;

typedef struct Drop {
    float x;
    float y;
    float timer;
    int amount;
    DropType type;
    bool active;
} Drop;

static Enemy *enemies = NULL;
static EnemyProjectile *enemyProjectiles = NULL;
static Drop drops[MAX_DROPS] = {0};
static Texture2D enemyImages[ENEMY_BOSS_FINAL + 1] = {0};
static Texture2D dropImages[DROP_SHIELD + 1] = {0};

static const char *enemyImagePaths[] = {
    "resources/sprites/enemy-basic.png",
    "resources/sprites/enemy-fast.png",
    "resources/sprites/enemy-zigzag.png",
    "resources/sprites/boss-scout.png",
    "resources/sprites/boss-brute.png",
    "resources/sprites/boss-warden.png",
    "resources/sprites/boss-final.png"
};

static const char *dropImagePaths[] = {
    "resources/sprites/coin.png",
    "resources/sprites/heart.png",
    "resources/sprites/heart-upgrade.png",
    "resources/sprites/powerup-rapid.png",
    "resources/sprites/powerup-spread.png",
    "resources/sprites/powerup-piercing.png",
    "resources/sprites/powerup-shield.png"
};

static void drawSprite(Texture2D image, float x, float y, float size) {
    if (image.id == 0) return;
    Rectangle source = {0, 0, (float)image.width, (float)image.height};
    Rectangle destination = {x - size * 0.5f, y - size * 0.5f, size, size};
    DrawTexturePro(image, source, destination, (Vector2){0, 0}, 0.0f, WHITE);
}

void loadEnemyImages(void) {
    for (int i = 0; i <= ENEMY_BOSS_FINAL; i++) {
        if (FileExists(enemyImagePaths[i])) enemyImages[i] = LoadTexture(enemyImagePaths[i]);
    }
    for (int i = 0; i <= DROP_SHIELD; i++) {
        if (FileExists(dropImagePaths[i])) dropImages[i] = LoadTexture(dropImagePaths[i]);
    }
}

void unloadEnemyImages(void) {
    for (int i = 0; i <= ENEMY_BOSS_FINAL; i++) {
        if (enemyImages[i].id != 0) UnloadTexture(enemyImages[i]);
        enemyImages[i] = (Texture2D){0};
    }
    for (int i = 0; i <= DROP_SHIELD; i++) {
        if (dropImages[i].id != 0) UnloadTexture(dropImages[i]);
        dropImages[i] = (Texture2D){0};
    }
}

static void drawEnemyProjectile(const EnemyProjectile *projectile) {
    Vector2 center = {projectile->x, projectile->y};
    float radius = projectile->radius;

    DrawCircleV(center, radius + 3.0f, (Color){255, 45, 110, 70});
    DrawPoly(center, 4, radius + 1.0f, 45.0f, (Color){255, 65, 125, 255});
    DrawCircleV(center, radius * 0.45f, (Color){255, 225, 240, 255});
}

static void spawnDrop(float x, float y, DropType type, int amount) {
    for (int i = 0; i < MAX_DROPS; i++) {
        if (!drops[i].active) {
            drops[i] = (Drop){.x = x, .y = y, .timer = HEART_LIFETIME,
                              .amount = amount, .type = type, .active = true};
            return;
        }
    }
}

static void spawnBossHealingHearts(float x, float y) {
    for (int i = 0; i < 3; i++) {
        spawnDrop(x + (float)(i - 1) * 24.0f, y,
                  DROP_HEAL, GetRandomValue(1, 2));
    }
}

static void spawnRandomPowerup(float x, float y) {
    DropType type = (DropType)(DROP_RAPID_FIRE + GetRandomValue(0, 3));
    spawnDrop(x, y, type, 1);
}

static int bossLifeUpgrade(int level, int difficulty) {
    if (difficulty == MODE_NIGHTMARE) {
        if (level == 10) return 1;
        if (level == 21) return 2;
        if (level == 36 || level == 45) return 3;
        return 0;
    }
    if (level == 5 || level == 10) return 1;
    if (level == 15 || level == 20) return 2;
    if (level >= 25 && level <= 45 && level % 5 == 0) return 3;
    return 0;
}

static void addEnemyProjectile(float x, float y,
                               float playerX, float playerY,
                               float projectileSpeed) {
    int projectileCount = 0;
    for (EnemyProjectile *current = enemyProjectiles;
         current != NULL; current = current->next) {
        projectileCount++;
    }
    if (projectileCount >= MAX_ENEMY_PROJECTILES) return;

    EnemyProjectile *projectile = malloc(sizeof *projectile);
    if (projectile == NULL) return;

    Vector2 direction = Vector2Normalize(
        (Vector2){playerX - x, playerY - y}
    );

    projectile->x = x;
    projectile->y = y;
    projectile->velocityX = direction.x * projectileSpeed;
    projectile->velocityY = direction.y * projectileSpeed;
    projectile->radius = 5.0f;

    projectile->next = enemyProjectiles;
    enemyProjectiles = projectile;
}

static void spawnEnemy(EnemyType type, int screenWidth, int screenHeight,
                       int difficulty, int bossesDefeated) {
    Enemy *enemy = malloc(sizeof *enemy);
    if (enemy == NULL) return;

    enemy->type = type;
    // Most enemies use the central hover formation; only a few pass across.
    int movementRoll = GetRandomValue(0, 9);
    enemy->movement = movementRoll < 7 ? ENEMY_HOVER :
                      movementRoll < 9 ? ENEMY_NORMAL : ENEMY_PASSBY;
    enemy->age = 0.0f;
    enemy->fireTimer = 0.0f;
    enemy->staticEffectTimer = 0.0f;
    enemy->direction = 1;
    enemy->isBoss = false;
    enemy->bossLevel = 0;
    enemy->fireInterval = 2.2f - difficulty * 0.18f - bossesDefeated * 0.045f;
    if (enemy->fireInterval < 0.7f) enemy->fireInterval = 0.7f;
    enemy->fireTimer = GetRandomValue(0, (int)(enemy->fireInterval * 1000.0f)) / 1000.0f;
    enemy->projectileSpeed = 200.0f + difficulty * 20.0f
                           + bossesDefeated * 10.0f;
    float bossScaling = 1.0f + bossesDefeated * 0.12f;

    // Enemy type controls size, speed, health, and score value.
    switch (type) {
        case ENEMY_FAST:
            enemy->radius = 25.0f;
            enemy->speed = 220.0f;
            enemy->health = 1;
            enemy->points = 20;
            break;

        case ENEMY_ZIGZAG:
            enemy->radius = 35.0f;
            enemy->speed = 140.0f;
            enemy->health = 2;
            enemy->points = 15;
            break;

        case ENEMY_BASIC:
        default:
            enemy->radius = 45.0f;
            enemy->speed = 100.0f;
            enemy->health = 1;
            enemy->points = 5;
            break;
    }
    enemy->speed *= (1.0f + difficulty * 0.08f) * bossScaling;
    enemy->health += bossesDefeated;
    enemy->maxHealth = enemy->health;

    int lowestHoverY = (int)fmaxf(enemy->radius + 10.0f, screenHeight * 0.16f);
    int highestHoverY = (int)fmaxf((float)lowestHoverY, screenHeight * 0.38f);
    enemy->hoverY = (float)GetRandomValue(lowestHoverY, highestHoverY);
    int laneLeft = (int)(screenWidth * CENTER_LANE_MIN);
    int laneRight = (int)(screenWidth * CENTER_LANE_MAX);
    laneLeft = (int)fmaxf(enemy->radius, (float)laneLeft);
    laneRight = (int)fminf(screenWidth - enemy->radius, (float)laneRight);
    if (laneRight < laneLeft) laneRight = laneLeft;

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
        enemy->x = (float)GetRandomValue(laneLeft, laneRight);
        enemy->y = -enemy->radius;
    }

    enemy->startX = enemy->x;

    // Put the new enemy at the front of the linked list.
    enemy->next = enemies;
    enemies = enemy;
}

void spawnRandomEnemy(int screenWidth, int screenHeight,
                      int difficulty, int bossesDefeated) {
    EnemyType type = (EnemyType)GetRandomValue(0, 2);
    spawnEnemy(type, screenWidth, screenHeight, difficulty, bossesDefeated);
}

void spawnBoss(int level, int difficulty, int bossesDefeated,
               int screenWidth, int screenHeight) {
    EnemyType type = level == GAME_MAX_LEVEL ? ENEMY_BOSS_FINAL
        : (EnemyType)(ENEMY_BOSS_SCOUT + ((level / 5) % 3));
    Enemy *boss = malloc(sizeof *boss);
    if (boss == NULL) return;

    boss->type = type;
    boss->movement = ENEMY_HOVER;
    boss->x = screenWidth / 2.0f;
    boss->y = -50.0f;
    boss->startX = boss->x;
    boss->hoverY = fmaxf(90.0f, screenHeight * 0.22f);
    boss->radius = type == ENEMY_BOSS_BRUTE || type == ENEMY_BOSS_FINAL
        ? 48.0f : 38.0f;
    boss->speed = 80.0f + difficulty * 14.0f + bossesDefeated * 5.0f;
    boss->age = 0.0f;
    boss->fireTimer = 0.0f;
    boss->staticEffectTimer = 0.0f;
    boss->direction = 1;
    boss->isBoss = true;
    boss->bossLevel = level;
    boss->fireInterval = (type == ENEMY_BOSS_SCOUT ? 1.25f :
                          type == ENEMY_BOSS_BRUTE ? 1.8f :
                          type == ENEMY_BOSS_WARDEN ? 1.5f : 1.0f)
                         - difficulty * 0.08f - bossesDefeated * 0.025f;
    if (boss->fireInterval < 0.55f) boss->fireInterval = 0.55f;
    boss->projectileSpeed = 225.0f + difficulty * 18.0f + bossesDefeated * 10.0f;
    boss->health = (type == ENEMY_BOSS_FINAL ? 100 : 18 + level * 2)
                 + difficulty * 8 + bossesDefeated * 5;
    boss->maxHealth = boss->health;
    boss->points = level * 100;
    boss->next = enemies;
    enemies = boss;
}

bool updateEnemies(float deltaTime, int screenWidth, int screenHeight,
                   float playerX, float playerY, float playerRadius,
                   int *score, int *enemiesKilled, int *bossesDefeated,
                   int level, int difficulty) {
    bool playerWasHit = false;
    Enemy **enemyLink = &enemies;

    while (*enemyLink != NULL) {
        Enemy *enemy = *enemyLink;
        enemy->age += deltaTime;

        if (enemy->movement == ENEMY_NORMAL) {
            enemy->y += enemy->speed * deltaTime;
            if (enemy->y >= enemy->hoverY) {
                enemy->y = enemy->hoverY;
                enemy->movement = ENEMY_HOVER;
                enemy->startX = enemy->x;
            }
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
        } else if (enemy->movement == ENEMY_RETURN) {
            Vector2 toCenter = {enemy->returnX - enemy->x,
                                enemy->hoverY - enemy->y};
            float distance = Vector2Length(toCenter);
            float step = enemy->speed * deltaTime;
            if (distance <= step || distance <= 1.0f) {
                enemy->x = enemy->returnX;
                enemy->y = enemy->hoverY;
                enemy->startX = enemy->returnX;
                enemy->movement = ENEMY_HOVER;
            } else {
                Vector2 direction = Vector2Scale(toCenter, 1.0f / distance);
                enemy->x += direction.x * step;
                enemy->y += direction.y * step;
            }
        }

        // Let enemies settle in the central formation before firing.
        if (enemy->movement == ENEMY_HOVER) {
            enemy->fireTimer += deltaTime;
            if (enemy->fireTimer >= enemy->fireInterval) {
                addEnemyProjectile(
                    enemy->x,
                    enemy->y + enemy->radius,
                    playerX,
                    playerY,
                    enemy->projectileSpeed
                );
                enemy->fireTimer -= enemy->fireInterval;
            }
        }

        BulletSkill bulletSkill = SKILL_NONE;
        if (consumeBulletAt(enemy->x, enemy->y, enemy->radius,
                            enemy, &bulletSkill)) {
            if (bulletSkill == SKILL_STATIC) enemy->staticEffectTimer = 0.22f;
            enemy->health--;

            if (enemy->health <= 0) {
                if (score != NULL) *score += enemy->points;
                if (enemiesKilled != NULL) (*enemiesKilled)++;
                if (enemy->isBoss) {
                    if (bossesDefeated != NULL) (*bossesDefeated)++;
                    spawnBossHealingHearts(enemy->x, enemy->y);
                    int upgrade = bossLifeUpgrade(enemy->bossLevel, difficulty);
                    if (upgrade > 0) {
                        spawnDrop(enemy->x, enemy->y - 24.0f,
                                  DROP_LIFE_UPGRADE, upgrade);
                    }
                } else {
                    if (GetRandomValue(1, 100) <= COIN_DROP_CHANCE) {
                        spawnDrop(enemy->x, enemy->y, DROP_COIN, 1);
                    }
                    if (GetRandomValue(1, 100) <= ENEMY_HEART_DROP_CHANCE) {
                        spawnDrop(enemy->x, enemy->y, DROP_HEAL, 1);
                    }
                    if (GetRandomValue(1, 100) <= 40) {
                        spawnRandomPowerup(enemy->x, enemy->y);
                    }
                }
                *enemyLink = enemy->next;
                free(enemy);
                continue;
            }
        }

        if (enemy->staticEffectTimer > 0.0f) {
            enemy->staticEffectTimer -= deltaTime;
            if (enemy->staticEffectTimer < 0.0f) enemy->staticEffectTimer = 0.0f;
        }

        if (CheckCollisionCircles(
                (Vector2){playerX, playerY}, playerRadius,
                (Vector2){enemy->x, enemy->y}, enemy->radius)) {
            playerWasHit = true;
        }

        // Returning enemies stay alive and can still be defeated by the player.
        bool leftOrRight = enemy->movement == ENEMY_PASSBY &&
            (enemy->x < -enemy->radius ||
             enemy->x > screenWidth + enemy->radius);
        bool belowScreen = enemy->movement != ENEMY_PASSBY &&
            enemy->y - enemy->radius > screenHeight;

        if (leftOrRight) {
            int laneLeft = (int)(screenWidth * CENTER_LANE_MIN);
            int laneRight = (int)(screenWidth * CENTER_LANE_MAX);
            laneLeft = (int)fmaxf(enemy->radius, (float)laneLeft);
            laneRight = (int)fminf(screenWidth - enemy->radius, (float)laneRight);
            if (laneRight < laneLeft) laneRight = laneLeft;
            enemy->returnX = (float)GetRandomValue(laneLeft, laneRight);
            enemy->movement = ENEMY_RETURN;
            enemy->fireTimer = 0.0f;
        } else if (belowScreen) {
            enemy->movement = ENEMY_HOVER;
            enemy->y = enemy->hoverY;
            enemy->startX = Clamp(enemy->x,
                screenWidth * CENTER_LANE_MIN,
                screenWidth * CENTER_LANE_MAX);
            enemy->x = enemy->startX;
        }
        enemyLink = &enemy->next;
    }

    EnemyProjectile **projectileLink = &enemyProjectiles;

    while (*projectileLink != NULL) {
        EnemyProjectile *projectile = *projectileLink;

        projectile->x += projectile->velocityX * deltaTime;
        projectile->y += projectile->velocityY * deltaTime;

        bool projectileHitPlayer = CheckCollisionCircles(
                (Vector2){playerX, playerY}, playerRadius,
                (Vector2){projectile->x, projectile->y},
                projectile->radius);
        if (projectileHitPlayer) {
            playerWasHit = true;
        }

        bool outsideWindow =
            projectile->x < -projectile->radius ||
            projectile->x > screenWidth + projectile->radius ||
            projectile->y < -projectile->radius ||
            projectile->y > screenHeight + projectile->radius;

        if (outsideWindow || projectileHitPlayer) {
            *projectileLink = projectile->next;
            free(projectile);
        } else {
            projectileLink = &projectile->next;
        }
    }

    return playerWasHit;
}

void updateDrops(float deltaTime, int screenHeight,
                 float playerX, float playerY, float playerRadius,
                 int *coinsCollected, int *lives, int *maxLives,
                 float *rapidFireTimer, float *spreadShotTimer,
                 float *piercingTimer, float *shieldTimer) {
    // Drops use a fixed-size array; their short lifetimes need no linked list.
    for (int i = 0; i < MAX_DROPS; i++) {
        Drop *drop = &drops[i];
        if (!drop->active) continue;

        drop->y += COIN_FALL_SPEED * deltaTime;
        if (drop->type != DROP_COIN) {
            drop->timer -= deltaTime;
            if (drop->timer <= 0.0f) {
                drop->active = false;
                continue;
            }
        }
        float dropRadius = drop->type == DROP_COIN ? COIN_RADIUS : HEART_RADIUS;

        if (CheckCollisionCircles(
                (Vector2){playerX, playerY}, playerRadius,
                (Vector2){drop->x, drop->y}, dropRadius)) {
            if (drop->type == DROP_COIN) {
                if (coinsCollected != NULL) (*coinsCollected)++;
            } else if (drop->type == DROP_LIFE_UPGRADE) {
                if (maxLives != NULL) *maxLives += drop->amount;
                if (lives != NULL) *lives += drop->amount;
            } else if (drop->type == DROP_HEAL && lives != NULL && maxLives != NULL) {
                *lives += drop->amount;
                if (*lives > *maxLives) *lives = *maxLives;
            } else if (drop->type == DROP_RAPID_FIRE && rapidFireTimer != NULL) {
                *rapidFireTimer = 8.0f;
            } else if (drop->type == DROP_SPREAD_SHOT && spreadShotTimer != NULL) {
                *spreadShotTimer = 8.0f;
            } else if (drop->type == DROP_PIERCING && piercingTimer != NULL) {
                *piercingTimer = 8.0f;
            } else if (drop->type == DROP_SHIELD && shieldTimer != NULL) {
                *shieldTimer = 8.0f;
            }
            drop->active = false;
        } else if (drop->y - dropRadius > screenHeight) {
            drop->active = false;
        }
    }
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

            case ENEMY_BOSS_SCOUT:
                color = SKYBLUE;
                break;
            case ENEMY_BOSS_BRUTE:
                color = MAROON;
                break;
            case ENEMY_BOSS_WARDEN:
                color = VIOLET;
                break;
            case ENEMY_BOSS_FINAL:
                color = GOLD;
                break;

            case ENEMY_BASIC:
            default:
                color = GREEN;
                break;
        }

        Texture2D image = enemyImages[enemy->type];
        if (image.id != 0) {
            drawSprite(image, enemy->x, enemy->y, enemy->radius * 2.6f);
        } else if (enemy->isBoss) {
            DrawPoly((Vector2){enemy->x, enemy->y}, 6,
                     enemy->radius, (float)(GetTime() * 20.0), color);
            DrawCircle((int)enemy->x, (int)enemy->y,
                       (int)(enemy->radius * 0.48f), WHITE);
        } else {
            DrawCircle((int)enemy->x, (int)enemy->y,
                       (int)enemy->radius, color);
        }

        int barWidth = enemy->isBoss ? 120 : 40;
        int barHeight = enemy->isBoss ? 9 : 5;
        int barX = (int)enemy->x - barWidth / 2;
        int barY = (int)(enemy->y + enemy->radius + 4.0f);
        float healthRatio = (float)enemy->health / enemy->maxHealth;

        DrawRectangle(barX, barY, barWidth, barHeight, DARKGRAY);
        DrawRectangle(barX, barY, (int)(barWidth * healthRatio),
                      barHeight, GREEN);

        if (enemy->staticEffectTimer > 0.0f) {
            float pulse = enemy->staticEffectTimer / 0.22f;
            for (int arc = 0; arc < 3; arc++) {
                float angle = (float)arc * (2.0f * PI / 3.0f)
                            + (float)GetTime() * 7.0f;
                Vector2 previous = {
                    enemy->x + cosf(angle) * enemy->radius * 0.35f,
                    enemy->y + sinf(angle) * enemy->radius * 0.35f
                };
                for (int segment = 1; segment <= 4; segment++) {
                    float t = (float)segment / 4.0f;
                    float distance = enemy->radius * (0.35f + t * 0.9f);
                    float jitter = ((segment + arc) % 2 == 0 ? 1.0f : -1.0f)
                                 * enemy->radius * 0.12f;
                    Vector2 point = {
                        enemy->x + cosf(angle) * distance + cosf(angle + PI / 2.0f) * jitter,
                        enemy->y + sinf(angle) * distance + sinf(angle + PI / 2.0f) * jitter
                    };
                    DrawLineEx(previous, point, enemy->isBoss ? 3.0f : 2.0f,
                               (Color){120, 235, 255, (unsigned char)(255.0f * pulse)});
                    previous = point;
                }
            }
        }

        enemy = enemy->next;
    }

    EnemyProjectile *projectile = enemyProjectiles;

    while (projectile != NULL) {
        drawEnemyProjectile(projectile);
        projectile = projectile->next;
    }
}

void drawCoins(void) {
    for (int i = 0; i < MAX_DROPS; i++) {
        Drop *drop = &drops[i];
        if (!drop->active) continue;
        Texture2D image = dropImages[drop->type];
        if (image.id != 0) {
            drawSprite(image, drop->x, drop->y,
                       drop->type == DROP_COIN ? COIN_RADIUS * 5.0f : HEART_RADIUS * 5.0f);
        } else if (drop->type == DROP_COIN) {
            DrawCircle((int)drop->x, (int)drop->y, (int)COIN_RADIUS, GOLD);
        } else if (drop->type == DROP_HEAL || drop->type == DROP_LIFE_UPGRADE) {
            Color heartColor = drop->type == DROP_LIFE_UPGRADE ? SKYBLUE : RED;
            DrawCircle((int)(drop->x - 4), (int)drop->y, 5, heartColor);
            DrawCircle((int)(drop->x + 4), (int)drop->y, 5, heartColor);
            DrawTriangle((Vector2){drop->x - 9, drop->y + 1},
                (Vector2){drop->x + 9, drop->y + 1},
                (Vector2){drop->x, drop->y + 12}, heartColor);
        } else {
            Color powerColor = drop->type == DROP_RAPID_FIRE ? ORANGE :
                               drop->type == DROP_SPREAD_SHOT ? SKYBLUE :
                               drop->type == DROP_PIERCING ? VIOLET : GREEN;
            DrawPoly((Vector2){drop->x, drop->y}, 4, 10.0f, 45.0f, powerColor);
            DrawCircle((int)drop->x, (int)drop->y, 3, WHITE);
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

int getActiveBossCount(void) {
    int count = 0;
    for (Enemy *enemy = enemies; enemy != NULL; enemy = enemy->next) {
        if (enemy->isBoss) count++;
    }
    return count;
}

bool getNearestEnemyPosition(float x, float y, const void *excludeEnemy,
                             float *targetX, float *targetY) {
    Enemy *nearest = NULL;
    float nearestDistance = INFINITY;
    for (Enemy *enemy = enemies; enemy != NULL; enemy = enemy->next) {
        if (enemy == excludeEnemy) continue;
        float dx = enemy->x - x;
        float dy = enemy->y - y;
        float distance = dx * dx + dy * dy;
        if (distance < nearestDistance) {
            nearest = enemy;
            nearestDistance = distance;
        }
    }
    if (nearest == NULL) return false;
    if (targetX != NULL) *targetX = nearest->x;
    if (targetY != NULL) *targetY = nearest->y;
    return true;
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

    for (int i = 0; i < MAX_DROPS; i++) {
        drops[i].active = false;
    }
}
