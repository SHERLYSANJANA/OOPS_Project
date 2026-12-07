#include "game.h"
#include "Input.h"
#include <iostream>
#include <cstdlib>
#include <cmath>
#include <utility>
#include "sokol_gl.h"
#include "sprites_data.h"

// Levels. Legend:  # wall   P player   C coin   H potion   X exit
//                  R random enemy      E chaser enemy      . empty
// Every level is 40 columns x 22 rows (matches the 1280x720 window).

static const std::vector<std::vector<std::string>> LEVELS = {
    {
        "########################################",
        "#......................................#",
        "#.P.....C.........................C....#",
        "#...................C..................#",
        "#......................................#",
        "#......................................#",
        "#...#############.....##############...#",
        "#......................................#",
        "#......................................#",
        "#.................R....................#",
        "#.........#.........C.......#..........#",
        "#.........#.................#..........#",
        "#....C....#.................#.......C..#",
        "#.........#.................#..........#",
        "#.........#...###########...#..........#",
        "#.........#.................#..........#",
        "#.........#.................#..........#",
        "#.........#........H........#..........#",
        "#.........#.................#....E.....#",
        "#.........#...C.........C...#..........#",
        "#.........#.................#........X.#",
        "########################################",
    },
    {
        "########################################",
        "#......................................#",
        "#.P...............R.................C..#",
        "#......................................#",
        "#.###.#############################....#",
        "#......................................#",
        "#.C.................C.........E.....C..#",
        "#......................................#",
        "#.#.##########################.####....#",
        "#......................................#",
        "#.C.......E.........C...............C..#",
        "#......................................#",
        "#.###.#############################....#",
        "#......................................#",
        "#.C...............R.H...............C..#",
        "#......................................#",
        "#.#.##########################.####....#",
        "#......................................#",
        "#...................C.........E........#",
        "#..H.................................C.#",
        "#.X....................................#",
        "########################################",
    }
};

// sprite state lives here so game.h / Renderer don't need to change
static texture atlas;                         // every sprite lives in this one image

// where each sprite sits in the atlas: x, y, width of ONE frame, height, number of frames
struct Spr { int x, y, w, h, frames; };
static const Spr SPR_PLAYER_IDLE   = {0,   0,   24, 40, 5};
static const Spr SPR_PLAYER_WALK   = {0,   41,  24, 40, 5};
static const Spr SPR_CHASER_IDLE   = {0,   82,  39, 40, 4};
static const Spr SPR_CHASER_ATTACK = {0,   123, 39, 40, 4};
static const Spr SPR_REAPER        = {0,   164, 46, 40, 1};
static const Spr SPR_HEART         = {50,  164, 24, 21, 1};
static const Spr SPR_WALL          = {0,   205, 32, 32, 3};
static const Spr SPR_EXIT          = {0,   238, 40, 40, 2};
static const Spr SPR_COIN          = {0,   279, 24, 24, 6};
static float animClock = 0.0f;
static float walkLeft = 0.0f;
static int lastPX = 0, lastPY = 0;
static bool lookRight = true;
static bool gateHint = false;      // show the 'collect all coins' note



// sokol_gl draws with blending OFF by default, so the transparent parts of the PNGs
// would show up as solid boxes. This pipeline has normal alpha blending.
static sgl_pipeline blendPipe = {};

static void makeBlendPipe() {
    sg_pipeline_desc pd = {};
    pd.depth.write_enabled = true;
    pd.colors[0].blend.enabled = true;
    pd.colors[0].blend.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA;
    pd.colors[0].blend.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    pd.colors[0].blend.src_factor_alpha = SG_BLENDFACTOR_ONE;
    pd.colors[0].blend.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blendPipe = sgl_make_pipeline(&pd);
}

