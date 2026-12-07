<<<<<<< HEAD

#pragma once

#include "Gridmanager.h"
#include "Renderer.h"
#include "Texture.h"
#include "entity.h"
#include "entities.h"
#include "Overlay.h"

=======
#pragma once
#include "Gridmanager.h"
#include "Renderer.h"
#include "entity.h"
#include "entities.h"
#include "Overlay.h"
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
#include <vector>
#include <string>
#include <memory>
#include <utility>

enum class GameState { Playing, Won, GameOver };

class Game {
private:
<<<<<<< HEAD

    // Sprite textures
    texture texPlayerIdle;
    texture texPlayerWalk;
    texture texChaserIdle;
    texture texChaserAttack;
    texture texReaper;
    texture texHeart;
    texture texWall;

    // Animation variables
    float animTime = 0.0f;
    float walkTimer = 0.0f;

    int lastPlayerX = -1;
    int lastPlayerY = -1;

    bool facingRight = true;

    // Grid
    Grid Board;
=======
    Grid Board;                       // declared BEFORE entities so it is destroyed AFTER them
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
    int tileSize;
    int gridCols;
    int gridRows;

<<<<<<< HEAD
    // Entities
    std::vector<std::unique_ptr<Entity>> entities;
    std::vector<std::unique_ptr<Entity>> pending;

    Player* player = nullptr;

    // Game state
=======
    std::vector<std::unique_ptr<Entity>> entities;   // Game owns every entity
    std::vector<std::unique_ptr<Entity>> pending;    // spawned mid-frame, added after the update loop
    Player* player = nullptr;                        // NOT owned (points into `entities`)

>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
    GameState state = GameState::Playing;
    int level = 0;
    int score = 0;
    int lives = 3;
    int coinsLeft = 0;
<<<<<<< HEAD

    int spawnX = 1;
    int spawnY = 1;

    bool levelChangeRequested = false;

    // Overlays
    std::vector<std::unique_ptr<Overlay>> overlays;

    text_overlay* scoreText = nullptr;
    text_overlay* levelText = nullptr;
    text_overlay* stateText = nullptr;
    button_overlay* restartButton = nullptr;

    // Internal functions
    void loadLevel(int index);
=======
    int spawnX = 1, spawnY = 1;
    bool levelChangeRequested = false;

    // ---------- overlays (screen-space UI drawn on top of the grid) ----------
    std::vector<std::unique_ptr<Overlay>> overlays;  // Game owns every overlay
    text_overlay*   scoreText = nullptr;             // NOT owned(point into `overlays`)
    text_overlay*   levelText = nullptr;
    text_overlay*   stateText = nullptr;             // "GAME OVER"/"YOU WIN"
    button_overlay* restartButton = nullptr;

    void loadLevel(int index);        // buids entities from a text map
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
    void clearLevel();
    void flushPending();
    void removeDead();
    void restart();

<<<<<<< HEAD
    void buildOverlays();
    void syncOverlays();

    bool drawSprite(Entity& e, Renderer& renderer);

public:

=======
    void buildOverlays();             // creates all overlys once (called from init)
    void syncOverlays();              // refreshess their text/visibility from the game state

public:
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
    Game(int W, int H, int tileSize);
    ~Game();

    void init();
    void update(float dt);
    void render(Renderer& renderer);

<<<<<<< HEAD
    bool tryMove(Entity& e, int dx, int dy);

    Entity* entityAt(
        int x,
        int y,
        const Entity* ignore = nullptr,
        bool blockersOnly = false
    );

    Player* getPlayer() { return player; }

    template <typename T, typename... Args>
    T* spawn(Args&&... args) {
=======
    // ---------- API used by entities ----------
    bool    tryMove(Entity& e, int dx, int dy);              // move + collision + pickups
    Entity* entityAt(int x, int y, const Entity* ignore = nullptr, bool blockersOnly = false);
    Player* getPlayer() { return player; }

    template <typename T, typename... Args>
    T* spawn(Args&&... args) {                               // spawn<Coin>(x, y)
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
        T* raw = new T(std::forward<Args>(args)..., Board);
        pending.push_back(std::unique_ptr<Entity>(raw));
        return raw;
    }

<<<<<<< HEAD
=======
    // Creates any Overlay subclass: addOverlay<text_overlay>(x, y, "hi")
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
    template <typename T, typename... Args>
    T* addOverlay(Args&&... args) {
        T* raw = new T(std::forward<Args>(args)...);
        overlays.push_back(std::unique_ptr<Overlay>(raw));
        return raw;
    }

    void collectCoin();
    void addLife();
    void damagePlayer();
<<<<<<< HEAD

    void requestNextLevel() {
        levelChangeRequested = true;
    }

    int coinsRemaining() const { return coinsLeft; }
=======
    void requestNextLevel() { levelChangeRequested = true; }
    int  coinsRemaining() const { return coinsLeft; }
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c

    GameState getState() const { return state; }
    int getScore() const { return score; }
    int getLives() const { return lives; }
    int getLevel() const { return level + 1; }
<<<<<<< HEAD

    const std::vector<std::unique_ptr<Entity>>& getEntities() const {
        return entities;
    }

    Grid& getBoard() { return Board; }
};
=======
    const std::vector<std::unique_ptr<Entity>>& getEntities() const { return entities; }
    Grid& getBoard() { return Board; }
};
>>>>>>> 5e6d9b78f90b4508d4854af02f66387a2532515c
