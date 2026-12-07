#include "Overlay.h"
#include "Input.h"

// ---- text_overlay ----------------------------------------------
text_overlay::text_overlay(float x, float y, const std::string& t,
                           float r, float g, float b)
    : Overlay(x, y, t.size() * Renderer::char_px, Renderer::char_h),
      text(t), r(r), g(g), b(b) {}

void text_overlay::setText(const std::string& t) {
    text = t;
    w = t.size() * Renderer::char_px;
}

void text_overlay::render(Renderer& rend) {
    if (!visible) return;
    rend.draw_text(text, x, y, r, g, b);
}

// ---- button_overlay --------------------------------------------
button_overlay::button_overlay(float x, float y, float w, float h,
                               const std::string& label,
                               std::function<void()> onClick)
    : Overlay(x, y, w, h), label(label), onClick(std::move(onClick)) {}

void button_overlay::update(float) {
    if (!visible) return;
    hovered = contains(Input::get_mouse_x(), Input::get_mouse_y());
    bool down = Input::is_mouse_button_pressed(SAPP_MOUSEBUTTON_LEFT);
    if (hovered && down && !wasDown && onClick) onClick();   // fire on press edge
    wasDown = down;
}

void button_overlay::render(Renderer& rend) {
    if (!visible) return;
    float shade = hovered ? 0.50f : 0.30f;
    rend.draw_colored_rect_px(x, y, w, h, 0.9f, 0.9f, 0.9f, 1.0f);              // border
    rend.draw_colored_rect_px(x + 2, y + 2, w - 4, h - 4, shade, shade, shade, 1.0f);
    float tw = label.size() * Renderer::char_px;
    rend.draw_text(label, x + (w - tw) / 2, y + (h - Renderer::char_h) / 2, 1, 1, 1);
}

// ---- gfx_overlay -----------------------------------------------
gfx_overlay::gfx_overlay(float x, float y, float w, float h, const char* path)
    : Overlay(x, y, w, h) {
    if (!tex.loadfromfile(path)) tex.create_default();   // checkerboard if missing
}

void gfx_overlay::render(Renderer& rend) {
    if (!visible) return;
    rend.draw_textured_rect_px(x, y, w, h, tex);
}