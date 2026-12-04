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
