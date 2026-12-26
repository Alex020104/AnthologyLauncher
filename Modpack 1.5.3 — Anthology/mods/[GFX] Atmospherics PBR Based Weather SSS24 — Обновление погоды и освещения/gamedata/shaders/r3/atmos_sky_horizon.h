#ifndef ATMOS_SKY_HORIZON_H
#define ATMOS_SKY_HORIZON_H

#define ATMOS_HORIZON_ELEV 0.01f
#define ATMOS_HORIZON_BAND 0.04f

struct AtmosHorizonL1 { float3 c0; float3 cx; float3 cz; };

AtmosHorizonL1 atmos_horizon_fit(TextureCube t, SamplerState s)
{
    const float r0 = 2.0f * 0.05f - 1.0f;
    float3 c_px = t.SampleLevel(s, float3( 1.0f, r0,  0.0f), 8.0f).rgb;
    float3 c_pz = t.SampleLevel(s, float3( 0.0f, r0,  1.0f), 8.0f).rgb;
    float3 c_nx = t.SampleLevel(s, float3(-1.0f, r0,  0.0f), 8.0f).rgb;
    float3 c_nz = t.SampleLevel(s, float3( 0.0f, r0, -1.0f), 8.0f).rgb;
    AtmosHorizonL1 h;
    h.c0 = (c_px + c_pz + c_nx + c_nz) * 0.25f;
    h.cx = (c_px - c_nx) * 0.5f;
    h.cz = (c_pz - c_nz) * 0.5f;
    return h;
}

AtmosHorizonL1 atmos_horizon_fit_blend(TextureCube t0, TextureCube t1, float w, SamplerState s)
{
    const float r0 = 2.0f * 0.05f - 1.0f;
    float3 c_px = lerp(t0.SampleLevel(s, float3( 1.0f, r0,  0.0f), 8.0f).rgb, t1.SampleLevel(s, float3( 1.0f, r0,  0.0f), 8.0f).rgb, w);
    float3 c_pz = lerp(t0.SampleLevel(s, float3( 0.0f, r0,  1.0f), 8.0f).rgb, t1.SampleLevel(s, float3( 0.0f, r0,  1.0f), 8.0f).rgb, w);
    float3 c_nx = lerp(t0.SampleLevel(s, float3(-1.0f, r0,  0.0f), 8.0f).rgb, t1.SampleLevel(s, float3(-1.0f, r0,  0.0f), 8.0f).rgb, w);
    float3 c_nz = lerp(t0.SampleLevel(s, float3( 0.0f, r0, -1.0f), 8.0f).rgb, t1.SampleLevel(s, float3( 0.0f, r0, -1.0f), 8.0f).rgb, w);
    AtmosHorizonL1 h;
    h.c0 = (c_px + c_pz + c_nx + c_nz) * 0.25f;
    h.cx = (c_px - c_nx) * 0.5f;
    h.cz = (c_pz - c_nz) * 0.5f;
    return h;
}

float3 atmos_horizon_eval(AtmosHorizonL1 h, float3 tc)
{
    float2 az = tc.xz * rsqrt(max(dot(tc.xz, tc.xz), 1e-8f));
    return max(0.0f, h.c0 + h.cx * az.x + h.cz * az.y);
}

#endif
