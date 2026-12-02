# Background music

Place your background music file here and name it `background.ogg`.
The game loads `resources/background.ogg` at startup, streams it at 35% volume,
and loops it automatically. OGG is a good choice for background music; Raylib
also supports other formats such as MP3 and WAV if you update the path in
`StarShooterGame.c` to match the filename.

Music is optional. If the file is missing or cannot be loaded, the game runs
without background music.