// draws frame `frame` of a sprite, standing on the bottom of tile (x, y)
static void drawFrame(int tileSize, int x, int y, const Spr& s, int frame,
                      bool flipX, float heightInTiles) {
    if (atlas.getwidth() <= 0) return;
    frame %= s.frames;

    float h = tileSize * heightInTiles;
    float w = h * (float)s.w / s.h;
    float left = std::floor(tileSize * x + (tileSize - w) * 0.5f);   // centred on the tile
    float bottom = (float)(tileSize * (y + 1));
    float top = bottom - h;

    float u0 = (float)(s.x + frame * s.w) / SPRITES_W;
    float u1 = (float)(s.x + (frame + 1) * s.w) / SPRITES_W;
    float v0 = (float)s.y / SPRITES_H;
    float v1 = (float)(s.y + s.h) / SPRITES_H;
    if (flipX) std::swap(u0, u1);

    sgl_enable_texture();
    sgl_texture(atlas.getView(), atlas.getSampler());
    sgl_c4f(1.0f, 1.0f, 1.0f, 1.0f);
    sgl_begin_quads();
        sgl_v2f_t2f(left,     top,    u0, v0);
        sgl_v2f_t2f(left + w, top,    u1, v0);
        sgl_v2f_t2f(left + w, bottom, u1, v1);
        sgl_v2f_t2f(left,     bottom, u0, v1);
    sgl_end();
    sgl_disable_texture();
}

// draws a sprite at pixel coordinates (hearts)
static void drawPx(const Spr& s, float px, float py, float w, float h, int frame = 0) {
    if (atlas.getwidth() <= 0) return;
    frame %= s.frames;
    float u0 = (float)(s.x + frame * s.w) / SPRITES_W;
    float u1 = (float)(s.x + (frame + 1) * s.w) / SPRITES_W;
    float v0 = (float)s.y / SPRITES_H;
    float v1 = (float)(s.y + s.h) / SPRITES_H;

    sgl_enable_texture();
    sgl_texture(atlas.getView(), atlas.getSampler());
    sgl_c4f(1.0f, 1.0f, 1.0f, 1.0f);
    sgl_begin_quads();
        sgl_v2f_t2f(px,     py,     u0, v0);
        sgl_v2f_t2f(px + w, py,     u1, v0);
        sgl_v2f_t2f(px + w, py + h, u1, v1);
        sgl_v2f_t2f(px,     py + h, u0, v1);
    sgl_end();
    sgl_disable_texture();
}

// Draws the sprite for walls / player / chaser / reaper / potion / exit. Returns false for everything
// else (coins, potions, exit) so render() falls back to the entity's own box (coins stay yellow boxes).
static bool drawEntity(Entity& e, Renderer& renderer, Player* player, int coinsLeft) {
    int x = e.getX();
    int y = e.getY();
    float t = animClock + x * 0.37f + y * 0.21f;     // so enemies don't all animate in sync

    if (dynamic_cast<Wall*>(&e)) {
        drawFrame(renderer.tileSize, x, y, SPR_WALL, (x * 7 + y * 13) % 3, false, 1.0f);
        return true;
    }

    if (&e == player) {
        // blink while invulnerable
        if (player->isInvulnerable() && (int)(animClock * 10) % 2 == 0) return true;
        if (walkLeft > 0.0f)
            drawFrame(renderer.tileSize, x, y, SPR_PLAYER_WALK, (int)(animClock * 12), !lookRight, 1.25f);
        else
            drawFrame(renderer.tileSize, x, y, SPR_PLAYER_IDLE, (int)(animClock * 6), !lookRight, 1.25f);
        return true;
    }

    if (dynamic_cast<ChaserEnemy*>(&e)) {
        bool right = player && player->getX() >= x;     // always looks at the player
        bool close = player && abs(player->getX() - x) + abs(player->getY() - y) <= 1;
        if (close)
            drawFrame(renderer.tileSize, x, y, SPR_CHASER_ATTACK, (int)(t * 8), !right, 1.25f);
        else
            drawFrame(renderer.tileSize, x, y, SPR_CHASER_IDLE, (int)(t * 5), !right, 1.25f);
        return true;
    }

    // the red enemy = the reaper
    if (dynamic_cast<RandomEnemy*>(&e)) {
        drawFrame(renderer.tileSize, x, y, SPR_REAPER, 0, false, 1.25f);
        return true;
    }

    // coins spin
    if (dynamic_cast<Coin*>(&e)) {
        drawPx(SPR_COIN, x * renderer.tileSize + 4.0f, y * renderer.tileSize + 4.0f, 24.0f, 24.0f, (int)(t * 8));
        return true;
    }

    // potion = heart, centred in its tile
    if (dynamic_cast<Potion*>(&e)) {
        drawPx(SPR_HEART, x * renderer.tileSize + 4.0f, y * renderer.tileSize + 5.0f, 24.0f, 21.0f);
        return true;
    }

    // exit gate: barred while coins are left, green once they're all collected
    if (dynamic_cast<Exit*>(&e)) {
        drawFrame(renderer.tileSize, x, y, SPR_EXIT, coinsLeft <= 0 ? 1 : 0, false, 1.25f);
        return true;
    }

    return false;
}


