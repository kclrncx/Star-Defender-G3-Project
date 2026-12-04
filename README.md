# Star-Defender - G3-Project
A space shooter game made entirely by C. It uses 'Linked List' data structure to handle some of the games' elements.

|No.|Name|
|-----|-----|
|1|Booc, Clarence M.|
|2|Coyoca, Jaztine C.|
|3|Catempohan, Aivel C.|
|4|Domael, Athea R.|
|5|Gallares, Chrislyn T.|
|6|Jagdon, Kent Andrei|

|Field|Details|
|-----|-----|
|Course Code|CC 214|
|Course Title|Data Structure and Algorithm|
|Section/Lab Group|BSIT 2B/Group 3|
|Department/Program|Bachelor of Science in Information Technology|
|Institution|Cebu Technological University - Daanbantayan|
|Presented to|Prof. Kenneth Roi R. Novabos|
|Submission Date|12/08/2026|

## What the system is:
Star Defender is a single-player space-shooter game made in C using raylib. It demonstrates singly linked lists for dynamically created player bullets, enemies, and enemy projectiles. Other short-lived items, such as drops, use a fixed-size array.

## What it does:
Players move a ship and shoot different enemies and bosses. The game includes menus, difficulty settings, levels up to 50, lives, score, coins, power-ups, and three selectable bullet skills. Players can collect coins and upgrade skills; coins and skill upgrades are saved between runs. The implementation is organized into a main application and separate bullet, enemy, and game-system modules.

## How it was built:
The project followed a step-by-step development approach: requirement analysis, system design, development, testing, deployment, and maintenance. Each features was coded as its own function so the group could build and test it separetly.

## Current state and next steps:
The project currently has a graphical raylib interface, multiple enemy types and bosses, level progression, and saved coins and skill upgrades. The high score is kept only while the game is open.

## The problem:
A space shooter frequently creates and removes objects as bullets are fired, enemies appear or are defeated, and enemy projectiles move across the screen. The number of active objects changes during play, so the program needs a way to keep track of them and remove them safely. A fixed-size array requires a chosen capacity and careful removal logic; a linked list can grow as nodes are added, though each node also uses extra memory for its link.

## The proposed solution:
Star Defender is a single-player game written in C with raylib. It uses singly linked lists for player bullets, enemies, and enemy projectiles, allocating nodes when objects are created and unlinking and freeing them when they are removed. Temporary drops use a fixed-size array instead. The game also includes menus, difficulty settings, enemy types and bosses, levels, lives, score, coins, and power-ups.

## Why this approach:
C gives the program direct control over pointers and dynamic memory allocation. Linked lists let the game add and remove active bullets and enemies without shifting array elements, which demonstrates node creation, insertion, traversal, and deletion. Lists do require extra memory per node and must be traversed to find items. Raylib provides the game window, graphics, input, and audio support.

### Objectives of the project:
1. Build a working space shooter game in C that uses linked list to managed game elements.
2. Apply linked list operations(node creation, insertion, traversal and deletion), in real game features such as shooting and enemy generation.
3. Provide complete gameplay: score tracking, level scaling, a three-lives system, and wind and lose endings with rewards.
4. Practice team work by dividing the system into features that each member that develop and test.

# Technical Tools
|Category|Tool used|Purpose/reason for choosing it|
|-----|-----|-----|
|Programming Language|C|Used for the game logic, structs, pointers, and dynamic memory management. C11 is the standard set in the project's CMake configuration.
|Graphics, input, and audio|raylib; **_raymath_**|raylib provides the window, drawing, keyboard/mouse input, textures, sound, and music. **_raymath_** supplies vector and math helpers|
|Build system|Cmake|Configures the Star Defender executable and copies the runtime resources into the build directory|
|Data structures|Singly linked lists and fixed size arrays|Linked lists manage player bullets, enemies, and enemy projectiles. A fixed-size array stores drops; other game data uses structs and ordinary arrays.|
|Data storage|Memory and a text save file|Active gameplay objects and run state are held in memory. The game saves stored coins and skill upgrades in starsave/star_defender_save.txt; the high score is not saved between launches.|
|C standard libraries|**_stdlib.h_**, **_stdio.h_**, **_math.h_**, **_stdbool.h_**|Used for allocation, file operations, math functions, and Boolean values. Include only headers actually used in your final code.|
|Version control|Git and Github|How the group shared and tracked the code|
|IDE/editor|Vim, Visual Studio and Code::Blocks|Group members used different editors. Vim was chosen for its speed and responsiveness; Visual Studio and Code::Blocks were also used for editing, building, or debugging the program.|
|Testing|Manual test cases|Each feature was play-tested on its own, then the whole game flow was tested from start to ending.|

# Features in Detail with Code and Algorithm

<details>
  <summary>4.1 Start a Game Run(Click to show)</summary>

  >## 4.1 Start a Game Run
