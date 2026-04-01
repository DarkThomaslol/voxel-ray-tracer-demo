#pragma once
#include "template.h"

namespace Tmpl8
{
    class SplinePath
    {
    public:
        ~SplinePath() = default;

        //Points
        void AddPoint(const float3& p) { points.push_back(p); }
        void RemovePoint(uint index) { points.erase(points.begin() + index); }
        void Clear() { points.clear(); riderT = 0.f; }
        uint PointCount()  const { return (uint)points.size(); }
        const float3& GetPoint(uint i) const { return points[i]; }
        void SetPoint(uint i, const float3& p) { points[i] = p; }
        const std::vector<float3>& GetPoints() const { return points; }
        void SwapPoints(uint a, uint b) { std::swap(points[a], points[b]); }

        //Evaluate t in [0..PointCount-1]
        float3 Evaluate(float t) const
        {
            const uint n = (uint)points.size();
            if (n == 0) return float3(0);
            if (n == 1) return points[0];

            //Clamp and decompose
            t = fmaxf(0.f, fminf(t, (float)(n - 1)));
            uint i = (uint)t;
            if (i >= n - 1) i = n - 2; //Clamp to last valid segment
            const float s = t - (float)i;

            const float3& p0 = points[i == 0 ? 0 : i - 1];
            const float3& p1 = points[i];
            const float3& p2 = points[i + 1];
            const float3& p3 = points[i + 2 < n ? i + 2 : i + 1];

            //Catmull-Rom coefficients (Horner form)
            const float3 a = p1;
            const float3 b = 0.5f * (-p0 + p2);
            const float3 c = 0.5f * (2.f * p0 - 5.f * p1 + 4.f * p2 - p3);
            const float3 d = 0.5f * (-p0 + 3.f * p1 - 3.f * p2 + p3);

            return a + s * (b + s * (c + s * d));
        }

        //Evaluate the forward tangent direction at t (normalised)
        //Useful for orienting a camera or object along the path
        float3 EvaluateTangent(float t) const
        {
            const float eps = 0.001f;
            const float maxT = (float)(points.size() - 1);
            const float t0 = fmaxf(0.f, t - eps);
            const float t1 = fminf(maxT, t + eps);
            return normalize(Evaluate(t1) - Evaluate(t0));
        }

        //A simple parameter that advances along the spline over time
        void SetRiderSpeed(float s) { riderSpeed = s; }
        float GetRiderSpeed() const { return riderSpeed; }
        void SetRiderT(float t) { riderT = t; }
        float GetRiderT() const { return riderT; }

        //Returns new position
        float3 TickRider(float dt)
        {
            if (points.size() < 2) return points.empty() ? float3(0) : points[0];

            const float maxT = (float)(points.size() - 1);
            riderT += riderSpeed * dt;
            //The rider loops back to the start when it reaches the end
            if (riderT > maxT) riderT -= maxT; //Seamless loop
            return Evaluate(riderT);
        }

        float3 RiderPosition() const { return Evaluate(riderT); }
        float3 RiderTangent()  const { return EvaluateTangent(riderT); }

    private:
        vector<float3> points;
        float riderT = 0.f;
        float riderSpeed = 0.4f;
    };
}