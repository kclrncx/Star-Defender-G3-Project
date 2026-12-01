add_executable(EnemyDemo
    main_demo.c
    enemy.c
)

target_include_directories(EnemyDemo PRIVATE
    "C:/raylib/raylib/src"
)

target_link_libraries(EnemyDemo raylib)
