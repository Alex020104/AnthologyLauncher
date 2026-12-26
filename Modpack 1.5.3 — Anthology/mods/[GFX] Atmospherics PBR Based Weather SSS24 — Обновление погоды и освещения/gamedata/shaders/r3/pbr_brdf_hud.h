#ifndef PBR_BRDF_HUD_H
#define PBR_BRDF_HUD_H

#include "atmos_shared.h"
#include "atmos_pbr_code.h"

#define HUD_OREN_ROUGH_LO 0.9f
#define HUD_BLIN_ROUGH_LO 0.8f
#define HUD_PHONG_ROUGH_LO 0.7f
#define HUD_OREN_ROUGH_HI 0.375f
#define HUD_BLIN_ROUGH_HI 0.22f
#define HUD_PHONG_ROUGH_HI 0.21f
#define HUD_OREN_ROUGH_MIN 0.4f
#define HUD_BLIN_ROUGH_MIN 0.245f
#define HUD_PHONG_ROUGH_MIN 0.235f

#define HUD_DARK_METAL_LUM 0.065f
#define HUD_METAL_F0_MIN 0.024f

inline float get_hud_slot(float material_ID)
{
    return round((material_ID / 1.333333f) * 31.0f);
}

float3 hud_metal_f0(float3 albedo_lin)
{
    float3 f   = apply_metal_f0(albedo_lin, HUD_METAL_F0_GAIN);
    float  lum = max(dot(f, LUMINANCE_VECTOR), 1e-4f);
    f *= (lum < HUD_METAL_F0_MIN) ? (HUD_METAL_F0_MIN / lum) : 1.0f;
    return saturate(f / max(max(f.r, max(f.g, f.b)), 1.0f));
}

bool hud_mtl_encoded(float material_ID)
{
    return abs(material_ID / 1.333333f * 31.0f - 1.0f) < 0.25f;
}

bool hud_mtl_pbr(float material_ID)
{
    return abs(material_ID / 1.333333f * 31.0f) < 0.25f;
}

bool atmos_is_hud_mtl(float material_ID)
{
    return (material_ID > 1.2688f) || hud_mtl_encoded(material_ID) || hud_mtl_pbr(material_ID);
}

float hud_mtl_code(float4 alb_gloss)
{
    uint3 k = (uint3)round(saturate(alb_gloss.rgb) * 255.0f);
    uint code = (k.r & 3u) | ((k.g & 3u) << 2) | ((k.b & 3u) << 4);
    return (float)code / 63.0f;
}

float hud_mtl_t(float4 alb_gloss)
{
    return hud_mtl_code(alb_gloss) * 4.0f;
}

#define HUD_PBR_ROUGH_MIN 0.03f
#define HUD_PBR_F0 0.04f

void hud_slot_decode(float material_ID, float4 alb_gloss, out int rA, out int rB, out float f)
{
    f = 0.0f;
    if (hud_mtl_encoded(material_ID))
    {
        float t = hud_mtl_t(alb_gloss);
        int seg = clamp((int)t, 0, 3);
        rA = seg;
        rB = (seg + 1) & 3;
        f  = saturate(t - (float)seg);
        return;
    }
    else
    {
        float slot = get_hud_slot(material_ID);
        rA = (slot <= 28.0f) ? 0 : (slot <= 29.0f) ? 1 : 3;
    }
    rB = rA;
}

float2 hud_rough_range(int r)
{
    return (r == 0) ? float2(HUD_OREN_ROUGH_LO,  HUD_OREN_ROUGH_HI)
         : (r == 1) ? float2(HUD_BLIN_ROUGH_LO,  HUD_BLIN_ROUGH_HI)
         :            float2(HUD_PHONG_ROUGH_LO, HUD_PHONG_ROUGH_HI);
}

float hud_rough_floor(int r)
{
    return (r == 0) ? HUD_OREN_ROUGH_MIN : (r == 1) ? HUD_BLIN_ROUGH_MIN : HUD_PHONG_ROUGH_MIN;
}

