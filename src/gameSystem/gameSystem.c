#include "gameSystem.h"

#include "../enemyManager/enemyManager.h"

#include <raylib.h>
#include <math.h>
#include <stdio.h>

#define STARTING_LIVES 3
#define STARTING_ENEMIES 5
#define PLAYER_HIT_COOLDOWN 1.0f
#define LEVEL_CLEAR_PAUSE 2.0f

static void configureLevel(GameState *game) {
    int difficulty = (int)game->mode;
    game->enemiesToSpawn = STARTING_ENEMIES + difficulty * 2
                        + (game->level - 1) * 2;
    game->enemiesMinimum = game->enemiesToSpawn > 3
        ? game->enemiesToSpawn - 2 : game->enemiesToSpawn;
    game->enemiesSpawned = 0;
    game->spawnTimer = 0.0f;
    game->killsAtLevelStart = game->enemiesKilled;
    game->scoreThreshold = game->score + 75 + (game->level - 1) * 25;
    game->bossActive = false;

    game->spawnInterval = 1.6f - difficulty * 0.22f
                        - (game->level - 1) * 0.015f
                        - game->bossesDefeated * 0.04f;
    if (game->spawnInterval < 0.3f) game->spawnInterval = 0.3f;
}

static bool isBossLevel(int level, GameMode mode) {
    if (level == GAME_MAX_LEVEL) return true;
    if (mode != MODE_NIGHTMARE) return level % 5 == 0;

    switch (level) {
        case 5: case 10: case 14: case 18:
        case 21: case 24: case 27: case 30:
        case 33: case 36: case 39: case 41:
        case 43: case 45: case 47: case 49:
            return true;
        default:
            return false;
    }
}

void gameSystemInit(GameState *game) {
    *game = (GameState){0};
    game->phase = GAME_MENU;
    game->mode = MODE_NORMAL;
    game->selectedSkill = SKILL_HOMING;
    gameSystemLoadStorage(game);
}

void gameSystemStartRun(GameState *game) {
    int savedHighScore = game->highScore;
    int savedCoins = game->storedCoins;
    GameMode savedMode = game->mode;
    bool savedControls = game->useArrowKeys;
    BulletSkill savedSkill = game->selectedSkill;
    int savedSkillLevels[3];
    for (int i = 0; i < 3; i++) savedSkillLevels[i] = game->skillLevels[i];

    *game = (GameState){0};
    game->highScore = savedHighScore;
    game->storedCoins = savedCoins;
    game->mode = savedMode;
    game->useArrowKeys = savedControls;
    game->selectedSkill = savedSkill;
    for (int i = 0; i < 3; i++) game->skillLevels[i] = savedSkillLevels[i];
    game->phase = GAME_PLAYING;
    game->level = 1;
    game->lives = STARTING_LIVES;
    game->maxLives = STARTING_LIVES;
    configureLevel(game);
}

