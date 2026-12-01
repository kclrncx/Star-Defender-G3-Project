#include <raylib.h>
#include <raymath.h>

#include "src/bulletManager/bulletManager.h"
#include "src/enemyManager/enemyManager.h"
#include "src/gameSystem/gameSystem.h"

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define TARGET_FPS 60
#define PLAYER_SPEED 300.0f

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Star Defender");
    SetWindowMinSize(320, 240);
    SetTargetFPS(TARGET_FPS);

    GameState game = {0};
    gameSystemInit(&game);

    float playerX = WINDOW_WIDTH / 2.0f;
    float playerY = WINDOW_HEIGHT - 30.0f;
    float shootTimer = 0.0f;
    const float shootInterval = 0.25f;
    int previousWidth = WINDOW_WIDTH;
    int previousHeight = WINDOW_HEIGHT;

    while (!WindowShouldClose()) {
        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();
        float deltaTime = GetFrameTime();

        // Preserve the player's relative position when the window is resized.
        playerX *= (float)screenWidth / previousWidth;
        playerY *= (float)screenHeight / previousHeight;
        previousWidth = screenWidth;
        previousHeight = screenHeight;

        float playerRadius = Clamp(
            (float)screenHeight / WINDOW_HEIGHT * 15.0f,
            10.0f,
            24.0f
        );

        bool canRestart = game.phase == GAME_OVER ||
                          game.phase == GAME_COMPLETE;
        if (canRestart && IsKeyPressed(KEY_R)) {
            freeEnemies();
            freeBullets();
            gameSystemStartRun(&game);
            playerX = screenWidth / 2.0f;
            playerY = screenHeight - 2.0f * playerRadius;
            shootTimer = 0.0f;
        }

        if (game.phase == GAME_PLAYING) {
            autoFire(&shootTimer, shootInterval, deltaTime,
                     playerX, playerY, playerRadius);
            updateBullets(deltaTime);

            float playerSpeed = PLAYER_SPEED *
                                ((float)screenHeight / WINDOW_HEIGHT);
            if (IsKeyDown(KEY_W)) playerY -= playerSpeed * deltaTime;
            if (IsKeyDown(KEY_S)) playerY += playerSpeed * deltaTime;
            if (IsKeyDown(KEY_A)) playerX -= playerSpeed * deltaTime;
            if (IsKeyDown(KEY_D)) playerX += playerSpeed * deltaTime;

            playerX = Clamp(playerX, playerRadius,
                            screenWidth - playerRadius);
            playerY = Clamp(playerY, playerRadius,
                            screenHeight - playerRadius);

        }

        // Also update the level-clear countdown while gameplay is paused.
        gameSystemUpdate(&game, deltaTime, screenWidth, screenHeight,
                         playerX, playerY, playerRadius);

        BeginDrawing();
            ClearBackground(BLACK);
            drawBullets();
            drawEnemies();
            drawCoins();
            DrawCircle((int)playerX, (int)playerY,
                       (int)playerRadius, WHITE);
            gameSystemDrawHUD(&game);
        EndDrawing();
    }

    freeEnemies();
    freeBullets();
    CloseWindow();
    return 0;
}
