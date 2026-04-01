#pragma once
#include "template.h"
#include "scene/spline.h"
#include "scene/lights/light_manager.h"
#include "demo_eventsystem.h"

namespace Tmpl8::Demo
{
    //Max limits for serialization
    static constexpr uint MAX_SAVE_LIGHTS = 256;
    static constexpr uint MAX_SAVE_SPLINES = 4096;
    static constexpr uint MAX_SAVE_SPLINE_POINTS = 128;
    static constexpr uint MAX_SAVE_MATERIALS = 256;
    static constexpr uint MAX_SAVE_SPHERES = 4096;
    static constexpr uint MAX_SAVE_EVENTS = 8192;

    //============================================================
    // Saved types
    //============================================================
    struct SavedLight
    {
        LightType type;
        float3 position;
        float3 direction;
        float3 color;
        float intensity;
        float angle;
        float softBandRatio;
        bool enabled;
    };

    struct SavedMaterial
    {
        float3 albedo;
        float3 F0;
        float roughness;
        float anisotropy;
        float metallic;
        float transparency;
        float ior;
    };

    struct SavedSphere
    {
        float3 position;
        float radius;
        uint materialIndex;
        float3 color;
    };

    struct SavedSpline
    {
        uint pointCount;
        float riderSpeed;
        float3 points[MAX_SAVE_SPLINE_POINTS];
    };

    //============================================================
    // Full demo state
    //============================================================
    struct DemoState
    {
        uint32_t magic = 0x444D4F53;
        uint32_t version = 4;

        //Camera
        float3 camPos;
        float3 camTarget;
        bool useDoF;
        float apertureSize;
        float focusDistance;

        //Lights
        uint lightCount;
        SavedLight lights[MAX_SAVE_LIGHTS];

        //Materials
        uint materialCount;
        SavedMaterial materials[MAX_SAVE_MATERIALS];

        //Spheres
        uint sphereCount;
        SavedSphere spheres[MAX_SAVE_SPHERES];

        //Splines
        uint splineCount;
        SavedSpline splines[MAX_SAVE_SPLINES];

        //Events
        uint eventCount;
        Event events[MAX_SAVE_EVENTS];
    };

    //============================================================
    // Save / Load
    //============================================================
    inline bool SaveDemoState(const char* path, const DemoState& state)
    {
        FILE* f;
        fopen_s(&f, path, "wb");
        if (!f) return false;
        fwrite(&state, sizeof(DemoState), 1, f);
        fclose(f);
        return true;
    }

    inline bool LoadDemoState(const char* path, DemoState& state)
    {
        FILE* f;
        fopen_s(&f, path, "rb");
        if (!f) return false;
        const size_t read = fread(&state, sizeof(DemoState), 1, f);
        fclose(f);
        if (read != 1 || state.magic != 0x444D4F53) return false;
        return true;
    }

    //============================================================
    // Gather / Apply helpers
    //============================================================

    //Splines
    inline void SaveSpline(const SplinePath& spline, SavedSpline& out)
    {
        const auto& pts = spline.GetPoints();
        out.pointCount = min((uint)pts.size(), MAX_SAVE_SPLINE_POINTS);
        out.riderSpeed = spline.GetRiderSpeed();
        memcpy(out.points, pts.data(), out.pointCount * sizeof(float3));
    }

    inline void LoadSpline(SplinePath& spline, const SavedSpline& in)
    {
        spline.Clear();
        spline.SetRiderSpeed(in.riderSpeed);
        for (uint j = 0; j < in.pointCount; j++)
            spline.AddPoint(in.points[j]);
    }

    //Materials
    inline void SaveMaterial(const Material& mat, SavedMaterial& out)
    {
        out.albedo = mat.albedo;
        out.F0 = mat.F0;
        out.roughness = mat.roughness;
        out.anisotropy = mat.anisotropy;
        out.metallic = mat.metallic;
        out.transparency = mat.transparency;
        out.ior = mat.ior;
    }

    inline void LoadMaterial(Material& mat, const SavedMaterial& in)
    {
        mat.albedo = in.albedo;
        mat.F0 = in.F0;
        mat.roughness = in.roughness;
        mat.anisotropy = in.anisotropy;
        mat.metallic = in.metallic;
        mat.transparency = in.transparency;
        mat.ior = in.ior;
    }