Game::Game(int W, int H, int size)
    : Board(W, H), tileSize(size), gridCols(W), gridRows(H) {}

Game::~Game() {
    atlas.destroy();
}

void Game::init() {
    std::cout << "\n=== COIN DUNGEON ===\n"
              << " WASD = move | collect ALL yellow coins, then reach the exit\n"
              << " Red = wanderer, Orange = chaser (touching them costs a life)\n"
              << " Pink = +1 life | R = restart\n\n";

    // all sprites come from one image that is built into the program
    if (!atlas.loadfrommemory(SPRITES_PNG, SPRITES_PNG_SIZE)) {
        std::cout << "[Sprites] couldn't decode the built-in sprite image\n";
        atlas.create_default();
    } else if (atlas.getwidth() != SPRITES_W || atlas.getheight() != SPRITES_H) {
        std::cout << "[Sprites] unexpected atlas size " << atlas.getwidth() << "x" << atlas.getheight() << "\n";
    }

    loadLevel(0);
    buildOverlays();
    syncOverlays();
}

// ---------------------------------------------------------------
// Overlays: pixel-space UI. HUD sits on the top wall row (32 px tall,
// 16 px characters -> y = 8 centres the text). The red life squares
// (left) and yellow coin squares (right) are still drawn in render().
// ---------------------------------------------------------------
void Game::buildOverlays() {
    // coin icon (falls back to a checkerboard if assets/coin.bmp is missing)
    addOverlay<gfx_overlay>(372.0f, 0.0f, 32.0f, 32.0f, "assets/coin.bmp");

    scoreText = addOverlay<text_overlay>(412.0f, 8.0f, "SCORE: 0", 1.0f, 1.0f, 0.2f);
    levelText = addOverlay<text_overlay>(640.0f, 8.0f, "LEVEL 1", 1.0f, 1.0f, 1.0f);

    restartButton = addOverlay<button_overlay>(800.0f, 2.0f, 130.0f, 28.0f, "RESTART",
                                               [this]() { restart(); });

    // end-screen message, centred on the coloured band; hidden while playing
    stateText = addOverlay<text_overlay>(0.0f, 344.0f, "", 1.0f, 1.0f, 1.0f);
    stateText->setVisible(false);
}

void Game::syncOverlays() {
    if (scoreText) scoreText->setText("SCORE: " + std::to_string(score));
    if (levelText) levelText->setText("LEVEL " + std::to_string(level + 1));

    if (stateText) {
        gateHint = false;
        if (state == GameState::Playing && player && coinsLeft > 0) {
            for (auto& e : entities) {
                if (dynamic_cast<Exit*>(e.get()) &&
                    abs(e->getX() - player->getX()) + abs(e->getY() - player->getY()) <= 1) {
                    gateHint = true;
                    break;
                }
            }
        }

        if (gateHint) {
            std::string note = "COLLECT ALL COINS FIRST!";
            stateText->setText(note);
            stateText->setPos((gridCols * tileSize - note.size() * Renderer::char_px) / 2.0f, 622.0f);
            stateText->setVisible(true);
        } else if (state == GameState::Playing) {
            stateText->setVisible(false);
        } else {
            std::string msg = (state == GameState::Won) ? "GAME OVER  YOU ESCAPED!  PRESS R" : "GAME OVER  PRESS R";
            stateText->setText(msg);
            float screenW = (float)(gridCols * tileSize);
            stateText->setPos((screenW - msg.size() * Renderer::char_px) / 2.0f, 344.0f);
            stateText->setVisible(true);
        }
    }
}

