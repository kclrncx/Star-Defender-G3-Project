#include <raylib.h>
#include <raymath.h>
#include <math.h>

#include "src/bulletManager/bulletManager.h"
#include "src/enemyManager/enemyManager.h"
#include "src/gameSystem/gameSystem.h"

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define TARGET_FPS 60
#define PLAYER_SPEED 340.0f
#define PLAYER_FIRE_INTERVAL 0.22f
#define HIT_EFFECT_DURATION 0.35f
#define BACKGROUND_IMAGE_PATH "resources/stellar.png"
#define PLAYER_IMAGE_PATH "resources/sprites/player.png"
#define GAMEPLAY_BACKGROUND_ALPHA 150

static void drawBackgroundImage(Texture2D image, bool loaded,
                                int screenWidth, int screenHeight,
                                bool gameplayView) {
    if (!loaded) return;

    Rectangle source = {0, 0, (float)image.width, (float)image.height};
    Rectangle destination = {0, 0, (float)screenWidth, (float)screenHeight};
    Color tint = gameplayView
        ? (Color){255, 255, 255, GAMEPLAY_BACKGROUND_ALPHA}
        : WHITE;
    DrawTexturePro(image, source, destination, (Vector2){0, 0}, 0.0f, tint);
}

static void drawAnimatedStars(int screenWidth, int screenHeight) {
    float time = (float)GetTime();
    for (int i = 0; i < 100; i++) {
        float x = (float)((i * 137 + 41) % 1000) / 1000.0f * screenWidth;
        float startY = (float)((i * 263 + 17) % 1000) / 1000.0f * screenHeight;
        float speed = 12.0f + (float)(i % 5) * 9.0f;
        float y = fmodf(startY + time * speed, (float)screenHeight);
        float twinkle = 0.55f + 0.45f * sinf(time * (1.0f + (float)(i % 4)) + i);
        unsigned char alpha = (unsigned char)(100.0f + twinkle * 155.0f);
        float radius = (i % 13 == 0) ? 2.0f : 1.0f;
        DrawCircleV((Vector2){x, y}, radius, (Color){190, 220, 255, alpha});

        if (i % 31 == 0) {
            DrawLineEx((Vector2){x, y}, (Vector2){x - 5.0f, y - 9.0f},
                       1.0f, (Color){190, 220, 255, (unsigned char)(alpha / 2)});
        }
    }
}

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

static void drawPlayerImage(Texture2D image, float x, float y, float radius) {
    float size = radius * 3.6f;
    Rectangle source = {0, 0, (float)image.width, (float)image.height};
    Rectangle destination = {x - size * 0.5f, y - size * 0.5f, size, size};
    DrawTexturePro(image, source, destination, (Vector2){0, 0}, 0.0f, WHITE);
}

static void drawPlayerHitEffect(float x, float y, float radius, float timer) {
    if (timer <= 0.0f) return;

    float progress = 1.0f - timer / HIT_EFFECT_DURATION;
    float ringRadius = radius * (1.3f + progress * 1.8f);
    unsigned char alpha = (unsigned char)(255.0f * (1.0f - progress));
    Color flash = (Color){255, 90, 70, alpha};
    DrawCircleLines((int)x, (int)y, ringRadius, flash);

    for (int i = 0; i < 8; i++) {
        float angle = (float)i * (PI / 4.0f);
        float inner = ringRadius * 0.7f;
        float outer = ringRadius + radius * 0.55f;
        Vector2 start = {x + cosf(angle) * inner, y + sinf(angle) * inner};
        Vector2 end = {x + cosf(angle) * outer, y + sinf(angle) * outer};
        DrawLineEx(start, end, 2.0f, flash);
    }
}

