#pragma once
#include <string>
#include "Texture.h"
class Renderer {
    
public:
    int tileSize;
    // built-in 5x7 bitmap font, each font pixel is text_scale screen pixels
    static constexpr int text_scale = 2;
    static constexpr int char_px = 6 * text_scale;       // advance width of one character (12 px)
    static constexpr int char_h  = 8 * text_scale;       // line height (16 px)
    void init(int);
    void shutdown();
    void begin_frame(float screen_width, float screen_height);
    void end_frame();
    void drawGrid(int cols,int rows,float tileSize);
    void draw_colored_rect(int x,int y,float r,float g,float b,float alpha);
    void draw_textured_rect(int x,int y, texture &t);

    // pixel-space drawing, used by overlays
    void draw_colored_rect_px(float x, float y, float w, float h,
                              float r, float g, float b, float a);
    void draw_textured_rect_px(float x, float y, float w, float h, texture& t);
    void draw_text(const std::string& s, float x, float y,
                   float r, float g, float b);
};