    //Full gather/apply on DemoRenderer
    inline void GatherState(DemoState& s, DemoRenderer& r, const EventManager& eventMgr)
    {
        memset(&s, 0, sizeof(s));
        s.magic = 0x444D4F53;
        s.version = 4;

        //Camera
        s.camPos = r.camera.camPos;
        s.camTarget = r.camera.camTarget;
        s.useDoF = r.camera.useDoF;
        s.apertureSize = r.camera.apertureSize;
        s.focusDistance = r.camera.focusDistance;

        //Lights
        s.lightCount = min(r.lightManager.GetCount(), MAX_SAVE_LIGHTS);
        for (uint i = 0; i < s.lightCount; i++)
        {
            s.lights[i].type = r.lightManager.GetType(i);
            s.lights[i].position = r.lightManager.GetPosition(i);
            s.lights[i].direction = r.lightManager.GetDirection(i);
            s.lights[i].color = r.lightManager.GetColor(i);
            s.lights[i].intensity = r.lightManager.GetIntensity(i);
            s.lights[i].angle = r.lightManager.GetAngle(i);
            s.lights[i].softBandRatio = r.lightManager.GetSoftBandRatio(i);
            s.lights[i].enabled = r.lightManager.GetEnabled(i);
        }

        //Materials
        s.materialCount = min(r.matManager.GetMaterialCount(), MAX_SAVE_MATERIALS);
        for (uint i = 0; i < s.materialCount; i++)
            SaveMaterial(r.matManager.GetMaterial(i), s.materials[i]);

        //Spheres
        s.sphereCount = min(r.primManager.GetSphereCount(), MAX_SAVE_SPHERES);
        for (uint i = 0; i < s.sphereCount; i++)
        {
            const auto& sp = r.primManager.GetSphere(i);
            s.spheres[i].position = sp.position;
            s.spheres[i].radius = sp.radius;
            s.spheres[i].materialIndex = sp.GetMaterial();
            s.spheres[i].color = sp.GetColor();
        }

        //Splines
        s.splineCount = min(eventMgr.GetSplineCount(), MAX_SAVE_SPLINES);
        for (uint i = 0; i < s.splineCount; i++)
            SaveSpline(eventMgr.GetSplines()[i], s.splines[i]);

        //Events
        s.eventCount = min(eventMgr.GetEventCount(), MAX_SAVE_EVENTS);
        memcpy(s.events, eventMgr.GetEvents(), s.eventCount * sizeof(Event));
    }

    inline void ApplyState(const DemoState& s, DemoRenderer& r, EventManager& eventMgr)
    {
        //Camera
        r.camera.camPos = s.camPos;
        r.camera.camTarget = s.camTarget;
        r.camera.useDoF = s.useDoF;
        r.camera.apertureSize = s.apertureSize;
        r.camera.focusDistance = s.focusDistance;

        //Lights
        r.lightManager.Clear();
        for (uint i = 0; i < s.lightCount; i++)
        {
            switch (s.lights[i].type)
            {
            case LightType::DIRECTIONAL:
                r.lightManager.AddDirectionalLight(DirectionalLight{ s.lights[i].direction });
                break;
            case LightType::POINT:
                r.lightManager.AddPointLight(PointLight{ s.lights[i].position });
                break;
            case LightType::SPOT:
                r.lightManager.AddSpotLight(SpotLight{ s.lights[i].position, s.lights[i].direction });
                break;
            }

            r.lightManager.SetColor(i, s.lights[i].color);
            r.lightManager.SetIntensity(i, s.lights[i].intensity);
            r.lightManager.SetAngle(i, s.lights[i].angle);
            r.lightManager.SetSoftBandRatio(i, s.lights[i].softBandRatio);
            r.lightManager.SetEnabled(i, s.lights[i].enabled);
        }

        //Materials
        r.matManager.Clear();
        //Add the rest
        for (uint i = 1; i < s.materialCount; i++)
        {
            Material m;
            LoadMaterial(m, s.materials[i]);
            r.matManager.AddMaterial(m);
        }

        //Spheres clear and rebuild
        r.primManager.Clear();
        for (uint i = 0; i < s.sphereCount; i++)
        {
            Sphere sp;
            sp.position = s.spheres[i].position;
            sp.radius = s.spheres[i].radius;
            sp.SetMaterial((uint8_t)s.spheres[i].materialIndex);
            sp.SetColor(s.spheres[i].color);
            r.primManager.AddSphere(sp);
        }
        r.primManager.BuildBVH();

        //Splines
        eventMgr.ClearSplines();
        for (uint i = 0; i < s.splineCount; i++)
        {
            SplinePath temp;
            LoadSpline(temp, s.splines[i]);
            eventMgr.AddSpline(temp);
        }

        //Events
        eventMgr.LoadEvents(s.events, s.eventCount);

        r.matEditor.Initialize(&r.matManager);
        r.ResetAccumulator();
    }
}