static void drawPlayerShield(float x, float y, float radius, float timer) {
    if (timer <= 0.0f) return;
    DrawCircleLines((int)x, (int)y, radius * 1.8f,
                    (Color){80, 210, 255, 190});
    DrawCircleLines((int)x, (int)y, radius * 2.0f,
                    (Color){80, 210, 255, 90});
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Star Defender");
    // Escape is handled by the game for pause and resume, not by Raylib to close the window.
    SetExitKey(KEY_NULL);
    SetWindowMinSize(320, 240);
    SetTargetFPS(TARGET_FPS);

    Texture2D playerImage = {0};
    bool hasPlayerImage = FileExists(PLAYER_IMAGE_PATH);
    if (hasPlayerImage) {
        playerImage = LoadTexture(PLAYER_IMAGE_PATH);
        hasPlayerImage = playerImage.id != 0;
    }
    loadEnemyImages();

    Texture2D backgroundImage = {0};
    bool hasBackgroundImage = false;
    const char *appBackgroundPath = TextFormat("%s%s",
        GetApplicationDirectory(), BACKGROUND_IMAGE_PATH);
    const char *backgroundPath = FileExists(appBackgroundPath)
        ? appBackgroundPath
        : BACKGROUND_IMAGE_PATH;
    if (FileExists(backgroundPath)) {
        backgroundImage = LoadTexture(backgroundPath);
        hasBackgroundImage = backgroundImage.id != 0;
    }

    InitAudioDevice();
    Music backgroundMusic = {0};
    bool hasBackgroundMusic = false;
    if (FileExists("resources/background.mp3")) {
        backgroundMusic = LoadMusicStream("resources/background.mp3");
        hasBackgroundMusic = IsMusicValid(backgroundMusic);
        if (hasBackgroundMusic) {
            backgroundMusic.looping = true;
            SetMusicVolume(backgroundMusic, 0.75f);
            PlayMusicStream(backgroundMusic);
        }
    }
    Sound bulletSfx = {0};
    bool hasBulletSfx = false;
    if (FileExists("resources/laser-shot.mp3")) {
        bulletSfx = LoadSound("resources/laser-shot.mp3");
        hasBulletSfx = IsSoundValid(bulletSfx);
        if (hasBulletSfx) SetSoundVolume(bulletSfx, 0.30f);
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
            if (IsKeyPressed(KEY_TAB)) {
                int nextSkill = (int)game.selectedSkill - (int)SKILL_HOMING + 1;
                game.selectedSkill = (BulletSkill)(SKILL_HOMING + nextSkill % 3);
            }
            if (IsKeyPressed(KEY_U)) {
                int skillIndex = (int)game.selectedSkill - (int)SKILL_HOMING;
                int skillLevel = game.skillLevels[skillIndex];
                int upgradeCost = 50 * (skillLevel + 1);
                if (skillLevel < 3 && game.storedCoins >= upgradeCost) {
                    game.storedCoins -= upgradeCost;
                    game.skillLevels[skillIndex]++;
                    gameSystemSaveStorage(&game);
                }
            }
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
            bool skillKeyPressed = IsKeyPressed(KEY_LEFT_SHIFT) ||
                                   IsKeyPressed(KEY_RIGHT_SHIFT);
            int skillIndex = (int)game.selectedSkill - (int)SKILL_HOMING;
            int skillLevel = game.skillLevels[skillIndex];
            float skillDuration = 5.0f + skillLevel;
            float skillCooldown = fmaxf(2.0f, 5.0f - skillLevel * 0.5f);
            if (skillKeyPressed && game.skillActiveTimer <= 0.0f &&
                game.skillCooldownTimer <= 0.0f) {
                game.skillActiveTimer = skillDuration;
                game.skillCooldownTimer = skillDuration + skillCooldown;
            }

            bool firing = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z) ||
                          IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            if (firing) {
                shootTimer += deltaTime;
                float fireInterval = game.rapidFireTimer > 0.0f
                    ? PLAYER_FIRE_INTERVAL * 0.55f : PLAYER_FIRE_INTERVAL;
                if (shootTimer >= fireInterval) {
                    BulletSkill activeSkill = game.skillActiveTimer > 0.0f
                        ? game.selectedSkill : SKILL_NONE;
                    bool piercing = game.piercingTimer > 0.0f;
                    if (game.spreadShotTimer > 0.0f) {
                        fireSpreadShot(playerX, playerY, playerRadius,
                                       activeSkill, skillLevel, piercing);
                    } else {
                        fireBullet(playerX, playerY, playerRadius,
                                   activeSkill, skillLevel, piercing);
                    }
                    if (hasBulletSfx) PlaySound(bulletSfx);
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
            bool gameplayView = game.phase != GAME_MENU &&
                                game.phase != GAME_SETTINGS;
            drawBackgroundImage(backgroundImage, hasBackgroundImage,
                                screenWidth, screenHeight, gameplayView);
            drawAnimatedStars(screenWidth, screenHeight);
            drawBullets();
            drawEnemies();
            drawCoins();
            if (game.phase == GAME_PAUSED) {
                DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 180});
                gameSystemDrawMenu(&game);
            } else if (game.phase != GAME_MENU && game.phase != GAME_SETTINGS) {
            bool playerVisible = game.damageCooldown <= 0.0f ||
                                 ((int)(GetTime() * 12) % 2 == 0);
            if (playerVisible) {
                if (hasPlayerImage) drawPlayerImage(playerImage, playerX, playerY, playerRadius);
                else drawPlayer(playerX, playerY, playerRadius, true);
            }
            drawPlayerShield(playerX, playerY, playerRadius, game.shieldTimer);
            drawPlayerHitEffect(playerX, playerY, playerRadius,
                                game.hitEffectTimer);
            gameSystemDrawHUD(&game);
            } else {
                gameSystemDrawMenu(&game);
            }
        EndDrawing();
    }

    freeEnemies();
    freeBullets();
    unloadEnemyImages();
    if (hasPlayerImage) UnloadTexture(playerImage);
    if (hasBackgroundImage) UnloadTexture(backgroundImage);
    if (hasBulletSfx) UnloadSound(bulletSfx);
    if (hasBackgroundMusic) UnloadMusicStream(backgroundMusic);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
