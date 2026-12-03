#ifndef BULLET_MANAGER_H
#define BULLET_MANAGER_H

#include <stdbool.h>

typedef enum BulletSkill {
    SKILL_NONE,
    SKILL_HOMING,
    SKILL_STATIC,
    SKILL_RICOCHET
} BulletSkill;

void autoFire(float *shootTimer, float shootInterval, float deltaTime,
              float playerX, float playerY, float radius);
void fireBullet(float playerX, float playerY, float radius,
                BulletSkill skill, int skillLevel, bool piercing);
void fireSpreadShot(float playerX, float playerY, float radius,
                    BulletSkill skill, int skillLevel, bool piercing);
void updateBullets(float deltaTime);
void drawBullets(void);
void freeBullets(void);
bool consumeBulletAt(float x, float y, float targetRadius,
                     const void *targetId, BulletSkill *skill);

#endif
