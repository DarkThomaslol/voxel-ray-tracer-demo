#pragma once
#include "template.h"

namespace Tmpl8
{
    inline float2 BlueNoiseSample(const Surface* tex, int x, int y, int frame, int dimension = 0)
    {
        //Tile the 64x64 texture across the screen
        //Offset by dimension to decorrelate different sample pairs
        int tx = (x + dimension * 17) & 63;
        int ty = (y + dimension * 29) & 63;
        uint pixel = tex->pixels[tx + ty * 64];
        float r = (float)((pixel >> 16) & 255) / 256.0f;
        float g = (float)((pixel >> 8) & 255) / 256.0f;
        //Golden ratio temporal offset for each frame
        float offset = frame * 0.61803399f;
        return float2(fracf(r + offset), fracf(g + offset));
    }
}