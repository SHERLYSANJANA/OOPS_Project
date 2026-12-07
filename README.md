<<<<<<< HEAD
# PATH QUEST


A top-down, tile-based dungeon game written in **C++17** on top of a small custom 2D grid engine (Sokol + OpenGL). Collect every coin, dodge the enemies, and reach the exit.

Built as an **Object-Oriented Programming (OOPS) project**: the whole game is organised around an abstract `Entity` base class, inheritance, and polymorphism.

<!-- TODO: add a screenshot or GIF here, e.g. ![Gameplay](docs/screenshot.png) -->

---

## 🎮 Gameplay

Collect **all** the yellow coins on a level to unlock the exit, then walk onto it to advance. Touching an enemy costs a life. Lose all lives and it's game over; clear both levels and you win.

### Controls

| Key | Action |
|-----|--------|
| `W` `A` `S` `D` | Move up / left / down / right |
| `R` | Restart the game |

### What's on the map

| Colour | Object | Behaviour |
|--------|--------|-----------|
| 🟩 Green | **Player** | Moves one tile at a time; blinks for 1.5 s of invulnerability after being hit |
| 🟦 Blue | **Wall** | Blocks movement |
| 🟨 Yellow | **Coin** | +10 score. All coins must be collected to unlock the exit |
| 🟪 Pink | **Potion** | +1 life |
| 🟥 Red | **Random enemy** | Wanders in random directions |
| 🟧 Orange | **Chaser enemy** | Walks toward the player |
| ⬜ Grey → 🟩 Green | **Exit** | Grey while locked, green once all coins are collected |

**HUD** (drawn on the top wall): red squares on the left are your lives, yellow squares on the right are the coins still to collect. Score and events are printed to the console.

---

## 🛠️ Build & Run

The project currently builds on **Windows** (it links `opengl32` and `gdi32`).

