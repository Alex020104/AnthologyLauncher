#ifndef PBR_SKIN_H
#define PBR_SKIN_H

#define SKIN_TINT_G 0.6f
#define SKIN_TINT_B 0.5f
#define SKIN_TRANS 0.2f
#define SKIN_DIFFUSE_SCALE 0.713825f
#define SKIN_TRANS_POWER 8.5f
#define SKIN_TRANS_VIEW 0.835f
#define SKIN_AMB 0.5f
#define SKIN_BLUR_MM 2.5f
#define SKIN_HUD_SCALE 0.2f

static float3 g_skin_light = 0.0f;

float3 skin_spread()
{
    return float3(1.0f, SKIN_TINT_G, SKIN_TINT_B);
}

float3 skin_direct(float3 N, float3 V, float3 L, float3 albedo, float skin, float transl, float diffuse_scale)
{
    float3 Lt   = normalize(L + N * 0.3f);
    float  lobe = pow(saturate(dot(V, -Lt)), SKIN_TRANS_POWER);
    float  back = saturate(-dot(N, L)) * lerp(1.0f, lobe, SKIN_TRANS_VIEW);

    return albedo * (back * (SKIN_TRANS * transl) * skin_spread()) * (skin * diffuse_scale);
}

float3 skin_trans_share(float skin, float transl, float diffuse_scale)
{
    float k = (1.0f - SKIN_TRANS_VIEW) + SKIN_TRANS_VIEW * 0.9686f / (SKIN_TRANS_POWER + 1.394f);
    return saturate(SKIN_TRANS * transl * skin_spread() * (skin * diffuse_scale) * k);
}

float3 skin_ambient(float3 env_front, float3 env_back, float skin)
{
    float3 k = saturate(skin * SKIN_AMB * skin_spread());
    return lerp(env_front, 0.5f * (env_front + env_back), k);
}

#endif
