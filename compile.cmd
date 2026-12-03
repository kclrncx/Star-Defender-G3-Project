@echo off

gcc StarShooterGame.c ^
    src/bulletManager/bulletManager.c ^
    src/enemyManager/enemyBehavior.c ^
    src/gameSystem/gameSystem.c ^
    -o StarShooter.exe ^
    -Iinclude ^
    -Llib ^
    -lraylib ^
    -lopengl32 ^
    -lgdi32 ^
    -lwinmm ^
    -Wl,--defsym,stat64i32=_stat64i32

if %errorlevel% equ 0 (
    echo.
    echo Build successful! Running StarShooter...
    StarShooter.exe
) else (
    echo.
    echo Build failed!
)

pause