float hud_f0_base(int r)
{
    return (r == 0) ? 0.02f
         : (r == 1) ? BLIN_F0
         :            0.04f;
}

float hud_boost_scale(int r)
{
    return (r == 1) ? HUD_BLIN_ALBEDO_BOOST_SCALE : 1.0f;
}

float hud_forced_metal(int r)
{
    return (r == 3) ? HUD_FORCE_METAL : 0.0f;
}

float hud_gate_slot(int r)
{
    return (r == 0) ? 28.0f : (r == 1) ? 29.0f : 30.0f;
}

MatParams hud_calc_pbr(float4 alb_gloss, float material_ID)
{
    float metal = atmos_pbr_metal(alb_gloss);
    g_f90_kill_pow_d = 0.0f;
    g_f90_kill_pow_a = 0.0f;

    float3 albedo = SRGBToLinear(saturate(alb_gloss.rgb));
    MatParams P;
    P.albedo    = saturate(albedo);
    P.specular  = saturate(lerp(HUD_PBR_F0.xxx, albedo, metal));
    P.rough     = clamp(1.0f - saturate(alb_gloss.a), HUD_PBR_ROUGH_MIN, 1.0f);
    P.metalness = metal;
    return P;
}

MatParams hud_calc_all(float4 alb_gloss, float material_ID)
{
    if (hud_mtl_pbr(material_ID))
        return hud_calc_pbr(alb_gloss, material_ID);

    int   sA, sB;
    float f;
    hud_slot_decode(material_ID, alb_gloss, sA, sB, f);
    float slot = lerp(hud_gate_slot(sA), hud_gate_slot(sB), f);

    float metals = lerp(hud_forced_metal(sA), hud_forced_metal(sB), f);

    float stable_pseudo_id = 1.20f + ((slot - 28.0f) * HUD_MAT_SCALE);

    float metalsgloss = pow(saturate(alb_gloss.a), HUD_METALGLOSS_POW) * stable_pseudo_id * HUD_METALGLOSS_SCALE;
    metalsgloss = saturate((metalsgloss - HUD_METALGLOSS_THRESHOLD) / max(METALNESS_SOFTNESS, 1e-4f));

    float metalness = max(metalsgloss, metals);

    metalness *= saturate(dot(alb_gloss.rgb, LUMINANCE_VECTOR) / max(HUD_DARK_METAL_LUM, 1e-4f));

    g_f90_kill_pow_d = 0.0f;
    g_f90_kill_pow_a = 0.0f;

    float  hud_boost      = HUD_ALBEDO_BOOST * lerp(hud_boost_scale(sA), hud_boost_scale(sB), f);
    float3 albedo_boosted = calc_albedo_boost(alb_gloss.rgb, metalness, hud_boost, HUD_METAL_ALBEDO_BOOST_SCALE);
    float3 metal_f0       = hud_metal_f0(SRGBToLinear(albedo_boosted));

    float  f0A = hud_f0_base(sA);
    float  f0B = hud_f0_base(sB);
    float3 specular_base = lerp(f0A, f0B, f).xxx;

    float ml = dot(metal_f0, LUMINANCE_VECTOR);
    float eA = lerp(f0A, ml, hud_forced_metal(sA));
    float eB = lerp(f0B, ml, hud_forced_metal(sB));
    float rf = f * eB / max((1.0f - f) * eA + f * eB, 1e-5f);

    float gloss = saturate(alb_gloss.a);
    float2 rngA = hud_rough_range(sA);
    float2 rngB = hud_rough_range(sB);
    float rough = lerp(lerp(rngA.x, rngB.x, rf), lerp(rngA.y, rngB.y, rf), gloss);
    float rough_floor = lerp(hud_rough_floor(sA), hud_rough_floor(sB), rf);

    MatParams P;
    P.albedo    = saturate(SRGBToLinear(max(0.0f, albedo_boosted)));
    P.specular  = specular_base;
    if (metalness > 0.0f)
        P.specular = saturate(lerp(specular_base, metal_f0, metalness));
    P.rough     = clamp(rough, rough_floor, 1.0f);
    P.metalness = metalness;
    return P;
}

#endif
