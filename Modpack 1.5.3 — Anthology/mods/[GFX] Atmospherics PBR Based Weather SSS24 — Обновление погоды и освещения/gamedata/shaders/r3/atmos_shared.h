#ifndef ATMOS_SHARED_H
#define ATMOS_SHARED_H

#define FLORA_ROUGH_WET        0.32f
#define PBR_GRASS_CANOPY_ROUGH 0.425f
#define TERRAIN_POM_VIEW_BIAS  0.25f
#define ATMOS_MAT_PBR_GRASS    -0.54f
#define ATMOS_MAT_SKINNED      -0.7f
#define ATMOS_CUBE_LEVEL       1.75f
#define ATMOS_REFL_LEVEL       1.0f
#define ATMOS_BNC_GROUND       float3(0.118f, 0.110f, 0.083f)
float atmos_grass_tag(float ao)     { return ATMOS_MAT_PBR_GRASS + 0.01f * (saturate(ao) - 0.5f); }
float atmos_grass_tag_ao(float tag) { return saturate((tag - ATMOS_MAT_PBR_GRASS) * 100.0f + 0.5f); }

float atmos_grass_resolved(float depth)
{
    float pixel = abs(depth) * max(abs(pos_decompression_params.z), abs(pos_decompression_params.w));
    float blade = 0.2f / max(pixel, 1e-6f);
    return 1.0f - smoothstep(0.0f, 1.0f, log2(max(blade, 1e-6f)) / log2(0.2f));
}

uniform float4 m_hud_params;

#define ATMOS_HS_LOG_LO -5.0f
#define ATMOS_HS_LOG_HI  1.5f
static float g_atmos_hs = -1.0f;

float atmos_hud_view_scale_est()
{
    float fov = (m_hud_params.z > 0.0f) ? m_hud_params.z : 0.45f;
    return tan(radians(fov * 83.0f) * 0.5f) / abs(pos_decompression_params.y);
}

float atmos_hud_view_scale()
{
    return (g_atmos_hs > 0.0f) ? g_atmos_hs : atmos_hud_view_scale_est();
}

float atmos_hud_view_scale_min()
{
    return tan(radians(0.15f * 83.0f) * 0.5f) / abs(pos_decompression_params.y);
}

bool atmos_hud_light(float z, float range)
{
    return z > 0.0f && z < 1.0f && range < 1.5f;
}

bool atmos_is_hud_id(float id)
{
    return abs(abs(id) - 1.0f) <= 0.05f;
}

float atmos_skinned_tag(float4 vel_curr)
{
    return (vel_curr.z < -0.5f && vel_curr.z > -1.5f) ? ATMOS_MAT_SKINNED : 0.0f;
}

bool atmos_is_tree_trunk(float4 vel_curr)
{
    return (vel_curr.z < -1.5f);
}

bool atmos_is_skinned_tag(float id)
{
    return abs(id - ATMOS_MAT_SKINNED) < 0.05f;
}


float atmos_lod_grass_spec(float dist, float ndotv, bool is_pbr, float rain_wet)
{
    if (is_pbr)
        return 1.0f;
    float w = smoothstep(20.0f, 100.0f, dist) * (1.0f - saturate(rain_wet) * 0.5f);
    return lerp(1.0f, saturate(ndotv * 2.0f), 0.4f * w);
}

#endif
