#ifndef PBR_BRDF_TERRAIN_H
#define PBR_BRDF_TERRAIN_H

#define MAT_TERRAIN_SENTINEL   1.311828f
#define MAT_TERRAIN_SENTINEL_E 0.030f

#define SSFX_IS_TERRAIN(x) \
    ( abs((x) - MAT_TERRAIN_SENTINEL) <= MAT_TERRAIN_SENTINEL_E )

#include "pbr_terrain_pseudo.h"

#define TERRAIN_F0_DRY 0.03f
#define TERRAIN_F0_WET 0.025f
#define TERRAIN_F0_WATER 0.02f

#ifndef WATER_RE
#define WATER_RE           0.0659f
#define WATER_RI           0.4719f
#endif

#define TERRAIN_WET_ABSORB 1.0f
#define TERRAIN_PUDDLE_ABSORB 1.0f

#define TERRAIN_PUDDLE_WATER_ROUGH 0.08f

#define TERRAIN_PBR_WET_KEEP 0.1f
#define TERRAIN_PBR_WET_ROUGH_MIN 0.15f
#define TERRAIN_PBR_WET_BUMP 1.0f

bool terrain_is_pbr(float material_ID)
{
    return abs(material_ID / 1.333333f * 31.0f - 30.0f) < 0.25f;
}

float terrain_puddle(float4 alb_gloss, float material_ID)
{
    if (terrain_is_pbr(material_ID))
        return terrain_puddle_load(g_atmos_gbuf_n);
    return saturate((alb_gloss.a - TERRAIN_PUDDLE_GLOSS_LO) / (TERRAIN_PUDDLE_GLOSS_HI - TERRAIN_PUDDLE_GLOSS_LO));
}

float terrain_ground_rough(float4 alb_gloss, float material_ID)
{
    if (terrain_is_pbr(material_ID))
        return clamp(1.0f - saturate(alb_gloss.a), 0.03f, 1.0f);
    float a  = min(alb_gloss.a, TERRAIN_PUDDLE_GLOSS_LO);
    if (alb_gloss.a < TERRAIN_PUDDLE_GLOSS_LO)
        a = saturate(a / TERRAIN_GLOSS_REMAP);
    float r  = terrain_pseudo_rough(a);
    float wt = saturate(rain_params.y) * smoothstep(0.25f, 0.44f, a);
    return clamp(lerp(r, min(r, 0.45f), wt), min(r, 0.45f), 1.0f);
}

static float g_terrain_nv = 1.0f;

float3 terrain_calc_albedo(float4 alb_gloss, float material_ID)
{
    float3 albedo = alb_gloss.rgb;

    if (!terrain_is_pbr(material_ID))
        albedo = terrain_pseudo_albedo(albedo);

    albedo = saturate(SRGBToLinear(albedo));

    float  wet        = saturate(rain_params.y);
    float  puddle     = terrain_puddle(alb_gloss, material_ID);
    float3 albedo_wet = (1.0f - WATER_RE) * (1.0f - WATER_RI) * albedo / (1.0f - WATER_RI * albedo);

    float  darken_amt = lerp(wet * TERRAIN_WET_ABSORB, TERRAIN_PUDDLE_ABSORB, puddle);
    albedo = lerp(albedo, albedo_wet, darken_amt);

    float sin2_t = (1.0f - g_terrain_nv * g_terrain_nv) / (1.333f * 1.333f);
    float path   = rsqrt(max(1.0f - sin2_t, 1e-3f));
    albedo *= lerp(1.0f, exp(1.0f - path), puddle);

    albedo = max(albedo, puddle * float3(0.018f, 0.016f, 0.013f));

    return albedo;
}

float3 terrain_calc_specular(float4 alb_gloss, float material_ID)
{
    float wet    = saturate(rain_params.y);
    float puddle = terrain_puddle(alb_gloss, material_ID);

    return lerp(lerp(TERRAIN_F0_DRY, TERRAIN_F0_WET, wet), TERRAIN_F0_WATER, puddle).xxx;
}

float terrain_calc_rough(float4 alb_gloss, float material_ID)
{
    float tkp = terrain_is_pbr(material_ID) ? 0.0f : F90_ROUGH_KILL_POW;
    g_f90_kill_pow_d = tkp;
    g_f90_kill_pow_a = tkp;
    float puddle = terrain_puddle(alb_gloss, material_ID);
    float rough  = terrain_ground_rough(alb_gloss, material_ID);
    float a_g = rough * rough;
    float a_w = TERRAIN_PUDDLE_WATER_ROUGH * TERRAIN_PUDDLE_WATER_ROUGH;
    return sqrt(sqrt(lerp(a_g * a_g, a_w * a_w, puddle)));
}

#endif