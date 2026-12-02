# Background music

Place your background music file here and name it `background.ogg`.
The game loads `resources/background.ogg` at startup, streams it at 35% volume,
and loops it automatically. OGG is a good choice for background music; Raylib
also supports other formats such as MP3 and WAV if you update the path in
`StarShooterGame.c` to match the filename.

Music is optional. If the file is missing or cannot be loaded, the game runs
without background music.

## Background image

Place an image named `background.png` in this folder. It is drawn behind both
the start/settings menus and gameplay, stretched to fit the current window.
Change `BACKGROUND_IMAGE_PATH` in `StarShooterGame.c` to use a different file.
Change `GAMEPLAY_BACKGROUND_ALPHA` there to make the gameplay background
brighter (255) or dimmer (lower values). The menu uses full brightness.

## Bullet sound effect

Place a short sound effect in this folder named `bullet.wav`. The game plays it
once whenever a player bullet is fired. The sound is optional; if it is missing
or cannot be loaded, gameplay continues silently.