// ----------------------------------------------------------------
void Game::clearLevel() {
    entities.clear();      // destructors free their own grid tiles
    pending.clear();
    player = nullptr;
}

void Game::loadLevel(int index) {
    clearLevel();
    level = index;
    coinsLeft = 0;

    const auto& map = LEVELS[index];
    for (int y = 0; y < (int)map.size() && y < gridRows; ++y) {
        for (int x = 0; x < (int)map[y].size() && x < gridCols; ++x) {
            switch (map[y][x]) {
                case '#': spawn<Wall>(x, y); break;
                case 'C': spawn<Coin>(x, y); ++coinsLeft; break;
                case 'H': spawn<Potion>(x, y); break;
                case 'X': spawn<Exit>(x, y); break;
                case 'R': spawn<RandomEnemy>(x, y); break;
                case 'E': spawn<ChaserEnemy>(x, y); break;
                case 'P':
                    spawnX = x; spawnY = y;
                    lastPX = x; lastPY = y;
                    walkLeft = 0.0f; lookRight = true;
                    player = spawn<Player>(x, y);
                    break;
                default: break;
            }
        }
    }
    flushPending();
    std::cout << "[Level " << (index + 1) << "] coins: " << coinsLeft << "\n";
}

void Game::restart() {
    score = 0; lives = 3; state = GameState::Playing;
    levelChangeRequested = false;
    loadLevel(0);
}

// --
void Game::flushPending() {
    for (auto& e : pending) entities.push_back(std::move(e));
    pending.clear();
}

void Game::removeDead() {
    for (size_t i = 0; i < entities.size(); ) {
        if (!entities[i]->isAlive()) {
            if (entities[i].get() == player) player = nullptr;
            entities.erase(entities.begin() + i);
        } else ++i;
    }
}

// --
void Game::update(float dt) {
    animClock += dt;

    Input_manager input;
    if (input.is_pressed('R')) { restart(); syncOverlays(); return; }

    // overlays always update (the RESTART button must work on the end screens too)
    for (auto& o : overlays) o->update(dt);

    if (state != GameState::Playing) { syncOverlays(); return; }

    // 1. every entity runs ITS OWN update() -> polymorphism
    for (size_t i = 0; i < entities.size(); ++i)
        if (entities[i]->isAlive()) entities[i]->update(dt, *this);

    // 2. housekeeping after the loop (never modify the list while iterating)
    flushPending();
    removeDead();

    // player sprite: walk anim for a moment after every step, face the way we moved
    if (player) {
        int px = player->getX();
        int py = player->getY();
        if (px != lastPX || py != lastPY) {
            walkLeft = 0.25f;
            if (px > lastPX) lookRight = true;
            else if (px < lastPX) lookRight = false;
            lastPX = px;
            lastPY = py;
        }
    }
    if (walkLeft > 0.0f) walkLeft -= dt;

    // 3. level change / win / lose
    if (levelChangeRequested) {
        levelChangeRequested = false;
        state = GameState::Won;         // walking into the gate ends the game
        std::cout << "*** GAME OVER! You made it out. Final score: " << score << " (press R to restart) ***\n";
    }

    // stepping onto the gate once every coin is collected ends the game
    if (player && coinsLeft <= 0) {
        for (auto& e : entities) {
            if (dynamic_cast<Exit*>(e.get()) && e->getX() == player->getX() && e->getY() == player->getY()) {
                state = GameState::Won;
                std::cout << "*** GAME OVER! You made it out. Final score: " << score << " (press R to restart) ***\n";
                break;
            }
        }
    }

    syncOverlays();     // keep score / level / end-screen text up to date
}

// --
Entity* Game::entityAt(int x, int y, const Entity* ignore, bool blockersOnly) {
    for (auto& e : entities) {
        if (e.get() == ignore || !e->isAlive()) continue;
        if (blockersOnly && !e->blocksMovement()) continue;
        if (e->getX() == x && e->getY() == y) return e.get();
    }
    return nullptr;
}

