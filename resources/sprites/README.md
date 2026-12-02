# Sprite images

Place optional PNG artwork in this folder using these exact filenames:

| Image | Used for |
| --- | --- |
| `player.png` | Player spaceship |
| `enemy-basic.png` | Basic enemy |
| `enemy-fast.png` | Fast enemy |
| `enemy-zigzag.png` | Zigzag enemy |
| `boss-scout.png` | Scout boss |
| `boss-brute.png` | Brute boss |
| `boss-warden.png` | Warden boss |
| `boss-final.png` | Final boss |
| `coin.png` | Coin drop |
| `heart.png` | Healing heart |
| `heart-upgrade.png` | Maximum health upgrade |
| `powerup-rapid.png` | Rapid-fire power-up |
| `powerup-spread.png` | Spread-shot power-up |
| `powerup-piercing.png` | Piercing power-up |
| `powerup-shield.png` | Shield power-up |

Use transparent PNGs for the cleanest result. Player artwork should face upward.
Images are resized by the game to fit each object. If an image is missing, the
game draws its existing simple shape instead. CMake copies this folder beside
the built game automatically.