void gameSystemUpdate(GameState *game, float deltaTime,
                      int screenWidth, int screenHeight,
                      float playerX, float playerY, float playerRadius) {
    if (game->phase != GAME_PLAYING && game->phase != GAME_LEVEL_CLEAR) return;

    int coinsBeforeDrops = game->coins;
    updateDrops(deltaTime, screenHeight, playerX, playerY, playerRadius,
                &game->coins, &game->lives, &game->maxLives,
                &game->rapidFireTimer, &game->spreadShotTimer,
                &game->piercingTimer, &game->shieldTimer);
    if (game->coins > coinsBeforeDrops) {
        game->storedCoins += game->coins - coinsBeforeDrops;
        gameSystemSaveStorage(game);
    }

    if (game->phase == GAME_LEVEL_CLEAR) {
        game->levelClearTimer -= deltaTime;

        if (game->levelClearTimer <= 0.0f) {
            if (game->level >= GAME_MAX_LEVEL) {
                game->phase = GAME_COMPLETE;
            } else {
                game->level++;
                game->phase = GAME_PLAYING;
                configureLevel(game);
            }
        }
        return;
    }

    if (game->hitEffectTimer > 0.0f) {
        game->hitEffectTimer -= deltaTime;
        if (game->hitEffectTimer < 0.0f) game->hitEffectTimer = 0.0f;
    }
    if (game->skillActiveTimer > 0.0f) game->skillActiveTimer -= deltaTime;
    if (game->skillCooldownTimer > 0.0f) game->skillCooldownTimer -= deltaTime;
    if (game->rapidFireTimer > 0.0f) game->rapidFireTimer -= deltaTime;
    if (game->spreadShotTimer > 0.0f) game->spreadShotTimer -= deltaTime;
    if (game->piercingTimer > 0.0f) game->piercingTimer -= deltaTime;
    if (game->shieldTimer > 0.0f) game->shieldTimer -= deltaTime;

    if (game->damageCooldown > 0.0f) {
        game->damageCooldown -= deltaTime;
    }

    game->spawnTimer += deltaTime;
    bool needMinimumEnemies = game->enemiesSpawned < game->enemiesMinimum;
    bool needScoreEnemies = game->score < game->scoreThreshold;
    if (!game->bossActive && game->enemiesSpawned < game->enemiesToSpawn &&
        (needMinimumEnemies || needScoreEnemies) &&
        game->spawnTimer >= game->spawnInterval) {
        spawnRandomEnemy(screenWidth, screenHeight, game->mode,
                         game->bossesDefeated);
        game->enemiesSpawned++;
        game->spawnTimer -= game->spawnInterval;
    }

    bool playerWasHit = updateEnemies(
        deltaTime, screenWidth, screenHeight,
        playerX, playerY, playerRadius,
        &game->score, &game->enemiesKilled, &game->bossesDefeated,
        game->level, game->mode
    );

    if (playerWasHit && game->damageCooldown <= 0.0f) {
        if (game->shieldTimer > 0.0f) {
            game->shieldTimer = 0.0f;
            game->damageCooldown = PLAYER_HIT_COOLDOWN;
            game->hitEffectTimer = 0.25f;
        } else {
            game->lives--;
            game->damageCooldown = PLAYER_HIT_COOLDOWN;
            game->hitEffectTimer = 0.35f;
        }

        if (game->lives <= 0) {
            game->lives = 0;
            game->phase = GAME_OVER;
        }
    }

    if (game->score > game->highScore) {
        game->highScore = game->score;
    }

    if (game->phase != GAME_PLAYING) return;

    bool scoreReached = game->score >= game->scoreThreshold;
    bool waveReady = !game->bossActive && scoreReached;
    if (waveReady && isBossLevel(game->level, game->mode)) {
        spawnBoss(game->level, game->mode, game->bossesDefeated,
                  screenWidth, screenHeight);
        game->bossActive = getActiveBossCount() > 0;
        return;
    }

    bool bossDefeated = game->bossActive && getActiveBossCount() == 0;
    if (bossDefeated) game->bossActive = false;
    bool ordinaryLevelCleared = waveReady &&
                                !isBossLevel(game->level, game->mode);
    if (ordinaryLevelCleared ||
        (waveReady && game->level == GAME_MAX_LEVEL) ||
        (bossDefeated && game->score >= game->scoreThreshold)) {
        game->phase = GAME_LEVEL_CLEAR;
        game->levelClearTimer = LEVEL_CLEAR_PAUSE;
        game->score += game->level * 100;
        game->coins += game->level * 2;
        game->storedCoins += game->level * 2;
        gameSystemSaveStorage(game);

        if (game->score > game->highScore) {
            game->highScore = game->score;
        }
    }
}

static void drawCenteredText(const char *text, int y, int fontSize, Color color) {
    int x = (GetScreenWidth() - MeasureText(text, fontSize)) / 2;
    DrawText(text, x, y, fontSize, color);
}

