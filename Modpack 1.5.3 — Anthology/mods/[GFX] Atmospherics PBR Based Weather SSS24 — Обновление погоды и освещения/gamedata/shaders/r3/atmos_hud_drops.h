#ifndef ATMOS_HUD_DROPS_H
#define ATMOS_HUD_DROPS_H

#include "pbr_settings.h"

#define HUD_DROPS_NORMAL_SCALE 0.3f
#define HUD_DROPS_WATER_MIN    0.1f

int atmos_hud_region()
{
    return (xmaterial >= 0.625f) ? 2 : (xmaterial >= 0.375f) ? 1 : 0;
}

float atmos_hud_ms(int r)
{
    return 1.225806f + r * 0.043011f;
}

float atmos_hud_metal_gloss(int r)
{
    float id = 1.20f + r * HUD_MAT_SCALE;
    return pow(saturate(HUD_METALGLOSS_THRESHOLD / (id * HUD_METALGLOSS_SCALE)), 1.0f / HUD_METALGLOSS_POW);
}

void atmos_hud_wet(float base_gloss, float add_gloss, float drop_cov, out float gloss, out float ms)
{
    int  r_base = atmos_hud_region();
    bool water  = (r_base == 2) && (drop_cov > HUD_DROPS_WATER_MIN);
    int  r      = water ? 1 : r_base;

    gloss = base_gloss + add_gloss;

    float t_raw = clamp(xmaterial * 4.0f - 0.5f, 0.0f, 3.99f);
    float t_eff = (r == 1 && t_raw >= 2.0f) ? 1.0f : t_raw;
    float t_enc = round(t_eff * 0.25f * 63.0f) * (4.0f / 63.0f);
    int   seg   = clamp((int)t_enc, 0, 3);
    int   rA    = seg;
    int   rB    = (seg + 1) & 3;
    float f     = saturate(t_enc - (float)seg);
    float sA    = (rA == 0) ? 28.0f : (rA == 1) ? 29.0f : 30.0f;
    float sB    = (rB == 0) ? 28.0f : (rB == 1) ? 29.0f : 30.0f;
    float id_ex = 1.20f + (lerp(sA, sB, f) - 28.0f) * HUD_MAT_SCALE;
    float sc_ex = id_ex * HUD_METALGLOSS_SCALE;
    float g_cap = max(pow(saturate(HUD_METALGLOSS_THRESHOLD / sc_ex), 1.0f / HUD_METALGLOSS_POW) - 3.0f / 255.0f, 0.0f);
    if (water)
    {
        gloss = min(gloss, g_cap);
    }
    else
    {
        float m_dry   = saturate((pow(saturate(base_gloss), HUD_METALGLOSS_POW) * sc_ex - HUD_METALGLOSS_THRESHOLD) / max(METALNESS_SOFTNESS, 1e-4f));
        float add_eff = add_gloss * lerp(1.0f, 0.30f, m_dry * (1.0f - saturate(drop_cov * 2.0f)));
        float g_wet   = base_gloss + add_eff;
        gloss = lerp(min(g_wet, max(g_cap, base_gloss)), g_wet, m_dry);
    }

    ms = atmos_hud_ms(r);
}

float3 atmos_hud_raindrops(Texture2D tex, float3 p, out float2 duv_x, out float2 duv_y)
{
    float3 d1 = ddx(p), d2 = ddy(p);
    float3 n  = abs(normalize(cross(d1, d2)));
    int3   ma = (n.x > n.y && n.x > n.z) ? int3(0, 1, 2) : (n.y > n.z) ? int3(1, 2, 0) : int3(2, 0, 1);
    float  sz = ssfx_hud_drops_2.y;
    duv_x = float2(d1[ma.y], d1[ma.z]) * sz;
    duv_y = float2(d2[ma.y], d2[ma.z]) * sz;
    float2 uv = float2(p[ma.y], p[ma.z]) * sz;
    float4 L0 = tex.SampleGrad(smp_base, uv * 15.0f, duv_x * 15.0f, duv_y * 15.0f);
    float4 L1 = tex.SampleGrad(smp_base, (uv + float2(0.23f, 0.46f)) * 8.0f, duv_x * 8.0f, duv_y * 8.0f);
    float  w  = pow(n[ma.x], 5);
    float3 r  = ssfx_process_drops(L0, 0.2f, w) + ssfx_process_drops(L1, 0.1f, w);
    r.xy = clamp(r.xy, -1.0f, 1.0f);
    return r;
}

float3 atmos_hud_drop_normal(float3 Ns, float3 Ng, float3 Pv, float2 duv_x, float2 duv_y, float2 dn, float k)
{
    float2 s   = dn * k;
    float3 dp1 = ddx(Pv), dp2 = ddy(Pv);
    float3 c2  = cross(dp2, Ng), c1 = cross(Ng, dp1);
    float3 T   = c2 * duv_x.x + c1 * duv_y.x;
    float3 B   = c2 * duv_x.y + c1 * duv_y.y;
    float3 g   = (s.x * T + s.y * B) * rsqrt(max(max(dot(T, T), dot(B, B)), 1e-30f));
    return normalize(Ns + g - Ns * dot(g, Ns));
}

float atmos_hud_film(float up)
{
    return (0.13f + 0.025f * saturate(rain_params.x)) * saturate(ssfx_hud_drops_1.y) * HUD_WET_GLOSS * lerp(WET_SIDE_FLOOR, 1.0f, saturate(up * 1.5f));
}

#endif
