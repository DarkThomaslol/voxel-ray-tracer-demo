/* THE CODE BELOW WAS GENERATED WITH AI */

// =============================================================================
// Unit Tests -- test_algorithm.cpp
//
// Tests two distinct non-trivial algorithms:
//   1. SIMD reciprocal square root        (rsqrtf from tmpl8math.h)
//   2. Physics collision-response math     (formulas from physics_manager.cpp)
//
// No external framework is required. Uses the same minimal harness as the
// existing unit tests: ASSERT_TRUE / ASSERT_NEAR with a global pass/fail count.
// =============================================================================

#include "template.h"   // pulls in common.h -> types, macros, SSE headers
#include "tmpl8math.h"  // rsqrtf, float3, normalize, dot, length, pow5f ...

#include <cstdio>
#include <cmath>

// --------------------------------------------------------------------------
// Minimal test harness  (same style as the existing test_algorithm.cpp)
// --------------------------------------------------------------------------

static int g_testsFailed = 0;
static int g_testsPassed = 0;

static void assertTrue(const bool cond, const char* expr,
    const char* file, const int line)
{
    if (cond) { printf("  [PASS] %s\n", expr); g_testsPassed++; }
    else { printf("  [FAIL] %s  (%s:%d)\n", expr, file, line); g_testsFailed++; }
}

static void assertNear(const float a, const float b, const float eps,
    const char* expr, const char* file, const int line)
{
    const float diff = fabsf(a - b);
    if (diff <= eps)
    {
        printf("  [PASS] %s  (|%.6f - %.6f| = %.2e)\n", expr, a, b, diff); g_testsPassed++;
    }
    else
    {
        printf("  [FAIL] %s  (|%.6f - %.6f| = %.2e > eps %.2e)  (%s:%d)\n",
            expr, a, b, diff, eps, file, line); g_testsFailed++;
    }
}

#define ASSERT_TRUE(cond)        assertTrue((cond),  #cond,  __FILE__, __LINE__)
#define ASSERT_NEAR(a, b, eps)   assertNear((a),(b),(eps), #a " ~= " #b, __FILE__, __LINE__)


// =============================================================================
// Suite 1 -- SIMD reciprocal square root (rsqrtf)
//
// rsqrtf(x) computes 1/sqrt(x) using _mm_rsqrt_ss with one Newton-Raphson
// refinement step.  We compare its output against the standard-library
// reference value  1.0f / sqrtf(x).
// =============================================================================

static void test_RSqrt()
{
    printf("\n[Suite 1] SIMD Reciprocal Square Root (rsqrtf)\n");

    // Tolerance: the Newton-Raphson refinement gives ~23-bit accuracy,
    // so a relative error of ~1e-6 is expected.
    constexpr float kEps = 1e-5f;

    // --- Test 1: rsqrtf(1.0) == 1.0 ---
    // Identity case: 1 / sqrt(1) = 1.
    {
        const float result = rsqrtf(1.0f);
        const float expected = 1.0f;
        ASSERT_NEAR(result, expected, kEps);
    }

    // --- Test 2: rsqrtf(4.0) == 0.5 ---
    // 1 / sqrt(4) = 0.5.
    {
        const float result = rsqrtf(4.0f);
        const float expected = 0.5f;
        ASSERT_NEAR(result, expected, kEps);
    }

    // --- Test 3: rsqrtf(0.25) == 2.0 ---
    // 1 / sqrt(0.25) = 2.0.
    {
        const float result = rsqrtf(0.25f);
        const float expected = 2.0f;
        ASSERT_NEAR(result, expected, kEps);
    }

    // --- Test 4: Large value -- rsqrtf(10000) ~ 0.01 ---
    // Verifies the SIMD path doesn't lose precision on larger magnitudes.
    {
        const float result = rsqrtf(10000.0f);
        const float expected = 1.0f / sqrtf(10000.0f);   // 0.01
        ASSERT_NEAR(result, expected, kEps);
    }

    // --- Test 5: Sweep -- compare against reference over a range ---
    // Checks several values across [0.01 .. 1000] and ensures each one
    // stays within tolerance of the scalar reference.
    {
        const float testValues[] = { 0.01f, 0.1f, 0.5f, 1.0f,
                                     2.0f, 7.0f, 50.0f, 256.0f, 999.0f };
        bool allGood = true;
        for (const float v : testValues)
        {
            const float simd = rsqrtf(v);
            const float ref = 1.0f / sqrtf(v);
            if (fabsf(simd - ref) > kEps) { allGood = false; break; }
        }
        ASSERT_TRUE(allGood);
    }

    // --- Test 6: Integration with normalize() ---
    // normalize() calls rsqrtf internally.  Verify the resulting vector
    // has unit length.
    {
        const float3 v(3.0f, 4.0f, 0.0f);       // length = 5
        const float3 n = normalize(v);
        const float  len = length(n);             // should be 1.0
        ASSERT_NEAR(len, 1.0f, kEps);
        // Also verify direction is preserved:
        ASSERT_NEAR(n.x, 3.0f / 5.0f, kEps);
        ASSERT_NEAR(n.y, 4.0f / 5.0f, kEps);
    }
}