void gameSystemDrawHUD(const GameState *game) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    float scale = fmaxf(0.65f, fminf((float)screenWidth / 1280.0f,
                                    (float)screenHeight / 720.0f));
    int fontSize = (int)(20.0f * scale);
    int rowHeight = (int)(25.0f * scale);
    int padding = (int)(12.0f * scale);
    int iconRadius = (int)(6.0f * scale);
    int leftWidth = (int)(screenWidth * 0.40f);
    int rightWidth = (int)(screenWidth * 0.40f);
    int panelHeight = rowHeight * 4 + padding * 2;
    int leftX = padding;
    int rightX = screenWidth - rightWidth - padding + 580;
    int panelY = (screenHeight - panelHeight) / 2 + 430;

    int textX = leftX + padding + iconRadius * 3;
    int y = panelY + padding;
    DrawPoly((Vector2){(float)(leftX + padding + iconRadius),
        (float)(y + fontSize / 2)}, 5, (float)iconRadius, -90.0f, SKYBLUE);
    DrawText(TextFormat("Level  %d / %d", game->level, GAME_MAX_LEVEL),
        textX, y, fontSize, WHITE);
    y += rowHeight;
    int heartX = leftX + padding + iconRadius;
    DrawCircle(heartX - iconRadius / 2, y + fontSize / 2, (float)(iconRadius / 2 + 1), RED);
    DrawCircle(heartX + iconRadius / 2, y + fontSize / 2, (float)(iconRadius / 2 + 1), RED);
    DrawTriangle((Vector2){(float)(heartX - iconRadius), (float)(y + fontSize / 2)},
        (Vector2){(float)(heartX + iconRadius), (float)(y + fontSize / 2)},
        (Vector2){(float)heartX, (float)(y + fontSize)}, RED);
    DrawText(TextFormat("Lives  %d", game->lives), textX, y, fontSize, WHITE);

    const char *rightLabels[] = {
        TextFormat("Score  %d", game->score),
        TextFormat("Kills  %d", game->enemiesKilled),
        TextFormat("Coins  %d", game->coins),
        TextFormat("Best  %d", game->highScore)
    };
    Color iconColors[] = {SKYBLUE, ORANGE, GOLD, YELLOW};
    for (int i = 0; i < 4; i++) {
        int rowY = panelY + padding + i * rowHeight;
        int iconX = rightX + padding + iconRadius;
        DrawCircle((float)iconX, (float)(rowY + fontSize / 2),
                   (float)iconRadius, iconColors[i]);
        if (i == 1) {
            DrawCircleLines(iconX, rowY + fontSize / 2, (float)iconRadius, WHITE);
            DrawLine(iconX - iconRadius, rowY + fontSize / 2,
                     iconX + iconRadius, rowY + fontSize / 2, WHITE);
        } else if (i == 2) {
            DrawCircle((float)iconX, (float)(rowY + fontSize / 2),
                       (float)(iconRadius / 2), (Color){5, 10, 28, 255});
        }
        DrawText(rightLabels[i], iconX + iconRadius + padding / 2,
                 rowY, fontSize, i == 2 ? GOLD : WHITE);
    }

    int centerY = GetScreenHeight() / 2;
    if (game->phase == GAME_PLAYING) {
        drawCenteredText(game->bossActive ? "BOSS BATTLE" :
                         TextFormat("Next level score: %d", game->scoreThreshold),
                         20, 20, game->bossActive ? ORANGE : WHITE);
        const char *skillName = game->selectedSkill == SKILL_HOMING ? "HOMING" :
                                game->selectedSkill == SKILL_STATIC ? "STATIC" : "RICOCHET";
        drawCenteredText(game->skillActiveTimer > 0.0f
            ? TextFormat("SHIFT: %s active %.1fs", skillName, game->skillActiveTimer)
            : game->skillCooldownTimer > 0.0f
                ? TextFormat("SHIFT: %s cooldown %.1fs", skillName, game->skillCooldownTimer)
                : TextFormat("SHIFT: %s ready", skillName),
            48, 18, game->skillActiveTimer > 0.0f ? SKYBLUE : LIGHTGRAY);
        const char *powerupStatus =
            game->rapidFireTimer > 0.0f ? TextFormat("RAPID FIRE %.1fs", game->rapidFireTimer) :
            game->spreadShotTimer > 0.0f ? TextFormat("SPREAD SHOT %.1fs", game->spreadShotTimer) :
            game->piercingTimer > 0.0f ? TextFormat("PIERCING %.1fs", game->piercingTimer) :
            game->shieldTimer > 0.0f ? TextFormat("SHIELD %.1fs", game->shieldTimer) : NULL;
        if (powerupStatus != NULL) drawCenteredText(powerupStatus, 74, 16, GOLD);
    }
    if (game->phase == GAME_LEVEL_CLEAR) {
        drawCenteredText("LEVEL CLEAR!", centerY - (int)(20 * scale),
                         (int)(36 * scale), GREEN);
        drawCenteredText(TextFormat("Level reward: %d coins", game->level * 2),
                         centerY + (int)(28 * scale), (int)(22 * scale), GOLD);
    } else if (game->phase == GAME_OVER) {
        drawCenteredText("GAME OVER", centerY - (int)(30 * scale),
                         (int)(40 * scale), RED);
        drawCenteredText("Press R to play again", centerY + (int)(20 * scale),
                         (int)(24 * scale), WHITE);
    } else if (game->phase == GAME_COMPLETE) {
        drawCenteredText("YOU COMPLETED ALL 50 LEVELS!",
                         centerY - (int)(30 * scale), (int)(34 * scale), GOLD);
        drawCenteredText("Press R to play again", centerY + (int)(20 * scale),
                         (int)(24 * scale), WHITE);
    }
}

