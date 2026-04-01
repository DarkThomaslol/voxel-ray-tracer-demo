#pragma once
#include "tmpl8math.h"
#include "scene/scene.h"

namespace Tmpl8
{
    //================================================================
    // LIGHT SAMPLE
    // Captures everything about the light's contribution at a point.
    //================================================================
    struct LightSample
    {
        float3 direction = { 0, 0, 0 };  //normalized direction from surface towards light
        float3 radiance = { 0, 0, 0 };   //color * intensity * falloff
        float distance = 0;    //distance to light (1e34 for directional)
        bool valid = true; //false means skip evaluation entirely
    };
}