
cmake_minimum_required(VERSION 3.16)

project(EnemyDemo C)

set(CMAKE_C_STANDARD 11)

add_subdirectory("C:/raylib/raylib" raylib)

add_executable(EnemyDemo
    main_demo.c
    enemy.c
)

target_include_directories(EnemyDemo PRIVATE
    "C:/raylib/raylib/src"
)

target_link_libraries(EnemyDemo raylib)
