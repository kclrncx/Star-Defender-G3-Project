cmake_minimum_required(VERSION 3.16)

project(StarShooter C)

set(CMAKE_C_STANDARD 11)

add_subdirectory("C:/raylib/raylib" raylib)

add_executable(StarShooter StarShooterGame.c ./src/enemyManager/enemyBehavior.c ./src/bulletManager/bulletManager.c)

target_link_libraries(StarShooter raylib)

add_subdirectory(src)