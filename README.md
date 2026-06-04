# PixelVerse Defender — Neon Arcade Edition
## A retro space-shooter written in C/C++ with SDL2

### Controls
| Key | Action |
|-----|--------|
| A / ← | Move Left |
| D / → | Move Right |
| SPACE / W / ↑ | Shoot |
| ENTER | Start / Retry |
| ESC | Quit |

### Power-Ups (collect falling diamonds)
- **CYAN [SH]** — Force Shield (blocks 1 hit)
- **YELLOW [RF]** — Rapid Fire (faster shooting + speed)
- **PINK [3X]** — Triple Shot (3 bullets at once)

### Scoring
| Enemy | Points |
|-------|--------|
| Green Crab (row 1) | 10 × wave |
| Purple Squid (row 2) | 20 × wave |
| Pink Boss (row 3) | 30 × wave |
| UFO Bonus | 100–300 random |
| Power-up collect | +50 |

### Build Instructions (Linux)
```bash
sudo apt-get install libsdl2-dev libsdl2-ttf-dev
g++ -O2 -o pixel_defender game.cpp $(sdl2-config --cflags --libs) -lSDL2_ttf -lm
./pixel_defender
```

### Build Instructions (Windows with MinGW)
```bash
g++ -O2 -o pixel_defender.exe game.cpp -I SDL2/include -L SDL2/lib -lSDL2 -lSDL2_ttf -lm
```

### Features
- Pixel-art sprite rendering (no image files needed)
- Neon cyberpunk colour palette
- Animated grid background + scrolling star field
- Screen flash on explosions and hits
- Particle explosion system
- Bunker cover system with damage cracks
- Progressive wave difficulty
- UFO bonus enemy
- Power-up system (shield / rapid fire / triple shot)
- Invincibility frames after getting hit
- High-score tracking per session
- 60 FPS with delta-time movement
