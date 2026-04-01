#pragma once
#include "template.h"

namespace Tmpl8::BRDF
{
    //Real measured F0 values for metals at normal incidence
    namespace MetalF0
    {
        //Precious metals
        const float3 Gold = float3(1.000f, 0.766f, 0.336f);
        const float3 Silver = float3(0.972f, 0.960f, 0.915f);
        const float3 Copper = float3(0.955f, 0.637f, 0.538f);
        const float3 Platinum = float3(0.672f, 0.637f, 0.585f);

        //Industrial metals
        const float3 Aluminum = float3(0.913f, 0.921f, 0.925f);
        const float3 Iron = float3(0.562f, 0.565f, 0.578f);
        const float3 Chromium = float3(0.550f, 0.556f, 0.554f);
        const float3 Nickel = float3(0.660f, 0.609f, 0.526f);
        const float3 Titanium = float3(0.542f, 0.497f, 0.449f);

        //Alloys
        const float3 Bronze = float3(0.820f, 0.580f, 0.400f);
        const float3 Brass = float3(0.913f, 0.784f, 0.564f);
    }
}