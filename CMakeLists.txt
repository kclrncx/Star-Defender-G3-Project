

cmake_minimum_required(VERSION 3.16)

project(StarShooter C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Create executable
add_executable(StarShooter
    StarShooterGame.c
    src/enemyManager/enemyBehavior.c
    src/bulletManager/bulletManager.c
    src/gameSystem/gameSystem.c
)

# Include raylib headers
target_include_directories(StarShooter PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
)

# Link raylib library directory
target_link_directories(StarShooter PRIVATE
    "${CMAKE_SOURCE_DIR}/lib"
)

# Link libraries
target_link_libraries(StarShooter PRIVATE
    raylib
    winmm
    gdi32
    opengl32
)

# MinGW linker compatibility
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_link_options(StarShooter PRIVATE
        "-Wl,--defsym,stat64i32=_stat64i32"
    )
endif()

# Refresh runtime assets on every build
add_custom_target(copy_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/resources"
            "${CMAKE_BINARY_DIR}/resources"
)
