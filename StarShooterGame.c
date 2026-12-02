#include <raylib.h>
#include <raymath.h>

#include "src/bulletManager/bulletManager.h"
#include "src/enemyManager/enemyManager.h"
#include "src/gameSystem/gameSystem.h"

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define TARGET_FPS 60
#define PLAYER_SPEED 340.0f
#define PLAYER_FIRE_INTERVAL 0.22f

static void drawPlayer(float x, float y, float radius, bool visible) {
    if (!visible) return;

    Vector2 nose = {x, y - radius * 1.8f};
    Vector2 leftWing = {x - radius * 1.5f, y + radius};
    Vector2 rightWing = {x + radius * 1.5f, y + radius};
    DrawTriangle(nose, leftWing, rightWing, (Color){50, 170, 255, 255});
    DrawTriangle((Vector2){x, y - radius * 1.3f},
                 (Vector2){x - radius * 0.65f, y + radius * 0.8f},
                 (Vector2){x + radius * 0.65f, y + radius * 0.8f},
                 (Color){190, 235, 255, 255});
    DrawTriangle((Vector2){x - radius * 0.45f, y + radius * 0.8f},
                 (Vector2){x + radius * 0.45f, y + radius * 0.8f},
                 (Vector2){x, y + radius * 1.7f}, ORANGE);
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Star Defender");
    // Escape is handled by the game for pause and resume, not by Raylib to close the window.
    SetExitKey(KEY_NULL);
    SetWindowMinSize(320, 240);
    SetTargetFPS(TARGET_FPS);

    InitAudioDevice();
    Music backgroundMusic = {0};
    bool hasBackgroundMusic = false;
    if (FileExists("resources/background.mp3")) {
        backgroundMusic = LoadMusicStream("resources/background.mp3");
        hasBackgroundMusic = IsMusicValid(backgroundMusic);
        if (hasBackgroundMusic) {
            backgroundMusic.looping = true;
            SetMusicVolume(backgroundMusic, 0.55f);
            PlayMusicStream(backgroundMusic);
        }
    }

    GameState game = {0};
    gameSystemInit(&game);

    float playerX = WINDOW_WIDTH / 2.0f;
    float playerY = WINDOW_HEIGHT - 30.0f;
    float shootTimer = 0.0f;
    int previousWidth = WINDOW_WIDTH;
    int previousHeight = WINDOW_HEIGHT;

    while (!WindowShouldClose()) {
        if (hasBackgroundMusic) UpdateMusicStream(backgroundMusic);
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

        if (game.phase == GAME_PLAYING && IsKeyPressed(KEY_ESCAPE)) {
            game.phase = GAME_PAUSED;
        } else if (game.phase == GAME_PAUSED) {
            if (IsKeyPressed(KEY_ESCAPE)) game.phase = GAME_PLAYING;
            if (IsKeyPressed(KEY_Q)) break;
            if (IsKeyPressed(KEY_H)) {
                freeEnemies();
                freeBullets();
                game.phase = GAME_MENU;
            }
            if (IsKeyPressed(KEY_S)) {
                game.settingsReturnPhase = GAME_PAUSED;
                game.phase = GAME_SETTINGS;
            }
            if (IsKeyPressed(KEY_R)) {
                freeEnemies();
                freeBullets();
                gameSystemStartRun(&game);
                playerX = screenWidth / 2.0f;
                playerY = screenHeight - 2.0f * playerRadius;
                shootTimer = PLAYER_FIRE_INTERVAL;
            }
        }

        if (game.phase == GAME_MENU) {
            if (IsKeyPressed(KEY_Q)) break;
            if (IsKeyPressed(KEY_S)) game.phase = GAME_SETTINGS;
            if (IsKeyPressed(KEY_LEFT)) game.mode = (GameMode)((game.mode + 3) % 4);
            if (IsKeyPressed(KEY_RIGHT)) game.mode = (GameMode)((game.mode + 1) % 4);
            if (IsKeyPressed(KEY_ENTER)) {
                freeEnemies();
                freeBullets();
                gameSystemStartRun(&game);
                playerX = screenWidth / 2.0f;
                playerY = screenHeight - 2.0f * playerRadius;
                shootTimer = PLAYER_FIRE_INTERVAL;
            }
        } else if (game.phase == GAME_SETTINGS) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) {
                game.phase = game.settingsReturnPhase == GAME_PAUSED
                    ? GAME_PAUSED : GAME_MENU;
            }
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) {
                game.useArrowKeys = !game.useArrowKeys;
            }
            if (IsKeyPressed(KEY_TAB)) {
                game.mode = (GameMode)((game.mode + 1) % 4);
            }
        }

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
            bool firing = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z) ||
                          IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            if (firing) {
                shootTimer += deltaTime;
                if (shootTimer >= PLAYER_FIRE_INTERVAL) {
                    fireBullet(playerX, playerY, playerRadius);
                    shootTimer = 0.0f;
                }
            } else {
                shootTimer = PLAYER_FIRE_INTERVAL;
            }
            updateBullets(deltaTime);

            float playerSpeed = PLAYER_SPEED *
                                ((float)screenHeight / WINDOW_HEIGHT);
            bool left = game.useArrowKeys ? IsKeyDown(KEY_LEFT) : IsKeyDown(KEY_A);
            bool right = game.useArrowKeys ? IsKeyDown(KEY_RIGHT) : IsKeyDown(KEY_D);
            bool up = game.useArrowKeys ? IsKeyDown(KEY_UP) : IsKeyDown(KEY_W);
            bool down = game.useArrowKeys ? IsKeyDown(KEY_DOWN) : IsKeyDown(KEY_S);
            float moveX = (float)right - (float)left;
            float moveY = (float)down - (float)up;
            Vector2 movement = Vector2Normalize((Vector2){moveX, moveY});
            playerX += movement.x * playerSpeed * deltaTime;
            playerY += movement.y * playerSpeed * deltaTime;

            playerX = Clamp(playerX, playerRadius,
                            screenWidth - playerRadius);
            playerY = Clamp(playerY, playerRadius * 1.8f,
                            screenHeight - playerRadius * 1.7f);

        }

        // Also update the level-clear countdown while gameplay is paused.
        gameSystemUpdate(&game, deltaTime, screenWidth, screenHeight,
                         playerX, playerY, playerRadius);

        BeginDrawing();
            ClearBackground(BLACK);
            drawBullets();
            drawEnemies();
            drawCoins();
            if (game.phase == GAME_PAUSED) {
                DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 180});
                gameSystemDrawMenu(&game);
            } else if (game.phase != GAME_MENU && game.phase != GAME_SETTINGS) {
            drawPlayer(playerX, playerY, playerRadius,
                       game.damageCooldown <= 0.0f ||
                       ((int)(GetTime() * 12) % 2 == 0));
            gameSystemDrawHUD(&game);
            } else {
                gameSystemDrawMenu(&game);
            }
        EndDrawing();
    }

    freeEnemies();
    freeBullets();
    if (hasBackgroundMusic) UnloadMusicStream(backgroundMusic);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
