#ifndef ATMOS_GRASS_BLADE_H
#define ATMOS_GRASS_BLADE_H

float3x3 atmos_grass_blade_frame_d(float3 P, float3 dp1, float3 dp2, float2 du1, float2 du2)
{
    float3 n   = cross(dp1, dp2);
    n *= rsqrt(max(dot(n, n), 1e-30f));
    n  = (dot(n, P) > 0.0f) ? -n : n;
    float3 p2 = cross(dp2, n), p1 = cross(n, dp1);
    float3 T  = p2 * du1.x + p1 * du2.x;
    float3 B  = p2 * du1.y + p1 * du2.y;
    float  s  = rsqrt(max(max(dot(T, T), dot(B, B)), 1e-30f));
    return float3x3(T * s, B * s, n);
}

float3x3 atmos_grass_blade_frame(float3 P, float2 uv)
{
    return atmos_grass_blade_frame_d(P, ddx(P), ddy(P), ddx(uv), ddy(uv));
}

float3 atmos_grass_blade_n(float3x3 f, float3 nm)
{
    return normalize(mul(float3(nm.xy, max(nm.z, 1e-3f)), f));
}

#endif
