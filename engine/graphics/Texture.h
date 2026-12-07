#pragma once

#include "sokol_gfx.h"


class texture{
    sg_image img= {};
    sg_view  view = {};
    sg_sampler sampler = {};
    int widht = 0;
    int height =0;

    bool makefrompixels(const unsigned char* rgba, int w, int h);

public:

    bool loadfromfile(const char* filepath);
    bool loadfrommemory(const unsigned char* data, int size);   // PNG/BMP/JPG that is already in memory
    void destroy();
    bool create_default();
    sg_image gethandle()const;
    sg_view getView();
    sg_sampler getSampler();
    int getwidth();
    int getheight();
};
