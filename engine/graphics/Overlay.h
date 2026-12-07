#pragma once
#include <string>
#include <functional>
#include "Renderer.h"
#include "Texture.h"

// Abstract base: screen-space UI. Positions/sizes are in PIXELS (not tiles).
class Overlay {
protected:
    float x, y, w, h;
    bool visible = true;
    bool contains(float mx, float my) const {
        return mx >= x && mx <= x + w && my >= y && my <= y + h;
    }
public:
    Overlay(float x, float y, float w, float h) : x(x), y(y), w(w), h(h) {}
    virtual ~Overlay() = default;

    virtual void update(float dt) {}
    virtual void render(Renderer& r) = 0;

    void setVisible(bool v) { visible = v; }
    void setPos(float nx, float ny) { x = nx; y = ny; }
};

// ---------------------------------------------------------------
class text_overlay : public Overlay {
    std::string text;
    float r, g, b;
public:
    text_overlay(float x, float y, const std::string& text,
                 float r = 1, float g = 1, float b = 1);
    void setText(const std::string& t);
    void render(Renderer& rend) override;
};

// ---------------------------------------------------------------
class button_overlay : public Overlay {
    std::string label;
    std::function<void()> onClick;
    bool hovered = false;
    bool wasDown = false;
public:
    button_overlay(float x, float y, float w, float h,
                   const std::string& label, std::function<void()> onClick);
    void update(float dt) override;
    void render(Renderer& rend) override;
};

// ---------------------------------------------------------------
class gfx_overlay : public Overlay {
    texture tex;                       // owned: freed in destructor
public:
    gfx_overlay(float x, float y, float w, float h, const char* bmpPath);
    ~gfx_overlay() override { tex.destroy(); }
    gfx_overlay(const gfx_overlay&) = delete;            // texture has no RAII
    gfx_overlay& operator=(const gfx_overlay&) = delete;
    void render(Renderer& rend) override;
};