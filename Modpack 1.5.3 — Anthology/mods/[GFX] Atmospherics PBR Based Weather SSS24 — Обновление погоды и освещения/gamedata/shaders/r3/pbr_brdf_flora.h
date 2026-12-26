#include "atmos_shared.h"
#include "atmos_pflora_v2.h"

#define FLORA_ROUGH_DRY 0.82f
#define FLORA_ROUGH_MIN 0.32f
#define FLORA_F0 0.03f
#define FLORA_F0_WET 0.027f

#define MAT_FLORA_SENTINEL   1.182796f
#define MAT_FLORA_SENTINEL_E 0.030f

#ifndef WATER_RE
#define WATER_RE           0.0659f
#define WATER_RI           0.4719f
#endif

#define FLORA_WET_ABSORB 0.25f
#define FLORA_ALBEDO_BOOST 0.0f
#define PBR_FLORA_WET_DARKEN 0.0f


#define PBR_FLORA_TRANSMIT_SPLIT 0.0f

static float g_flora_lad = 0.35f;
#define FLORA_LAD_VERT g_flora_lad
#define FLORA_LAD_GAIN 1.0f

#define PBR_FLORA_TR 1.0f

float pflora_sss_tr(float cap)
{
    return clamp(ssfx_florafixes_2.x, 0.0f, cap);
}
float atmos_leaf_resolved(float depth)
{
    float pixel = abs(depth) * max(abs(pos_decompression_params.z), abs(pos_decompression_params.w));
    float px    = 0.10f / max(pixel, 1e-6f);
    return 1.0f - smoothstep(0.0f, 1.0f, log2(max(px, 1e-6f)) / log2(0.2f));
}

#define FLORA_LEAF_SUN 0.55f
#define FLORA_GLINT_DIST 15.0f

float3 flora_phase_bilambert(float3 rho, float3 tau, float cb)
{
    cb = clamp(cb, -1.0f, 1.0f);
    float b = acos(cb);
    float a = (sqrt(saturate(1.0f - cb * cb)) - b * cb) / (3.0f * 3.14159265f);
    return rho * a + tau * (a + cb / 3.0f);
}

float flora_lad_G(float cos_elev)
{
    return lerp(0.5f, 0.63661977f * cos_elev, FLORA_LAD_VERT);
}

float flora_leaf_nv(float3 V)
{
    float vy = saturate(abs(V.y));
    return max(lerp(2.0f / 3.0f, 0.78539816f * sqrt(saturate(1.0f - vy * vy)), FLORA_LAD_VERT), 0.05f);
}

bool atmos_flora_pbr(float material_ID)
{
    return abs(material_ID / 1.333333f * 31.0f - 28.0f) < 0.25f;
}

uint flora_code(float4 alb_gloss)
{
    uint3 k = (uint3)round(saturate(alb_gloss.rgb) * 255.0f);
    return (k.r & 3u) | ((k.g & 3u) << 2) | ((k.b & 3u) << 4);
}

float flora_sss_mask(float4 alb_gloss, float material_ID)
{
    if (!atmos_flora_pbr(material_ID))
        return 1.0f;
    return (float)(flora_code(alb_gloss) & 31u) / 31.0f;
}

float flora_leaf_w(float4 alb_gloss, float material_ID)
{
    if (!atmos_flora_pbr(material_ID))
        return 1.0f;
    uint c = flora_code(alb_gloss);
    return (c & 32u) ? 1.0f : saturate((float)(c & 31u) * 0.25f);
}

bool flora_is_grass(float4 alb_gloss, float material_ID)
{
    return atmos_flora_pbr(material_ID) && (flora_code(alb_gloss) & 32u) != 0u;
}

float grass_layer_rough(float rough)
{
    float a_b = rough * rough;
    float a_c = PBR_GRASS_CANOPY_ROUGH * PBR_GRASS_CANOPY_ROUGH;
    return sqrt(min(sqrt(a_b * a_b + a_c * a_c), 1.0f));
}

float grass_sheen_k(float rough)
{
    float a = rough * rough;
    return exp(-3.977f * pow(max(a, 1e-4f), 1.530f));
}

float grass_sheen_D(float nDotH, float k)
{
    float s2 = saturate(1.0f - nDotH * nDotH);
    return (2.0f + k) / (2.0f * PI) * pow(max(s2, 1e-8f), 0.5f * k);
}

float grass_sheen_V(float nDotL, float nDotV)
{
    return 1.0f / max(4.0f * (nDotL + nDotV - nDotL * nDotV), 1e-4f);
}

float grass_sheen_Ea(float nv, float k)
{
    float x = sqrt(saturate(nv));
    return (+0.48860 + x * (-0.29332 + x * (+0.04390 + x * +0.00857)))
         + k * (+0.18318 + x * (-0.25984 + x * -0.04997))
         + k * k * (-0.03036 + x * +0.05098);
}

float grass_sheen_Eb(float nv, float k)
{
    float x = sqrt(saturate(nv));
    return (+0.02906 + x * (-0.06585 + x * (+0.04447 + x * -0.00772)))
         + k * (-0.00112 + x * (-0.00464 + x * +0.00613))
         + k * k * (+0.00072 + x * -0.00067);
}

float flora_grass_canopy_ao(float4 alb_gloss)
{
    return (float)((uint)round(saturate(alb_gloss.a) * 255.0f) & 3u) / 3.0f;
}

float grass_hotspot(float cos_g)
{
    float t = sqrt(saturate((1.0f - cos_g) / max(1.0f + cos_g, 1e-4f)));
    return 1.0f / (1.0f + t / 0.15f);
}

float3 flora_calc_albedo(float4 alb_gloss, float material_ID)
{
    float3 albedo = alb_gloss.rgb;
    bool   pbr    = atmos_flora_pbr(material_ID);

    if (!pbr && FLORA_ALBEDO_BOOST != 0.0f)
        albedo = calc_albedo_boost(albedo, 0.0f, FLORA_ALBEDO_BOOST, 1.0f);

    albedo = saturate(SRGBToLinear(max(albedo, 0.0f)));

    float3 albedo_wet = (1.0f - WATER_RE) * (1.0f - WATER_RI) * albedo / (1.0f - WATER_RI * albedo);
    return lerp(albedo, albedo_wet, saturate(rain_params.y) * (pbr ? PBR_FLORA_WET_DARKEN : FLORA_WET_ABSORB));
}

float3 flora_calc_specular(float4 alb_gloss, float material_ID)
{
    return lerp(FLORA_F0, FLORA_F0_WET, saturate(rain_params.y)).xxx;
}

float flora_calc_rough(float4 alb_gloss, float material_ID)
{
    bool kp_pbr = atmos_flora_pbr(material_ID);
    g_f90_kill_pow_d = kp_pbr ? 0.0f : 0.50f;
    g_f90_kill_pow_a = kp_pbr ? 0.0f : 0.50f;

    float gloss = saturate(alb_gloss.a);
    if (kp_pbr)
        return max(1.0f - gloss, 0.03f);
    float3 cs    = saturate(alb_gloss.rgb);
    float  cm    = max(cs.r, max(cs.g, cs.b));
    float  cn    = min(cs.r, min(cs.g, cs.b));
    float  ch    = (cm > 1e-4f) ? ((cm - cn) / cm) : 0.0f;
    float  r_dry = clamp(FLORA_ROUGH_DRY + lerp(0.03f, -0.04f, smoothstep(0.10f, 0.45f, ch)), 0.45f, 0.98f);
    return clamp(lerp(r_dry, FLORA_ROUGH_WET, gloss), FLORA_ROUGH_MIN, 1.0f);
}