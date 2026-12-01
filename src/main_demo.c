
#include <raylib.h>
#include <stdio.h>
#include "enemy.h"

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Enemy Linked List Demo");
    SetTargetFPS(60);

    EnemyList enemies;
    enemyListInit(&enemies);

    float spawnTimer = 0.0f;
    int score = 0;

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        spawnTimer += deltaTime;

        if (spawnTimer >= 1.5f) {
            spawnEnemy(&enemies, SCREEN_WIDTH);
            spawnTimer = 0.0f;
        }

        updateEnemies(&enemies, deltaTime, SCREEN_WIDTH, SCREEN_HEIGHT);

              if (IsKeyPressed(KEY_SPACE) && enemies.head != NULL) {
            int points = hitEnemy(
                &enemies,
                enemies.head->x,
                enemies.head->y
            );

            score += points;
        }

        BeginDrawing();
        ClearBackground(BLACK);

        drawEnemies(&enemies);

        DrawText("ENEMY LINKED LIST DEMO", 20, 20, 25, WHITE);
        DrawText(TextFormat("Active Enemies: %d", enemies.count),
                 20, 60, 20, GREEN);
        DrawText(TextFormat("Score: %d", score),
                 20, 90, 20, YELLOW);
        DrawText("Press SPACE to test enemy collision",
                 20, 130, 18, LIGHTGRAY);

        EndDrawing();
    }

    freeEnemies(&enemies);
    CloseWindow();

    return 0;
}