bool Game::tryMove(Entity& e, int dx, int dy) {
    int nx = e.getX() + dx;
    int ny = e.getY() + dy;
    if (Board.isOutOfBounds(nx, ny)) return false;

    // Blocked tile: find out WHAT we bumped into and let both sides react.
    if (Board.isBlocked(nx, ny)) {
        Entity* other = entityAt(nx, ny, &e, true);
        if (other) {
            e.onCollision(*other, *this);
            other->onCollision(e, *this);
        }
        return false;
    }

    e.SetPos(nx, ny, Board);

    // Stepped onto walkable things (coins, potions, exit)?
    for (size_t i = 0; i < entities.size(); ++i) {
        Entity* o = entities[i].get();
        if (o == &e || !o->isAlive() || o->blocksMovement()) continue;
        if (o->getX() == nx && o->getY() == ny) {
            e.onCollision(*o, *this);
            o->onCollision(e, *this);
        }
    }
    return true;
}

// events reported by entities
void Game::collectCoin() {
    score += 10;
    --coinsLeft;
    std::cout << "[Coin] score " << score << ", coins left " << coinsLeft << "\n";
}

void Game::addLife() {
    ++lives;
    std::cout << "[Potion] lives " << lives << "\n";
}

void Game::damagePlayer() {
    if (!player || player->isInvulnerable() || state != GameState::Playing) return;
    --lives;
    std::cout << "[Hit] lives " << lives << "\n";
    if (lives <= 0) {
        state = GameState::GameOver;
        std::cout << "*** GAME OVER (press R to restart) ***\n";
        return;
    }
    player->makeInvulnerable(1.5f);
    player->SetPos(spawnX, spawnY, Board);      // back to start (if free)
}

void Game::render(Renderer& renderer) {
    // light sand floor so the dark characters stand out
    renderer.draw_colored_rect_px(0.0f, 0.0f, (float)(gridCols * tileSize), (float)(gridRows * tileSize),
                                  0.84f, 0.78f, 0.64f, 1.0f);
    renderer.drawGrid(gridCols, gridRows, (float)tileSize);

    if (blendPipe.id == 0) makeBlendPipe();
    sgl_load_pipeline(blendPipe);

    for (auto& entity : entities) {
        if (state == GameState::Won && entity.get() == player) continue;   // he went through the gate
        if (!drawEntity(*entity, renderer, player, coinsLeft))
            entity->render((float)tileSize, renderer);
    }

    // HUD drawn on the top wall row: lives = hearts (left), coins left = yellow (right)
    for (int i = 0; i < lives && i < 10; ++i)
        drawPx(SPR_HEART, tileSize * (1 + i) + 4.0f, 5.0f, 24.0f, 21.0f);
    for (int i = 0; i < coinsLeft && i < 15; ++i)
        drawPx(SPR_COIN, tileSize * (gridCols - 2 - i) + 4.0f, 4.0f, 24.0f, 24.0f, 0);

    sgl_load_default_pipeline();      // blending off again for the end band + overlays

    // end screens: a solid band across the middle
    if (state != GameState::Playing) {
        float r = (state == GameState::Won) ? 0.1f : 0.8f;
        float g = (state == GameState::Won) ? 0.8f : 0.1f;
        for (int y = gridRows / 2 - 2; y <= gridRows / 2 + 1; ++y)
            for (int x = 0; x < gridCols; ++x)
                renderer.draw_colored_rect(x, y, r, g, 0.1f, 1.0f);
    }

    // dark strip behind the gate hint so the white text can be read on the sand
    if (gateHint) {
        float bw = 24.0f * Renderer::char_px + 24.0f;
        renderer.draw_colored_rect_px((gridCols * tileSize - bw) / 2.0f, 614.0f, bw, 30.0f, 0.0f, 0.0f, 0.0f, 0.8f);
    }

    // overlays go LAST so they appear on top of the grid, HUD squares and end band
    for (auto& o : overlays)
        o->render(renderer);
}
