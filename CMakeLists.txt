cmake_minimum_required(VERSION 3.16)

project(StarShooter C)

set(CMAKE_C_STANDARD 11)

find_package(raylib REQUIRED)

add_executable(StarShooter
    StarShooterGame.c
    src/enemyManager/enemyBehavior.c
    src/bulletManager/bulletManager.c
    src/gameSystem/gameSystem.c
)

target_link_libraries(StarShooter raylib)

# Refresh runtime assets on every build, including image-only changes.
add_custom_target(copy_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/resources"
            "${CMAKE_BINARY_DIR}/resources"
)