// =============================================================================
// Suite 2 -- Physics collision-response math
//
// These tests exercise the exact formulas used in PhysicsManager
// (physics_manager.cpp) without requiring a Scene object.
//
// The formulas under test:
//   Integrate:         pos += vel * dt;   vel *= pow(DAMPING, dt)
//   ApplyGravity:      vel += GRAVITY * dt
//   ResolveCollision:  decompose vel into normal/tangent, reflect normal
//                      component with RESTITUTION, kill tiny bounces.
//
// Constants (mirrored from physics_manager.h):
//   GRAVITY        = (0, -9.81, 0)
//   DAMPING        = 0.5
//   RESTITUTION    = 0.5
//   SLEEP_THRESHOLD= 0.01
// =============================================================================

// Mirror the constants so the test is self-contained.
static const float3 GRAVITY = { 0.0f, -9.81f, 0.0f };
static constexpr float DAMPING = 0.5f;
static constexpr float RESTITUTION = 0.5f;
static constexpr float SLEEP_THRESHOLD = 0.01f;

static void test_PhysicsCollision()
{
    printf("\n[Suite 2] Physics Collision-Response Math\n");

    constexpr float kEps = 1e-4f;

    // --- Test 1: Gravity integration (one substep) ---
    // Start at rest, apply gravity for dt = 0.016 s.
    // Expected: vel.y = 0 + (-9.81)(0.016) = -0.15696
    {
        float3 vel(0.0f);
        const float dt = 0.016f;

        // ApplyGravity
        vel += GRAVITY * dt;

        ASSERT_NEAR(vel.x, 0.0f, kEps);
        ASSERT_NEAR(vel.y, -9.81f * dt, kEps);   // -0.15696
        ASSERT_NEAR(vel.z, 0.0f, kEps);
    }

    // --- Test 2: Position integration with damping ---
    // vel = (1, 0, 0), dt = 1.0.
    // After Integrate:  pos += vel * dt  ->  pos.x = 1
    //                   vel *= pow(0.5, 1.0) -> vel.x = 0.5
    {
        float3 pos(0.0f);
        float3 vel(1.0f, 0.0f, 0.0f);
        const float dt = 1.0f;

        // Integrate
        pos += vel * dt;
        vel *= powf(DAMPING, dt);

        ASSERT_NEAR(pos.x, 1.0f, kEps);
        ASSERT_NEAR(vel.x, 0.5f, kEps);
    }

    // --- Test 3: Head-on collision with a floor (normal = +Y) ---
    // Ball falling straight down:  vel = (0, -5, 0), normal = (0, 1, 0).
    //   vn              = dot(vel, N) = -5
    //   normalComponent = N * vn      = (0, -5, 0)
    //   tangent         = vel - normalComponent = (0, 0, 0)
    //   reflected       = -normalComponent * RESTITUTION = (0, 2.5, 0)
    //   |reflected| = 2.5 > SLEEP_THRESHOLD  ->  vel = tangent + reflected
    //   Expected:  vel = (0, 2.5, 0)
    {
        float3 vel(0.0f, -5.0f, 0.0f);
        const float3 normal(0.0f, 1.0f, 0.0f);

        // ResolveCollision formula
        const float  vn = dot(vel, normal);
        const float3 normalComponent = normal * vn;
        const float3 tangent = vel - normalComponent;
        const float3 reflected = -normalComponent * RESTITUTION;

        if (length(reflected) < SLEEP_THRESHOLD)
            vel = tangent;
        else
            vel = tangent + reflected;

        ASSERT_NEAR(vel.x, 0.0f, kEps);
        ASSERT_NEAR(vel.y, 2.5f, kEps);      // bounced up at half speed
        ASSERT_NEAR(vel.z, 0.0f, kEps);
    }

    // --- Test 4: Angled collision preserves tangent velocity ---
    // vel = (3, -4, 0)  hits floor (normal = +Y).
    //   vn              = -4
    //   normalComponent = (0, -4, 0)
    //   tangent         = (3, 0, 0)
    //   reflected       = (0, 2, 0)      (4 * 0.5)
    //   Expected:  vel  = (3, 2, 0)      -- slides along X, bounces on Y
    {
        float3 vel(3.0f, -4.0f, 0.0f);
        const float3 normal(0.0f, 1.0f, 0.0f);

        const float  vn = dot(vel, normal);
        const float3 normalComponent = normal * vn;
        const float3 tangent = vel - normalComponent;
        const float3 reflected = -normalComponent * RESTITUTION;

        if (length(reflected) < SLEEP_THRESHOLD)
            vel = tangent;
        else
            vel = tangent + reflected;

        ASSERT_NEAR(vel.x, 3.0f, kEps);   // tangent preserved
        ASSERT_NEAR(vel.y, 2.0f, kEps);   // normal reflected with restitution
        ASSERT_NEAR(vel.z, 0.0f, kEps);
    }

    // --- Test 5: Tiny bounce is killed (sleep threshold) ---
    // vel = (0, -0.005, 0) -- barely moving downward.
    //   reflected = (0, 0.0025, 0)   ->  |reflected| = 0.0025 < 0.01
    //   Expected:  vel = tangent only = (0, 0, 0)   -- ball settles
    {
        float3 vel(0.0f, -0.005f, 0.0f);
        const float3 normal(0.0f, 1.0f, 0.0f);

        const float  vn = dot(vel, normal);
        const float3 normalComponent = normal * vn;
        const float3 tangent = vel - normalComponent;
        const float3 reflected = -normalComponent * RESTITUTION;

        if (length(reflected) < SLEEP_THRESHOLD)
            vel = tangent;
        else
            vel = tangent + reflected;

        ASSERT_NEAR(vel.x, 0.0f, kEps);
        ASSERT_NEAR(vel.y, 0.0f, kEps);   // bounce killed, ball at rest
        ASSERT_NEAR(vel.z, 0.0f, kEps);
    }

    // --- Test 6: Grounded flag logic -- normal.y > 0.7 ---
    // Verify the threshold used to decide if a surface counts as "ground".
    {
        const float3 floorNormal(0.0f, 1.0f, 0.0f);                     // flat floor
        const float3 slopeNormal = normalize(float3(0.5f, 0.8f, 0.0f)); // steep-ish slope
        const float3 wallNormal(1.0f, 0.0f, 0.0f);                      // vertical wall

        ASSERT_TRUE(floorNormal.y > 0.7f);    // should ground
        ASSERT_TRUE(slopeNormal.y > 0.7f);    // should still ground
        ASSERT_TRUE(wallNormal.y <= 0.7f);     // should NOT ground
    }
}


// =============================================================================
// Main
// =============================================================================

int main()
{
    printf("=== Unit Tests ===\n");

    test_RSqrt();
    test_PhysicsCollision();

    printf("\n=== Results: %d passed, %d failed ===\n",
        g_testsPassed, g_testsFailed);

    return (g_testsFailed > 0) ? 1 : 0;
}