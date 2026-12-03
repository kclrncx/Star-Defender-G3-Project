#include <raylib.h>
#include <math.h>
#include <raymath.h>
#include <stdlib.h>

#include "bulletManager.h"
#include "../enemyManager/enemyManager.h"

#define BULLET_SPEED 700.0f
#define STATIC_CHAIN_RADIUS 42.0f

typedef struct Bullet {
    float x;
    float y;
    float velocityX;
    float velocityY;
    const void *lastHitTarget;
    int hitsRemaining;
    int skillLevel;
    bool hasLastHit;
    BulletSkill skill;
    struct Bullet *next;
} Bullet;

static Bullet *bullets = NULL;

static void addBullet(float x, float y, float velocityX, float velocityY,
                      BulletSkill skill, int skillLevel, bool piercing) {
    Bullet *bullet = malloc(sizeof *bullet);
    if (bullet == NULL) return;

    bullet->x = x;
    bullet->y = y;
    bullet->velocityX = velocityX;
    bullet->velocityY = velocityY;
    bullet->lastHitTarget = NULL;
    bullet->skill = skill;
    bullet->skillLevel = skillLevel;
    bullet->hasLastHit = false;
    bullet->hitsRemaining = piercing ? 3 : 1;
    if (skill == SKILL_STATIC) bullet->hitsRemaining = 2 + skillLevel;
    if (skill == SKILL_RICOCHET) bullet->hitsRemaining = 3 + skillLevel;
    bullet->next = bullets;
    bullets = bullet;
}

void fireBullet(float playerX, float playerY, float radius,
                BulletSkill skill, int skillLevel, bool piercing) {
    addBullet(playerX, playerY - radius, 0.0f, -BULLET_SPEED,
              skill, skillLevel, piercing);
}

void fireSpreadShot(float playerX, float playerY, float radius,
                    BulletSkill skill, int skillLevel, bool piercing) {
    const float sideSpeed = 230.0f;
    addBullet(playerX, playerY - radius, 0.0f, -BULLET_SPEED,
              skill, skillLevel, piercing);
    addBullet(playerX - 5.0f, playerY - radius,
              -sideSpeed, -BULLET_SPEED * 0.88f,
              skill, skillLevel, piercing);
    addBullet(playerX + 5.0f, playerY - radius,
              sideSpeed, -BULLET_SPEED * 0.88f,
              skill, skillLevel, piercing);
}

void autoFire(float *shootTimer, float shootInterval, float deltaTime,
              float playerX, float playerY, float radius) {
    *shootTimer += deltaTime;
    if (*shootTimer >= shootInterval) {
        fireBullet(playerX, playerY, radius, SKILL_NONE, 0, false);
        *shootTimer -= shootInterval;
    }
}

static void steerBulletToNearestEnemy(Bullet *bullet, float speed) {
    float targetX;
    float targetY;
    const void *excludeEnemy = bullet->skill == SKILL_RICOCHET
        ? bullet->lastHitTarget : NULL;
    bool hasTarget = getNearestEnemyPosition(bullet->x, bullet->y,
                                             excludeEnemy, &targetX, &targetY);
    if (!hasTarget) return;

    Vector2 direction = Vector2Normalize(
        (Vector2){targetX - bullet->x, targetY - bullet->y});
    bullet->velocityX = direction.x * speed;
    bullet->velocityY = direction.y * speed;
}

void updateBullets(float deltaTime) {
    Bullet **link = &bullets;
    while (*link != NULL) {
        Bullet *bullet = *link;
        if (bullet->skill == SKILL_HOMING ||
            (bullet->skill == SKILL_RICOCHET && bullet->hasLastHit)) {
            steerBulletToNearestEnemy(bullet, BULLET_SPEED);
        }
        bullet->x += bullet->velocityX * deltaTime;
        bullet->y += bullet->velocityY * deltaTime;

        bool outsideWindow = bullet->x < -10.0f ||
            bullet->x > GetScreenWidth() + 10.0f ||
            bullet->y < -10.0f || bullet->y > GetScreenHeight() + 10.0f;
        if (outsideWindow) {
            *link = bullet->next;
            free(bullet);
        } else {
            link = &bullet->next;
        }
    }
}

bool consumeBulletAt(float x, float y, float targetRadius,
                     const void *targetId, BulletSkill *skill) {
    Bullet **link = &bullets;
    while (*link != NULL) {
        Bullet *bullet = *link;
        bool isSameTarget = bullet->hasLastHit &&
                            bullet->lastHitTarget == targetId;
        float hitRadius = targetRadius;
        if (bullet->skill == SKILL_STATIC) {
            hitRadius += STATIC_CHAIN_RADIUS + bullet->skillLevel * 12.0f;
        }

        if (!isSameTarget && CheckCollisionCircles(
                (Vector2){bullet->x, bullet->y}, 5.0f,
                (Vector2){x, y}, hitRadius)) {
            if (skill != NULL) *skill = bullet->skill;
            bullet->lastHitTarget = targetId;
            bullet->hasLastHit = true;
            bullet->hitsRemaining--;
            if (bullet->hitsRemaining <= 0) {
                *link = bullet->next;
                free(bullet);
            }
            return true;
        }
        link = &bullet->next;
    }
    return false;
}

static void drawPlayerBullet(const Bullet *bullet) {
    Color coreColor = bullet->skill == SKILL_HOMING ? SKYBLUE :
                      bullet->skill == SKILL_STATIC ? YELLOW :
                      bullet->skill == SKILL_RICOCHET ? ORANGE :
                      (Color){90, 225, 255, 255};
    Color glowColor = Fade(coreColor, 0.35f);
    Vector2 center = {bullet->x, bullet->y};
    DrawLineEx((Vector2){center.x, center.y + 5.0f},
               (Vector2){center.x, center.y + 24.0f}, 5.0f, glowColor);
    DrawLineEx((Vector2){center.x, center.y + 6.0f},
               (Vector2){center.x, center.y + 18.0f}, 2.0f, coreColor);
    DrawRectangleRounded((Rectangle){bullet->x - 2.0f, bullet->y - 8.0f,
                         4.0f, 16.0f}, 0.8f, 6, coreColor);
    DrawTriangle((Vector2){center.x, center.y - 13.0f},
                 (Vector2){center.x - 3.0f, center.y - 6.0f},
                 (Vector2){center.x + 3.0f, center.y - 6.0f}, WHITE);
}

void drawBullets(void) {
    for (Bullet *bullet = bullets; bullet != NULL; bullet = bullet->next) {
        drawPlayerBullet(bullet);
    }
}

void freeBullets(void) {
    while (bullets != NULL) {
        Bullet *next = bullets->next;
        free(bullets);
        bullets = next;
    }
}