void gameSystemLoadStorage(GameState *game) {
    FILE *file = fopen("./starsave/star_defender_save.txt", "r");
    int coins = 0;
    if (file != NULL) {
        (void)fscanf(file, "%d %d %d %d", &coins,
                     &game->skillLevels[0], &game->skillLevels[1],
                     &game->skillLevels[2]);
        if (coins > 0) game->storedCoins = coins;
        for (int i = 0; i < 3; i++) {
            if (game->skillLevels[i] < 0) game->skillLevels[i] = 0;
            if (game->skillLevels[i] > 3) game->skillLevels[i] = 3;
        }
        fclose(file);
    }
}

void gameSystemSaveStorage(const GameState *game) {
    FILE *file = fopen("./starsave/star_defender_save.txt", "w");
    if (file != NULL) {
        fprintf(file, "%d %d %d %d\n", game->storedCoins,
                game->skillLevels[0], game->skillLevels[1],
                game->skillLevels[2]);
        fclose(file);
    }
}

void gameSystemDrawMenu(const GameState *game) {
    static const char *modeNames[] = {"Easy(for cry-babies)", "Normal", "Hard", "Nightmare(u sure?)"};
    float width = (float)GetScreenWidth();
    float height = (float)GetScreenHeight();
    float scale = fminf(width / 1280.0f, height / 720.0f);
    int titleSize = (int)(48.0f * scale);
    int bodySize = (int)(24.0f * scale);
    int hintSize = (int)(19.0f * scale);
    int gap = (int)(55.0f * scale);
    int centerY = (int)(height * 0.5f);
    float panelWidth = fminf(width * 0.76f, 900.0f);
    float panelHeight = fminf(height * 0.78f, 620.0f);
    Rectangle menuPanel = {
        (width - panelWidth) * 0.5f,
        (height - panelHeight) * 0.5f,
        panelWidth,
        panelHeight
    };
    const char *lines[8];
    Color colors[8] = {WHITE, LIGHTGRAY, LIGHTGRAY, SKYBLUE,
                       GOLD, GOLD, GRAY, GRAY};
    int count = 0;

    DrawRectangleRounded(menuPanel, 0.08f, 12, (Color){4, 8, 24, 215});
    DrawRectangleLinesEx(menuPanel, 2.0f, (Color){85, 175, 255, 150});
    drawCenteredText("STAR DEFENDER", centerY - gap * 3, titleSize, SKYBLUE);
    if (game->phase == GAME_PAUSED) {
        lines[count++] = "PAUSED";
        lines[count++] = "Escape: Resume";
        lines[count++] = "H: Home menu   S: Settings";
        lines[count++] = "R: Restart   Q: Quit";
    } else if (game->phase == GAME_SETTINGS) {
        lines[count++] = "SETTINGS";
        lines[count++] = TextFormat("Movement: %s", game->useArrowKeys ? "Arrow keys" : "W A S D");
        lines[count++] = TextFormat("Difficulty: %s", modeNames[game->mode]);
        lines[count++] = "Left/Right: controls   Tab: difficulty";
        lines[count++] = "Enter or Escape: back";
    } else {
        static const char *skillNames[] = {"HOMING", "STATIC", "RICOCHET"};
        int skillIndex = (int)game->selectedSkill - (int)SKILL_HOMING;
        if (skillIndex < 0 || skillIndex > 2) skillIndex = 0;
        int skillLevel = game->skillLevels[skillIndex];
        lines[count++] = "ENTER: START";
        lines[count++] = "S: Settings";
        lines[count++] = TextFormat("Difficulty: %s (Left/Right)", modeNames[game->mode]);
        lines[count++] = TextFormat("Skill: %s Lv.%d (Tab to select)", skillNames[skillIndex], skillLevel);
        lines[count++] = skillLevel < 3
            ? TextFormat("U: Upgrade skill (%d coins)", 50 * (skillLevel + 1))
            : "Skill fully upgraded";
        lines[count++] = TextFormat("Stored coins: %d", game->storedCoins);
        lines[count++] = "Shift: use skill in game   Q: Quit";
    }

    int lineHeight = (int)(height * 0.052f);
    int firstY = centerY - ((count - 1) * lineHeight) / 2;
    for (int i = 0; i < count; i++) {
        int fontSize = i == 0 ? bodySize + (int)(4.0f * scale) :
                       (i >= count - 2 ? hintSize : bodySize);
        drawCenteredText(lines[i], firstY + i * lineHeight, fontSize, colors[i]);
    }
}
