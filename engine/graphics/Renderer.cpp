#include "Renderer.h"
#include "sokol_gl.h"
#include <cctype>

// ---------------------------------------------------------------
// Tiny built-in 5x7 font. Each glyph = 7 rows, low 5 bits of each
// byte are the pixels (bit 4 = leftmost). Lowercase maps to uppercase.
// ---------------------------------------------------------------
static const unsigned char* glyph(char ch) {
    static const unsigned char BLANK[7] = {0,0,0,0,0,0,0};
    static const unsigned char DIGITS[10][7] = {
        {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // 0
        {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // 1
        {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, // 2
        {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}, // 3
        {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // 4
        {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // 5
        {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // 6
        {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // 7
        {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // 8
        {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, // 9
    };
    static const unsigned char LETTERS[26][7] = {
        {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, // A
        {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // B
        {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // C
        {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}, // D
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // E
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // F
        {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, // G
        {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // H
        {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // I
        {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, // J
        {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // K
        {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // L
        {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // M
        {0x11,0x11,0x19,0x15,0x13,0x11,0x11}, // N
        {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // O
        {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // P
        {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // Q
        {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // R
        {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, // S
        {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // T
        {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // U
        {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, // V
        {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, // W
        {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // X
        {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, // Y
        {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, // Z
    };
    static const unsigned char COLON[7] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00};
    static const unsigned char BANG[7]  = {0x04,0x04,0x04,0x04,0x04,0x00,0x04};
    static const unsigned char DOT[7]   = {0x00,0x00,0x00,0x00,0x00,0x06,0x06};
    static const unsigned char DASH[7]  = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    static const unsigned char SLASH[7] = {0x01,0x02,0x02,0x04,0x08,0x08,0x10};

    unsigned char c = (unsigned char)std::toupper((unsigned char)ch);
    if (c >= '0' && c <= '9') return DIGITS[c - '0'];
    if (c >= 'A' && c <= 'Z') return LETTERS[c - 'A'];
    switch (c) {
        case ':': return COLON;
        case '!': return BANG;
        case '.': return DOT;
        case '-': return DASH;
        case '/': return SLASH;
        default:  return BLANK;     // space and unknown characters
    }
}

void Renderer::init(int size) {
    tileSize = size;
}

void Renderer::shutdown() {
    // Shutdown code
}
void Renderer::drawGrid(int cols,int rows,float tileSize){
    Renderer::tileSize = tileSize;
    sgl_c4f(0.5f,0.5f,0.5f,1.0f);
    sgl_begin_lines();
    for(int x =0;x<=cols;x++){
        sgl_v2f(x*tileSize,0.0f);
        sgl_v2f(x*tileSize,rows*tileSize);
    }
    for(int y =0;y<=rows;y++){
        sgl_v2f(0.0f,y*tileSize);
        sgl_v2f(cols*tileSize, y*tileSize);
    }
    sgl_end();
}
void Renderer::draw_colored_rect(int x,int y,float r,float g,float b,float alpha){
    sgl_c4f(r,g,b,alpha);
    sgl_begin_quads();
        sgl_v2f(tileSize*x,tileSize*y);
        sgl_v2f((tileSize)*(x+1),tileSize*y);
        sgl_v2f((tileSize)*(x+1),(tileSize)*(y+1));
        sgl_v2f((tileSize)*x,(tileSize)*(y+1));
    sgl_end();
}
void Renderer::draw_textured_rect(int x, int y, texture& t) {
    sgl_enable_texture();
    sgl_texture(t.getView(), t.getSampler());
    sgl_c4f(1.0f, 1.0f, 1.0f, 1.0f); // White color tint so texture colors aren't darkened

    sgl_begin_quads();
        //                     X, Y Position                       U, V Texture Coords
        sgl_v2f_t2f((float)(tileSize * x),       (float)(tileSize * y),       0.0f, 0.0f); 
        sgl_v2f_t2f((float)(tileSize * (x + 1)), (float)(tileSize * y),       1.0f, 0.0f);
        sgl_v2f_t2f((float)(tileSize * (x + 1)), (float)(tileSize * (y + 1)), 1.0f, 1.0f); 
        sgl_v2f_t2f((float)(tileSize * x),       (float)(tileSize * (y + 1)), 0.0f, 1.0f);
    sgl_end();

    sgl_disable_texture();
}

void Renderer::draw_colored_rect_px(float x, float y, float w, float h,
                                    float r, float g, float b, float a) {
    sgl_c4f(r, g, b, a);
    sgl_begin_quads();
        sgl_v2f(x,     y);
        sgl_v2f(x + w, y);
        sgl_v2f(x + w, y + h);
        sgl_v2f(x,     y + h);
    sgl_end();
}

void Renderer::draw_textured_rect_px(float x, float y, float w, float h, texture& t) {
    sgl_enable_texture();
    sgl_texture(t.getView(), t.getSampler());
    sgl_c4f(1.0f, 1.0f, 1.0f, 1.0f);
    sgl_begin_quads();
        sgl_v2f_t2f(x,     y,     0.0f, 0.0f);
        sgl_v2f_t2f(x + w, y,     1.0f, 0.0f);
        sgl_v2f_t2f(x + w, y + h, 1.0f, 1.0f);
        sgl_v2f_t2f(x,     y + h, 0.0f, 1.0f);
    sgl_end();
    sgl_disable_texture();
}

void Renderer::draw_text(const std::string& s, float x, float y,
                         float r, float g, float b) {
    sgl_c4f(r, g, b, 1.0f);
    sgl_begin_quads();
    float cx = x;
    for (char ch : s) {
        const unsigned char* rows = glyph(ch);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (rows[row] & (1 << (4 - col))) {
                    float px = cx + col * text_scale;
                    float py = y + row * text_scale;
                    sgl_v2f(px,              py);
                    sgl_v2f(px + text_scale, py);
                    sgl_v2f(px + text_scale, py + text_scale);
                    sgl_v2f(px,              py + text_scale);
                }
            }
        }
        cx += char_px;
    }
    sgl_end();
}

void Renderer::begin_frame(float screen_width, float screen_height) {
    sgl_defaults();
    sgl_matrix_mode_projection();
    sgl_ortho(0.0f, screen_width, screen_height, 0.0f, -1.0f, 1.0f); //basically sokol has -1 to 1 disply wee need to convert it into x,y = 0 a t top left
    sgl_matrix_mode_modelview();
    sgl_load_identity();
}
void Renderer::end_frame() {
    sgl_draw();
}