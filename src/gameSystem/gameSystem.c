#include "gameSystem.h"

#include "../enemyManager/enemyManager.h"

#include <raylib.h>

#define STARTING_LIVES 3
#define STARTING_ENEMIES 5
#define EXTRA_ENEMIES_PER_LEVEL 2
#define STARTING_SPAWN_INTERVAL 1.5f
#define MIN_SPAWN_INTERVAL 0.55f
#define SPAWN_INTERVAL_REDUCTION 0.02f
#define PLAYER_HIT_COOLDOWN 1.0f
#define LEVEL_CLEAR_PAUSE 2.0f

static void configureLevel(GameState *game) {
    game->enemiesToSpawn = STARTING_ENEMIES
                        + (game->level - 1) * EXTRA_ENEMIES_PER_LEVEL;
    game->enemiesSpawned = 0;
    game->spawnTimer = 0.0f;

    game->spawnInterval = STARTING_SPAWN_INTERVAL
                        - (game->level - 1) * SPAWN_INTERVAL_REDUCTION;
    if (game->spawnInterval < MIN_SPAWN_INTERVAL) {
        game->spawnInterval = MIN_SPAWN_INTERVAL;
    }
}

void gameSystemInit(GameState *game) {
    *game = (GameState){0};
    gameSystemStartRun(game);
}

void gameSystemStartRun(GameState *game) {
    int savedHighScore = game->highScore;

    *game = (GameState){0};
    game->highScore = savedHighScore;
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

    bool playerWasHit = updateEnemies(
        deltaTime, screenWidth, screenHeight,
        playerX, playerY, playerRadius,
        &game->score, &game->enemiesKilled, &game->coins
    );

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
