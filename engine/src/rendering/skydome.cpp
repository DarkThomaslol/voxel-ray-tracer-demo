#include "rendering/skydome.h"
#include "stb_image.h"

namespace Tmpl8
{
    Skydome::Skydome() : skyPixels(0), skyWidth(0), skyHeight(0)
    {
    }

    Skydome::~Skydome()
    {
        delete[] skyPixels;
        skyPixels = nullptr;
    }

    void Skydome::Load(const std::string& path)
    {
        if (skyPixels) { delete[] skyPixels; skyPixels = nullptr; }

        if (path.empty()) return;

        int bpp = 0;
        skyPixels = stbi_loadf(path.c_str(), &skyWidth, &skyHeight, &bpp, 0);
        for (int i = 0; i < skyWidth * skyHeight * 3; i++) skyPixels[i] = sqrtf(skyPixels[i]);
    }

    float3 Skydome::Sample(const float3& dir) const
    {
        const float u = skyWidth * atan2f(dir.z, dir.x) * INV2PI - 0.5f;
        const float v = skyHeight * acosf(dir.y) * INVPI - 0.5f;

        const uint px = static_cast<uint>(u);
        const uint py = static_cast<uint>(v);

        //Sample sky
        uint skyIdx = (px + py * skyWidth) % (skyWidth * skyHeight);
        return 0.65f * float3(skyPixels[skyIdx * 3], skyPixels[skyIdx * 3 + 1], skyPixels[skyIdx * 3 + 2]);
    }
}