#include "gameSystem.h"

#include "../enemyManager/enemyManager.h"

#include <raylib.h>
#include <math.h>
#include <stdio.h>

#define STARTING_LIVES 3
#define STARTING_ENEMIES 5
#define EXTRA_ENEMIES_PER_LEVEL 2
#define STARTING_SPAWN_INTERVAL 1.5f
#define MIN_SPAWN_INTERVAL 0.55f
#define SPAWN_INTERVAL_REDUCTION 0.02f
#define PLAYER_HIT_COOLDOWN 1.0f
#define LEVEL_CLEAR_PAUSE 2.0f

static void configureLevel(GameState *game) {
    int modeStep = (int)game->mode - (int)MODE_NORMAL;
    game->enemiesToSpawn = STARTING_ENEMIES + modeStep * 2
                        + (game->level - 1) * EXTRA_ENEMIES_PER_LEVEL;
    game->enemiesSpawned = 0;
    game->spawnTimer = 0.0f;

    game->spawnInterval = STARTING_SPAWN_INTERVAL - modeStep * 0.2f
                        - (game->level - 1) * SPAWN_INTERVAL_REDUCTION;
    if (game->spawnInterval < MIN_SPAWN_INTERVAL) {
        game->spawnInterval = MIN_SPAWN_INTERVAL;
    }
}

void gameSystemInit(GameState *game) {
    *game = (GameState){0};
    game->phase = GAME_MENU;
    game->mode = MODE_NORMAL;
    gameSystemLoadStorage(game);
}

void gameSystemStartRun(GameState *game) {
    int savedHighScore = game->highScore;
    int savedCoins = game->storedCoins;
    GameMode savedMode = game->mode;
    bool savedControls = game->useArrowKeys;

    *game = (GameState){0};
    game->highScore = savedHighScore;
    game->storedCoins = savedCoins;
    game->mode = savedMode;
    game->useArrowKeys = savedControls;
    game->phase = GAME_PLAYING;
    game->level = 1;
    game->lives = STARTING_LIVES;
    configureLevel(game);
}

void gameSystemUpdate(GameState *game, float deltaTime,
                      int screenWidth, int screenHeight,
                      float playerX, float playerY, float playerRadius) {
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

    if (game->phase != GAME_PLAYING) return;

    if (game->damageCooldown > 0.0f) {
        game->damageCooldown -= deltaTime;
    }

    game->spawnTimer += deltaTime;
    if (game->enemiesSpawned < game->enemiesToSpawn &&
        game->spawnTimer >= game->spawnInterval) {
        spawnRandomEnemy(screenWidth, screenHeight);
        game->enemiesSpawned++;
        game->spawnTimer -= game->spawnInterval;
    }

    int coinsBeforeUpdate = game->coins;
    bool playerWasHit = updateEnemies(
        deltaTime, screenWidth, screenHeight,
        playerX, playerY, playerRadius,
        &game->score, &game->enemiesKilled, &game->coins
    );
    if (game->coins > coinsBeforeUpdate) {
        game->storedCoins += game->coins - coinsBeforeUpdate;
        gameSystemSaveStorage(game);
    }

    if (playerWasHit && game->damageCooldown <= 0.0f) {
        game->lives--;
        game->damageCooldown = PLAYER_HIT_COOLDOWN;

        if (game->lives <= 0) {
            game->lives = 0;
            game->phase = GAME_OVER;
        }
    }

    if (game->score > game->highScore) {
        game->highScore = game->score;
    }

    if (game->phase != GAME_PLAYING) return;

    bool allEnemiesSpawned = game->enemiesSpawned >= game->enemiesToSpawn;
    bool noEnemiesLeft = getActiveEnemyCount() == 0;
    if (allEnemiesSpawned && noEnemiesLeft) {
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

void gameSystemDrawHUD(const GameState *game) {
    DrawText(TextFormat("Level: %d / %d", game->level, GAME_MAX_LEVEL),
             20, 20, 22, WHITE);
    DrawText(TextFormat("Lives: %d", game->lives), 20, 48, 22, WHITE);
    DrawText(TextFormat("Score: %d", game->score), 20, 76, 22, WHITE);
    DrawText(TextFormat("Kills: %d", game->enemiesKilled), 20, 104, 22, WHITE);
    DrawText(TextFormat("Coins: %d", game->coins), 20, 132, 22, GOLD);
    DrawText(TextFormat("Best: %d", game->highScore), 20, 160, 22, YELLOW);

    if (game->phase == GAME_LEVEL_CLEAR) {
        DrawText("LEVEL CLEAR!", 500, 300, 36, GREEN);
        DrawText(TextFormat("Level reward: %d coins", game->level * 2),
                 500, 345, 22, GOLD);
    } else if (game->phase == GAME_OVER) {
        DrawText("GAME OVER", 500, 300, 40, RED);
        DrawText("Press R to play again", 500, 350, 24, WHITE);
    } else if (game->phase == GAME_COMPLETE) {
        DrawText("YOU COMPLETED ALL 50 LEVELS!", 370, 300, 34, GOLD);
        DrawText("Press R to play again", 500, 350, 24, WHITE);
    }
}

void gameSystemLoadStorage(GameState *game) {
    FILE *file = fopen("star_defender_save.txt", "r");
    int coins = 0;
    if (file != NULL) {
        if (fscanf(file, "%d", &coins) == 1 && coins > 0) {
            game->storedCoins = coins;
        }
        fclose(file);
    }
}

void gameSystemSaveStorage(const GameState *game) {
    FILE *file = fopen("star_defender_save.txt", "w");
    if (file != NULL) { fprintf(file, "%d\n", game->storedCoins); fclose(file); }
}

static void drawCenteredText(const char *text, int y, int fontSize, Color color) {
    int x = (GetScreenWidth() - MeasureText(text, fontSize)) / 2;
    DrawText(text, x, y, fontSize, color);
}

void gameSystemDrawMenu(const GameState *game) {
    static const char *modeNames[] = {"Easy", "Normal", "Hard", "Nightmare"};
    float width = (float)GetScreenWidth();
    float height = (float)GetScreenHeight();
    float scale = fminf(width / 1280.0f, height / 720.0f);
    int titleSize = (int)(48.0f * scale);
    int bodySize = (int)(24.0f * scale);
    int hintSize = (int)(19.0f * scale);
    int gap = (int)(48.0f * scale);
    int centerY = (int)(height * 0.5f);
    const char *lines[6];
    Color colors[6] = {WHITE, LIGHTGRAY, LIGHTGRAY, GOLD, GRAY, GRAY};
    int count = 0;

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
        lines[count++] = "ENTER: START";
        lines[count++] = "S: Settings";
        lines[count++] = TextFormat("Difficulty: %s (Left/Right)", modeNames[game->mode]);
        lines[count++] = TextFormat("Stored coins: %d", game->storedCoins);
        lines[count++] = "Q: Quit";
    }

    int lineHeight = (int)(height * 0.052f);
    int firstY = centerY - ((count - 1) * lineHeight) / 2;
    for (int i = 0; i < count; i++) {
        int fontSize = i == 0 ? bodySize + (int)(4.0f * scale) :
                       (i >= count - 2 ? hintSize : bodySize);
        drawCenteredText(lines[i], firstY + i * lineHeight, fontSize, colors[i]);
    }
}
