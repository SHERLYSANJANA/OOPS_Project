
#pragma once

#include "Gridmanager.h"
#include "Renderer.h"
#include "Texture.h"
#include "entity.h"
#include "entities.h"
#include "Overlay.h"

#include <vector>
#include <string>
#include <memory>
#include <utility>

enum class GameState { Playing, Won, GameOver };

class Game {
private:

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
    int tileSize;
    int gridCols;
    int gridRows;

    // Entities
    std::vector<std::unique_ptr<Entity>> entities;
    std::vector<std::unique_ptr<Entity>> pending;

    Player* player = nullptr;

    // Game state
    GameState state = GameState::Playing;
    int level = 0;
    int score = 0;
    int lives = 3;
    int coinsLeft = 0;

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
    void clearLevel();
    void flushPending();
    void removeDead();
    void restart();

    void buildOverlays();
    void syncOverlays();

    bool drawSprite(Entity& e, Renderer& renderer);

public:

    Game(int W, int H, int tileSize);
    ~Game();

    void init();
    void update(float dt);
    void render(Renderer& renderer);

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
        T* raw = new T(std::forward<Args>(args)..., Board);
        pending.push_back(std::unique_ptr<Entity>(raw));
        return raw;
    }

    template <typename T, typename... Args>
    T* addOverlay(Args&&... args) {
        T* raw = new T(std::forward<Args>(args)...);
        overlays.push_back(std::unique_ptr<Overlay>(raw));
        return raw;
    }

    void collectCoin();
    void addLife();
    void damagePlayer();

    void requestNextLevel() {
        levelChangeRequested = true;
    }

    int coinsRemaining() const { return coinsLeft; }

    GameState getState() const { return state; }
    int getScore() const { return score; }
    int getLives() const { return lives; }
    int getLevel() const { return level + 1; }

    const std::vector<std::unique_ptr<Entity>>& getEntities() const {
        return entities;
    }

    Grid& getBoard() { return Board; }
};
