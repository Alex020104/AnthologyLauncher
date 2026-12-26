#ifndef PBR_TERRAIN_PSEUDO_H
#define PBR_TERRAIN_PSEUDO_H

#define TERRAIN_ROUGH_DRY 0.88f
#define TERRAIN_ROUGH_WET 0.45f
#define TERRAIN_ROUGH_MIN 0.45f
#define TERRAIN_ALBEDO_BOOST 0.1f
#define TERRAIN_PUDDLE_GLOSS_LO 0.45f
#define TERRAIN_PUDDLE_GLOSS_HI 0.8f
#define TERRAIN_GLOSS_REMAP 0.447f

float3 terrain_pseudo_albedo(float3 albedo)
{
    float3 blend = lerp(0.5, 1.0 - dot(albedo, LUMINANCE_VECTOR), TERRAIN_ALBEDO_BOOST);
    return (blend <= 0.5)
            ? albedo - (1.0 - 2.0 * blend) * albedo * (1.0 - albedo)
            : albedo + (2.0 * blend - 1.0) * (sqrt(albedo) - albedo);
}

float terrain_pseudo_rough(float gloss)
{
    return clamp(lerp(TERRAIN_ROUGH_DRY, TERRAIN_ROUGH_WET, saturate(gloss)), TERRAIN_ROUGH_MIN, 1.0f);
}

uint terrain_half_lsb(uint h, uint bits, uint n)
{
    uint m  = (1u << n) - 1u;
    uint a  = clamp(h & 0x7FFFu, 0x0400u, 0x7BFFu);
    uint lo = (a & ~m) | (bits & m);
    lo      = (lo > a) ? lo - (m + 1u) : lo;
    uint hi = lo + m + 1u;
    bool use_lo = (hi > 0x7BFFu) || (lo >= 0x0400u && (a - lo) <= (hi - a));
    return (h & 0x8000u) | (use_lo ? lo : hi);
}

uint terrain_puddle_span(uint a)
{
    return (uint)clamp(13 - (int)(a >> 10), 1, 4);
}

float terrain_puddle_load(float2 n)
{
    uint a = f32tof16(n.x) & 0x7FFFu;
    uint m = (1u << terrain_puddle_span(a)) - 1u;
    return (float)(a & m) / (float)m;
}

float terrain_puddle_put(float x, float water, float noise, out bool full)
{
    uint h   = f32tof16(x);
    uint a   = clamp(h & 0x7FFFu, 0x0400u, 0x7BFFu);
    uint e   = a >> 10;
    uint m   = (1u << terrain_puddle_span(a)) - 1u;
    uint lim_lo = (e <= 9u) ? 0x0400u : (e << 10);
    uint lim_hi = (e <= 9u) ? 0x27FFu : min((e << 10) | 0x03FFu, 0x7BFFu);
    uint q   = min((uint)floor(saturate(water) * (float)m + saturate(noise) * 0.998f + 0.001f), m);
    uint lo  = (a & ~m) | q;
    lo       = (lo > a) ? lo - (m + 1u) : lo;
    uint hi  = lo + m + 1u;
    bool use_lo = (hi > lim_hi) || (lo >= lim_lo && (a - lo) <= (hi - a));
    full = (q == m);
    return f16tof32((h & 0x8000u) | (use_lo ? lo : hi));
}

float2 terrain_bits_store(float2 n, float water, float noise, uint share)
{
    bool full;
    n.x = terrain_puddle_put(n.x, water, noise, full);
    if (!full)
        n.y = f16tof32(terrain_half_lsb(f32tof16(n.y), min(share, 7u), 3u));
    return n;
}

float terrain_bump_share(float2 n)
{
    return (float)(f32tof16(n.y) & 7u) / 7.0f;
}

#endif