**Description:** When a new run starts, the game initializes its gameplay state at level 1 with three lives. It resets run-specific values while retaining settings and progress intended to carry between runs, such as difficulty, control preference, purchased skill levels, and stored coins

**Data structure used:** The **_GameState_** struct stores the level, lives, score, difficulty, settings, skill levels, and progression data. The three skill levels are stored in a fixed-size array. This initialization function does not manipulate the bullet or enemy linked lists; the main application clears those before starting a new run.

### Algorithm:
1. Save values that should carry over between runs.
2. Reset the game-state structure.
3. Restore the saved values.
4. Set the phase to playing, the level to 1, and lives to the starting amount.
5. Configure the first level's enemy quota, score target, and spawn interval.

<details>
  <summary>Code(Click to show)</summary>
  
```C
void gameSystemStartRun(GameState *game) {
    int savedHighScore = game->highScore;
    int savedCoins = game->storedCoins;
    GameMode savedMode = game->mode;
    bool savedControls = game->useArrowKeys;
    BulletSkill savedSkill = game->selectedSkill;
    int savedSkillLevels[3];

    for (int i = 0; i < 3; i++) {
        savedSkillLevels[i] = game->skillLevels[i];
    }

    *game = (GameState){0};

    game->highScore = savedHighScore;
    game->storedCoins = savedCoins;
    game->mode = savedMode;
    game->useArrowKeys = savedControls;
    game->selectedSkill = savedSkill;

    for (int i = 0; i < 3; i++) {
        game->skillLevels[i] = savedSkillLevels[i];
    }

    game->phase = GAME_PLAYING;
    game->level = 1;
    game->lives = STARTING_LIVES;
    game->maxLives = STARTING_LIVES;

    configureLevel(game);
}
```
</details>

### Time Complexity: 0(1). The function copies a fixed three skill levels and initializes a fixed set of fields, regardless of how many enemies or bullets exist.
___
</details>
<details>

  <summary>4.2 Player Bullet Creation(Click to show)</summary>

  >## 4.2 Player Bullet Creation
**Description:** The player fires while holding Space, Z, or the left mouse button. A normal shot creates one bullet; when the spread-shot power-up is active, the game creates three bullets. An active bullet skill can change how bullets behave, such as homing toward enemies, chaining its effect, or redirecting after a hit.

**Data structure used:** Bullets are stored in a singly linked list. Each Bullet node stores its position, velocity, skill information, remaining hits, and a pointer to the next bullet. A new bullet is inserted at the front of the list, so the program does not need to search for the end.

### Algorithm:
1. Check whether the player is firing.
2. Read the selected skill and any active power-up.
3. Set the bullet's starting position and velocity. A spread shot makes three bullets with different horizontal velocities.
4. Allocates a **_Bullet_** node. If allocation fails, skip the bullet.
5. Store the bullet's position, velocity, skill, and remaining hit count.
6. Link the new node to the current bullet, then make it the new list head.

<details>
  <summary>Code(Click to show)</summary>

  ```C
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

    if (skill == SKILL_STATIC) {
        bullet->hitsRemaining = 2 + skillLevel;
    }
    if (skill == SKILL_RICOCHET) {
        bullet->hitsRemaining = 3 + skillLevel;
    }

    bullet->next = bullets;
    bullets = bullet;
}
```
</details>

### Time complexity: Adding one bullet is (0)1 because the node is inserted directly at the list head. Updating, drawing, or searching all active bullets requires traversing the list, which is 0(B) for **_B_** for bullets; homing can also search the enemy list for a target.
___

</details>
<details>
  
  <summary>4.3 Bullet Movement and off-Screen Removal(Click to show)</summary>

>## 4.3 Bullet Movement and Off-Screen Removal
**Description:** Each active bullet moves according to its velocity and the time since the previous frame. Homing bullets, and ricochet bullets after hitting a target, can adjust their direction toward another enemy. Bullets that leave the window are removed.

**Data structure used:** The bullets are stored in a singly linked list. A pointer-to-pointer named **_link_** refers to either the head pointer or a node’s **_next_** field. This allows the function to unlink a bullet from either position without a separate case for removing the first node.

### Algorithm:
1. Start at the bullet-list head.
2. Check whether the bullet's skill requires steering toward an enemy.
3. Move the bullet using its velocity and the frame's elapsed time.
4. Check whether the bullet has moved outside the window.
5. If it has, unlink the node and free its memory; otherwise, advance to the nenxt node.
6. Repeat until the list ends.

<details>
  <summary>Code(Click to show)</summary>
  
  ```C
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
            bullet->y < -10.0f ||
            bullet->y > GetScreenHeight() + 10.0f;

        if (outsideWindow) {
            *link = bullet->next;
            free(bullet);
        } else {
            link = &bullet->next;
        }
    }
}
  ```
</details>

## Time complexity: Ordinary movement and off-screen removal take O(B) for B bullets. Homing or ricochet steering can make the worst case O(B × E), where E is the number of enemies, because each steered bullet searches for an enemy.
___

</details>