**Requirements:** [CMake](https://cmake.org/) ≥ 3.15 and [MinGW-w64](https://www.mingw-w64.org/) (a C++17 compiler).

```powershell
# 1. Clone
git clone https://github.com/SHERLYSANJANA/OOPS_Project.git
cd OOPS_Project

# 2. Configure
cmake -S . -B build -G "MinGW Makefiles"

# 3. Compile
cmake --build build

# 4. Play
.\build\My2DGame.exe
```

> Added a new `.cpp` file? Re-run step 2 so CMake picks it up.

---

## 📁 Project Structure

```
OOPS_Project/
├── CMakeLists.txt
├── main.cpp                  # Entry point (hands control to the engine)
├── README.md
├── sokol/                    # Sokol single-file libraries (window, graphics)
│
├── engine/                   # Reusable 2D engine – the game never touches OpenGL
│   ├── core/
│   │   ├── Application.h/.cpp    # App lifecycle: init → frame → cleanup
│   │   ├── Input.h/.cpp          # Keyboard & mouse state
│   │   └── sokol_implement.cpp
│   ├── graphics/
│   │   ├── Renderer.h/.cpp       # Draws coloured / textured tiles
│   │   └── Texture.h/.cpp        # BMP texture loader
│   └── physics/
│       └── Collider.h/.cpp       # (reserved, currently empty)
│
└── game/                     # Everything specific to Coin Dungeon
    ├── Gridmanager.h/.cpp        # Grid: which tiles are blocked
    ├── entity.h/.cpp             # Entity base class + coloured / textured variants
    ├── entities.h/.cpp           # Wall, Player, Enemies, Items, Exit
    └── game.h/.cpp               # Game rules, levels, collisions, game state
```

The engine knows nothing about the game's classes. It only calls `Game::init()`, `Game::update(dt)` and `Game::render(renderer)`.

---

## 🧱 Architecture

### Class hierarchy

```mermaid
classDiagram
    class Entity {
        <<abstract>>
        -TileType type
        -int x, y
        -bool alive
        +render(tileSize, Renderer&)*
        +update(dt, Game&)
        +onCollision(Entity&, Game&)
        +SetPos(x, y, Grid&)
        +blocksMovement() bool
        +kill()
    }
    class colored_entity
    class textured_entity
    class Wall
    class Player {
        -moveTimer
        -invulnerable
        +update(dt, Game&)
    }
    class Enemy {
        <<abstract>>
        #stepInterval
        +update(dt, Game&)
        +onCollision(Entity&, Game&)
        +takeStep(Game&)*
    }
    class RandomEnemy
    class ChaserEnemy
    class Item {
        <<abstract>>
    }
    class Coin
    class Potion
    class Exit

    Entity <|-- colored_entity
    Entity <|-- textured_entity
    colored_entity <|-- Wall
    colored_entity <|-- Player
    colored_entity <|-- Enemy
    colored_entity <|-- Item
    colored_entity <|-- Exit
    Enemy <|-- RandomEnemy
    Enemy <|-- ChaserEnemy
    Item <|-- Coin
    Item <|-- Potion
```

### Ownership

```mermaid
flowchart TD
    A[Application] --> R[Renderer]
    A --> G[Game]
    G --> B[Grid]
    G --> E["vector of unique_ptr&lt;Entity&gt;"]
    E --> P[Player]
    E --> EN[Enemies]
    E --> IT[Items / Exit / Walls]
```

`Game` owns the `Grid` and every entity. Entities never own each other: when an enemy needs the player, it asks `game.getPlayer()`.

### One frame

1. `Application` calls `Game::update(dt)`.
2. `Game` loops over all entities and calls each one's own `update()` (the player reads input, enemies run their AI).
3. Movement goes through `Game::tryMove()`, which checks walls, lets colliding entities react via `onCollision()`, and triggers pickups on walkable tiles.
4. After the loop: newly spawned entities are added, dead ones (collected coins) are removed, and level changes are processed.
5. `Application` calls `Game::render()`, and every entity draws itself.

### Collision rules

| Mover → target | Result |
|----------------|--------|
| Anyone → wall / out of bounds | Blocked |
| Player ↔ enemy (either one moves) | Player loses a life, respawns at the start, gets 1.5 s immunity |
| Player → coin / potion | Pickup effect, item removed |
| Player → exit | Next level, only if no coins remain |

Only *blocking* things (walls, player, enemies) are stored in the grid. Coins, potions and the exit are walkable and are found by a lookup, so the player can stand on them.

---

## 🧠 OOP Concepts Used

| Concept | Where |
|---------|-------|
| **Abstraction** | `Entity`, `Enemy` and `Item` are abstract (pure virtual `render()` / `takeStep()`) |
| **Inheritance** | `Entity → colored_entity → Player / Wall / Enemy / Item / Exit`, and `Enemy → RandomEnemy / ChaserEnemy` |
| **Polymorphism** | `Game` calls `entity->update()` and `onCollision()` on a list of base-class pointers; each subclass behaves differently. `Enemy::update()` calls the virtual `takeStep()` |
| **Encapsulation** | Position, type and alive-state are private in `Entity`; `Grid` hides its tile array behind `isBlocked()` / `setTile()` |
| **Composition** | `Game` owns a `Grid` and the entity list; `textured_entity` owns its `texture` |
| **RAII / smart pointers** | `std::unique_ptr<Entity>` ownership; `~Entity()` automatically frees its grid tile |
| **Templates** | `Game::spawn<T>(args...)` creates any entity type |
| **Method overriding** | `render`, `update`, `onCollision` overridden throughout |

---

## 🗺️ Editing Levels

Levels are text maps at the top of `game/game.cpp`. Each must be **40 columns × 22 rows**.

| Char | Meaning |
|------|---------|
| `#` | Wall |
| `P` | Player start |
| `C` | Coin |
| `H` | Potion (+1 life) |
| `X` | Exit |
| `R` | Random enemy |
| `E` | Chaser enemy |
| `.` | Empty floor |

To add a level, add another `{ ... }` block of 22 strings to `LEVELS`. The game picks it up automatically.

## ➕ Adding a New Enemy

1. Declare the class in `game/entities.h`:
   ```cpp
   class SleepyEnemy : public Enemy {
   public:
       SleepyEnemy(int x, int y, Grid& board);
       void takeStep(Game& game) override;
   };
   ```
2. Implement `takeStep()` in `game/entities.cpp`. Use `game.tryMove(*this, dx, dy)` to move.
3. Give it a map character in `Game::loadLevel()`:
   ```cpp
   case 'S': spawn<SleepyEnemy>(x, y); break;
   ```

Nothing else changes: the update loop, collision handling, and rendering already work for any `Entity`.

---

## ⚠️ Known Limitations

- Windows-only build (CMake links Windows OpenGL libraries).
- Entities are coloured squares; `textured_entity` exists but no sprites are used yet.
- There is no on-screen text, so score and messages go to the console.
- `engine/physics/Collider` is an empty placeholder.

## 🚀 Possible Next Steps

Sprites and animations · sound · a title/pause screen · smarter chaser pathfinding (BFS) · more levels · a level editor using the mouse input already in the engine.

---

## 🙏 Credits

- Windowing, graphics and input via [**Sokol**](https://github.com/floooh/sokol) by Andre Weissflog.
- Team: 1.Sherly Sanjana.A, 2.Varsh Tiwari, 3.Pratik H.  

## 📄 License

None


Game Look:


<img width="1597" height="897" alt="image" src="https://github.com/user-attachments/assets/c01a6a96-f645-45c7-bb67-7e9c749d48a3" />
=======
# PATH QUEST


A top-down, tile-based dungeon game written in **C++17** on top of a small custom 2D grid engine (Sokol + OpenGL). Collect every coin, dodge the enemies, and reach the exit.

Built as an **Object-Oriented Programming (OOPS) project**: the whole game is organised around an abstract `Entity` base class, inheritance, and polymorphism.

<!-- TODO: add a screenshot or GIF here, e.g. ![Gameplay](docs/screenshot.png) -->

---

## 🎮 Gameplay

Collect **all** the yellow coins on a level to unlock the exit, then walk onto it to advance. Touching an enemy costs a life. Lose all lives and it's game over; clear both levels and you win.

### Controls

| Key | Action |
|-----|--------|
| `W` `A` `S` `D` | Move up / left / down / right |
| `R` | Restart the game |

### What's on the map

| Colour | Object | Behaviour |
|--------|--------|-----------|
| 🟩 Green | **Player** | Moves one tile at a time; blinks for 1.5 s of invulnerability after being hit |
| 🟦 Blue | **Wall** | Blocks movement |
| 🟨 Yellow | **Coin** | +10 score. All coins must be collected to unlock the exit |
| 🟪 Pink | **Potion** | +1 life |
| 🟥 Red | **Random enemy** | Wanders in random directions |
| 🟧 Orange | **Chaser enemy** | Walks toward the player |
| ⬜ Grey → 🟩 Green | **Exit** | Grey while locked, green once all coins are collected |

**HUD** (drawn on the top wall): red squares on the left are your lives, yellow squares on the right are the coins still to collect. Score and events are printed to the console.

---

## 🛠️ Build & Run

The project currently builds on **Windows** (it links `opengl32` and `gdi32`).

**Requirements:** [CMake](https://cmake.org/) ≥ 3.15 and [MinGW-w64](https://www.mingw-w64.org/) (a C++17 compiler).

```powershell
# 1. Clone
git clone https://github.com/SHERLYSANJANA/OOPS_Project.git
cd OOPS_Project

# 2. Configure
cmake -S . -B build -G "MinGW Makefiles"

# 3. Compile
cmake --build build

# 4. Play
.\build\My2DGame.exe
```

> Added a new `.cpp` file? Re-run step 2 so CMake picks it up.

---

## 📁 Project Structure

```
OOPS_Project/
├── CMakeLists.txt
├── main.cpp                  # Entry point (hands control to the engine)
├── README.md
├── sokol/                    # Sokol single-file libraries (window, graphics)
│
├── engine/                   # Reusable 2D engine – the game never touches OpenGL
│   ├── core/
│   │   ├── Application.h/.cpp    # App lifecycle: init → frame → cleanup
│   │   ├── Input.h/.cpp          # Keyboard & mouse state
│   │   └── sokol_implement.cpp
│   ├── graphics/
│   │   ├── Renderer.h/.cpp       # Draws coloured / textured tiles
│   │   └── Texture.h/.cpp        # BMP texture loader
│   └── physics/
│       └── Collider.h/.cpp       # (reserved, currently empty)
│
└── game/                     # Everything specific to Coin Dungeon
    ├── Gridmanager.h/.cpp        # Grid: which tiles are blocked
    ├── entity.h/.cpp             # Entity base class + coloured / textured variants
    ├── entities.h/.cpp           # Wall, Player, Enemies, Items, Exit
    └── game.h/.cpp               # Game rules, levels, collisions, game state
```

The engine knows nothing about the game's classes. It only calls `Game::init()`, `Game::update(dt)` and `Game::render(renderer)`.

---

## 🧱 Architecture

### Class hierarchy

```mermaid
classDiagram
    class Entity {
        <<abstract>>
        -TileType type
        -int x, y
        -bool alive
        +render(tileSize, Renderer&)*
        +update(dt, Game&)
        +onCollision(Entity&, Game&)
        +SetPos(x, y, Grid&)
        +blocksMovement() bool
        +kill()
    }
    class colored_entity
    class textured_entity
    class Wall
    class Player {
        -moveTimer
        -invulnerable
        +update(dt, Game&)
    }
    class Enemy {
        <<abstract>>
        #stepInterval
        +update(dt, Game&)
        +onCollision(Entity&, Game&)
        +takeStep(Game&)*
    }
    class RandomEnemy
    class ChaserEnemy
    class Item {
        <<abstract>>
    }
    class Coin
    class Potion
    class Exit

    Entity <|-- colored_entity
    Entity <|-- textured_entity
    colored_entity <|-- Wall
    colored_entity <|-- Player
    colored_entity <|-- Enemy
    colored_entity <|-- Item
    colored_entity <|-- Exit
    Enemy <|-- RandomEnemy
    Enemy <|-- ChaserEnemy
    Item <|-- Coin
    Item <|-- Potion
```

### Ownership

```mermaid
flowchart TD
    A[Application] --> R[Renderer]
    A --> G[Game]
    G --> B[Grid]
    G --> E["vector of unique_ptr&lt;Entity&gt;"]
    E --> P[Player]
    E --> EN[Enemies]
    E --> IT[Items / Exit / Walls]
```

`Game` owns the `Grid` and every entity. Entities never own each other: when an enemy needs the player, it asks `game.getPlayer()`.

### One frame

1. `Application` calls `Game::update(dt)`.
2. `Game` loops over all entities and calls each one's own `update()` (the player reads input, enemies run their AI).
3. Movement goes through `Game::tryMove()`, which checks walls, lets colliding entities react via `onCollision()`, and triggers pickups on walkable tiles.
4. After the loop: newly spawned entities are added, dead ones (collected coins) are removed, and level changes are processed.
5. `Application` calls `Game::render()`, and every entity draws itself.

### Collision rules

| Mover → target | Result |
|----------------|--------|
| Anyone → wall / out of bounds | Blocked |
| Player ↔ enemy (either one moves) | Player loses a life, respawns at the start, gets 1.5 s immunity |
| Player → coin / potion | Pickup effect, item removed |
| Player → exit | Next level, only if no coins remain |

Only *blocking* things (walls, player, enemies) are stored in the grid. Coins, potions and the exit are walkable and are found by a lookup, so the player can stand on them.

---

## 🧠 OOP Concepts Used

| Concept | Where |
|---------|-------|
| **Abstraction** | `Entity`, `Enemy` and `Item` are abstract (pure virtual `render()` / `takeStep()`) |
| **Inheritance** | `Entity → colored_entity → Player / Wall / Enemy / Item / Exit`, and `Enemy → RandomEnemy / ChaserEnemy` |
| **Polymorphism** | `Game` calls `entity->update()` and `onCollision()` on a list of base-class pointers; each subclass behaves differently. `Enemy::update()` calls the virtual `takeStep()` |
| **Encapsulation** | Position, type and alive-state are private in `Entity`; `Grid` hides its tile array behind `isBlocked()` / `setTile()` |
| **Composition** | `Game` owns a `Grid` and the entity list; `textured_entity` owns its `texture` |
| **RAII / smart pointers** | `std::unique_ptr<Entity>` ownership; `~Entity()` automatically frees its grid tile |
| **Templates** | `Game::spawn<T>(args...)` creates any entity type |
| **Method overriding** | `render`, `update`, `onCollision` overridden throughout |

---

## 🗺️ Editing Levels

Levels are text maps at the top of `game/game.cpp`. Each must be **40 columns × 22 rows**.

| Char | Meaning |
|------|---------|
| `#` | Wall |
| `P` | Player start |
| `C` | Coin |
| `H` | Potion (+1 life) |
| `X` | Exit |
| `R` | Random enemy |
| `E` | Chaser enemy |
| `.` | Empty floor |

To add a level, add another `{ ... }` block of 22 strings to `LEVELS`. The game picks it up automatically.

## ➕ Adding a New Enemy

1. Declare the class in `game/entities.h`:
   ```cpp
   class SleepyEnemy : public Enemy {
   public:
       SleepyEnemy(int x, int y, Grid& board);
       void takeStep(Game& game) override;
   };
   ```
2. Implement `takeStep()` in `game/entities.cpp`. Use `game.tryMove(*this, dx, dy)` to move.
3. Give it a map character in `Game::loadLevel()`:
   ```cpp
   case 'S': spawn<SleepyEnemy>(x, y); break;
   ```

Nothing else changes: the update loop, collision handling, and rendering already work for any `Entity`.

---

## ⚠️ Known Limitations

- Windows-only build (CMake links Windows OpenGL libraries).
- Entities are coloured squares; `textured_entity` exists but no sprites are used yet.
- There is no on-screen text, so score and messages go to the console.
- `engine/physics/Collider` is an empty placeholder.

## 🚀 Possible Next Steps

Sprites and animations · sound · a title/pause screen · smarter chaser pathfinding (BFS) · more levels · a level editor using the mouse input already in the engine.

---

## 🙏 Credits

- Windowing, graphics and input via [**Sokol**](https://github.com/floooh/sokol) by Andre Weissflog.
- Team: 1.Sherly Sanjana.A, 2.Varsh Tiwari, 3.Pratik H.  

## 📄 License

None


Game Look:


<img width="1597" height="897" alt="image" src="https://github.com/user-attachments/assets/c01a6a96-f645-45c7-bb67-7e9c749d48a3" />


END-SEM VERSION OF PROJECT
# Changes: sprites, visuals and exit gate

This file lists only the changes made while adding sprites to the game. Nothing else in the project was changed on purpose.

## What the game looks like now

| In the game | Drawn as |
|---|---|
| Player (`P`) | Blue-coat character. Idle and walk animations, flips to face left or right |
| Chaser (`E`) | Green ogre. Idle animation, attack animation when within 1 tile of the player, always faces the player |
| Red enemy (`R`) | The blue reaper |
| Walls (`#`) | Grey rocks with green grass and leaves (3 variants, picked by tile position) |
| Coins (`C`) | Spinning gold coin |
| Potion (`H`) | Red heart |
| Exit (`X`) | Stone gate. Barred with a padlock while coins are left, glowing green once all are collected |
| Lives (HUD, top left) | Red hearts |
| Coins left (HUD, top right) | Small gold coins |
| Floor | Light sand colour, grid lines kept on top |

The gate and the coin were drawn from scratch (no art was provided for them). The other sprites come from the images that were supplied.

## File paths

Project root (taken from your build log):
`C:\Users\Sherly Sanjana.A\Downloads\OOPS_Project-main\OOPS_Project-main`

| Path from the project root | Status |
|---|---|
| `game\game.cpp` | replaced |
| `game\sprites_data.h` | new |
| `game\entity.h` | rebuilt |
| `game\entity.cpp` | rebuilt |
| `engine\graphics\Texture.h` | replaced |
| `engine\graphics\Texture.cpp` | replaced |
| `engine\graphics\stb_image.h` | new |
| `README_changes.md` | new (this file) |

Full example: `C:\Users\Sherly Sanjana.A\Downloads\OOPS_Project-main\OOPS_Project-main\game\game.cpp`

## Files changed

### `game/game.cpp` (replaced)
- Loads one sprite image at start-up and draws every sprite from it.
- New helpers at the top of the file: `drawFrame()` (a frame standing on the bottom of a tile), `drawPx()` (a sprite at pixel position, used for hearts and coins) and `drawEntity()` (picks the sprite for each entity type). Entities without a sprite fall back to their own box.
- Animation state kept as file-level `static` variables: `animClock`, `walkLeft`, `lastPX`, `lastPY`, `lookRight`. The walk animation plays for 0.25 s after each step.
- Alpha blending is switched on while the world is drawn (sokol_gl draws with blending off by default, which would show transparent pixels as solid boxes). It is switched back off before the end band and overlays.
- Floor: a sand-coloured rectangle is drawn before the grid lines (`0.84f, 0.78f, 0.64f` in `Game::render`).
- HUD: lives are hearts, coins left are small coins.
- The player blinks while invulnerable (same behaviour as before, now done for the sprite).

### `game/sprites_data.h` (new)
- All sprites packed into one 160x304 PNG, stored inside the program as a byte array. No `assets` folder is needed for sprites. This is a generated file, so don't edit it by hand.

### `engine/graphics/Texture.h` and `Texture.cpp` (replaced)
- `loadfromfile` now uses `stb_image`, so PNG files with transparency load correctly (the old loader only read 32-bit BMP, with swapped colour channels).
- New `loadfrommemory(data, size)`, used for the built-in sprite image.
- New private `makefrompixels()` shared by both loaders. `create_default()` is unchanged.

### `engine/graphics/stb_image.h` (new)
- The single-file image decoder used by `Texture.cpp`.

### `game/entity.h` and `game/entity.cpp` (rebuilt)
- These were accidentally overwritten earlier and then rebuilt from how the rest of the code uses the base class. Behaviour:
  - `Entity` has `update(float, Game&)`, `onCollision(Entity&, Game&)` and `blocksMovement()`.
  - `blocksMovement()` follows the grid's own rule for the entity's tile type.
  - `isAlive()` and `kill()` handle removal.
  - The destructor frees the entity's grid tile, but only if the tile still shows that entity's type.
  - `colored_entity` and `textured_entity` are unchanged.

### Not changed
- `Renderer.h` / `Renderer.cpp` (net unchanged, see Overlays below), `game.h`, `entities.h` / `entities.cpp`, `Overlay.*`, `Gridmanager.*`, `CMakeLists.txt`.
- `assets/coin.bmp` still loads from the `assets` folder for the coin icon in the top bar.

## Gameplay changes

- **The exit gate ends the game.** Stepping onto the gate after collecting every coin shows a green band with `GAME OVER  YOU ESCAPED!  PRESS R`, and the player disappears into the gate. Level 2 can no longer be reached. To get level progression back, remove the `state = GameState::Won` gate check in `Game::update` and restore the old `levelChangeRequested` block.
- **Gate hint.** Standing next to the gate while coins are left shows `COLLECT ALL COINS FIRST!` on a dark strip near the bottom.
- The death screen is unchanged (red band, `GAME OVER  PRESS R`).

## Overlays (UI)

The overlay classes themselves (`engine/graphics/Overlay.*`: `text_overlay`, `button_overlay`, `gfx_overlay`) were **not changed**. What changed is how `game.cpp` uses them.

### The overlays in the game (set up in `Game::buildOverlays`)

| Overlay | Type | Position | What it does |
|---|---|---|---|
| Coin icon | `gfx_overlay` | top bar, x=372 | Loads `assets/coin.bmp`; shows a checkerboard if the file is missing |
| `scoreText` | `text_overlay` | top bar, x=412 | `SCORE: n`, yellow |
| `levelText` | `text_overlay` | top bar, x=640 | `LEVEL n`, white |
| `restartButton` | `button_overlay` | top bar, x=800 | `RESTART`, calls `restart()` |
| `stateText` | `text_overlay` | centred, hidden by default | End-screen message (and now the gate hint) |

They are all updated every frame (so the RESTART button works on the end screens too), refreshed by `Game::syncOverlays()`, and drawn last in `Game::render()`, on top of the world, HUD and end band.

### What we changed about them

- **`stateText` now has two jobs.** Besides the end-screen message, it shows `COLLECT ALL COINS FIRST!` (centred near the bottom, y=622) while the player stands next to the gate and coins are still left. The logic is in `Game::syncOverlays()`.
- **End message changed.** Finishing through the gate now reads `GAME OVER  YOU ESCAPED!  PRESS R`. The death message (`GAME OVER  PRESS R`) is unchanged.
- **Dark strip behind the hint.** The overlay text is white, which can't be read on the new sand floor, so `Game::render()` draws a semi-transparent black strip (`draw_colored_rect_px`) just before the overlays. It only appears while the hint is showing.
- **Draw order is unchanged.** Overlays are still drawn last. Blending is switched off again before them, so they render exactly as before.
- **Top bar is unaffected by the floor change.** The first row is wall tiles (rocks), so `SCORE`, `LEVEL` and the button still sit on a dark-enough background. Only the new hint needed its own strip.
- **HUD pieces that are not overlays.** The lives (hearts) and coins-left (small coins) are drawn directly in `Game::render()`, as the red and yellow squares were before.
- **`coin.bmp` loading.** `gfx_overlay` loads its image through `texture::loadfromfile`, which now uses `stb_image` (see `Texture.*` above). BMP files load with correct colours as before, and PNG works too. The top-bar icon still shows the magenta/yellow checkerboard unless `assets/coin.bmp` exists next to the executable. It does not use the new spinning-coin sprite.

### Engine functions the overlays rely on (unchanged)

`Renderer::draw_text`, `draw_colored_rect_px`, `draw_textured_rect_px`, and the constants `char_px` (12 px) and `char_h` (16 px). Earlier in the process `Renderer.h` and `Renderer.cpp` were overwritten by mistake, which broke the build of `Overlay.cpp`. They were restored to the original versions, so the net change to `Renderer.*` is none.

## Sprite sizes (tiles are 32 px)

| Sprite | Size of one frame | Frames |
|---|---|---|
| Player idle / walk | 24x40 | 5 each |
| Chaser idle / attack | 39x40 | 4 each |
| Reaper | 46x40 | 1 |
| Heart | 24x21 | 1 |
| Wall | 32x32 | 3 variants |
| Gate | 40x40 | 2 (barred, open) |
| Coin | 24x24 | 6 (spin) |

## Things you can tweak (all in `game/game.cpp`)

| What | Where |
|---|---|
| How tall characters are | the `1.25f` values in `drawEntity` (in tiles) |
| Animation speeds | the multipliers in `drawEntity`, such as `animClock * 12` |
| Floor colour | `0.84f, 0.78f, 0.64f` in `Game::render` |
| Gate hint text | `COLLECT ALL COINS FIRST!` in `Game::syncOverlays` |
| Sprite positions in the image | the `SPR_...` table near the top |

## Building

Run from the folder that contains `CMakeLists.txt`:

```powershell
Remove-Item -Recurse -Force build
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

The `Remove-Item` step matters if the `build` folder was copied from another computer, because its cached paths won't match.

## Notes

- `Texture.cpp` keeps the line `img_desc.data.mip_levels[0]` from the original code. Newer versions of sokol renamed this field, so it would need updating if sokol is upgraded.
- The sprite image is generated from the source PNGs. If the artwork changes, `sprites_data.h` has to be regenerated.

<img width="1597" height="877" alt="image" src="https://github.com/user-attachments/assets/7bc80c9a-ce18-4627-81db-02fe64ecb375" />
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
