#ifndef ATMOS_PFLORA_V2_H
#define ATMOS_PFLORA_V2_H

// Clean-Slate v2 Pseudo-PBR Flora Production Helpers (Zero Shader Bus / Zero Debug Views).
// Real PBR flora (atmos_flora_pbr() / atmos_hud_pbr() == true) is 100% untouched.

float2 atmos_v2_self_norm_bump(float2 n_xy, float rain_wet)
{
    float n_len = length(n_xy);
    float gain  = (2.90f / (1.0f + 3.00f * n_len)) * lerp(1.0f, 1.35f, saturate(rain_wet));
    return n_xy * gain;
}

float3 atmos_v2_crown_dome(float3 n_sph, float3 up_v, float height_m)
{
    float  tall_t = smoothstep(2.5f, 6.5f, height_m);
    float3 n_low  = n_sph + (up_v - n_sph) * 0.695f;
    float  l2     = dot(n_low, n_low);
    n_low         = (l2 > 1e-8f) ? (n_low * rsqrt(l2)) : up_v;

    float  ny     = dot(n_sph, up_v);
    float3 n_horz = n_sph - up_v * ny;
    float  h_len  = length(n_horz);
    float3 h_dir  = (h_len > 1e-4f) ? (n_horz / h_len) : float3(0.0f, 0.0f, 0.0f);
    float  h_w    = smoothstep(0.02f, 0.18f, h_len);
    float3 n_tall = h_dir * h_w + up_v * 0.35f;
    float  t2     = dot(n_tall, n_tall);
    n_tall        = (t2 > 1e-8f) ? (n_tall * rsqrt(t2)) : up_v;

    float3 n_out  = lerp(n_low, n_tall, tall_t);
    float  o2     = dot(n_out, n_out);
    return (o2 > 1e-8f) ? (n_out * rsqrt(o2)) : up_v;
}

// Albedo-inferred micro-specular occlusion (baked strength = 0.60, dark-cavity grass/sapling floor = 0.20, tree floor = 0.22).
float atmos_v2_ao_tex(float3 alb_srgb, float rain_wet, bool is_grass)
{
    float3 c_s   = saturate(alb_srgb);
    float3 c_lin = c_s * c_s;
    float  lin_y = dot(c_lin, float3(0.2126f, 0.7152f, 0.0722f));
    float  lo_fl = is_grass ? 0.20f : 0.22f;
    float  lo_y  = is_grass ? 0.0015f : 0.002f;
    float  hi_y  = is_grass ? 0.015f : 0.024f;
    float  ao_t  = lerp(lo_fl, 1.0f, smoothstep(lo_y, hi_y, lin_y));
    ao_t         = lerp(ao_t, 1.0f, saturate(rain_wet) * 0.35f);
    return lerp(1.0f, ao_t, 0.60f);
}

// Chroma & luminance-based translucency estimate [0.45..1.00] for 4-bit G-buffer payload.
float atmos_v2_est_transl(float3 alb_srgb)
{
    float3 c_s    = saturate(alb_srgb);
    float  c_max  = max(c_s.r, max(c_s.g, c_s.b));
    float  c_min  = min(c_s.r, min(c_s.g, c_s.b));
    float  chroma = (c_max > 1e-4f) ? ((c_max - c_min) / c_max) : 0.0f;
    float  luma   = dot(c_s, float3(0.299f, 0.587f, 0.114f));
    return saturate(0.45f + 0.55f * smoothstep(0.05f, 0.24f, luma) * lerp(0.65f, 1.10f, smoothstep(0.08f, 0.38f, chroma)));
}

float atmos_set_bit5(float b)
{
    int q = (int)round(saturate(b) * 255.0f);
    if ((q & 2) == 0)
        q += (q <= 1) ? 2 : (((q & 1) != 0) ? 1 : -1);
    return (float)q / 255.0f;
}

float atmos_clear_bit5(float b)
{
    int q = (int)round(saturate(b) * 255.0f);
    if ((q & 2) != 0)
        q += (q >= 254) ? -2 : (((q & 1) != 0) ? 1 : -1);
    return (float)q / 255.0f;
}

float atmos_encode_2lsb(float v, int bits2)
{
    int q   = (int)round(saturate(v) * 255.0f);
    int cur = q & 3;
    int d   = bits2 - cur;
    if (d > 2)  d -= 4;
    if (d < -2) d += 4;
    int r   = q + d;
    if (r < 0)   r += 4;
    if (r > 255) r -= 4;
    return (float)r / 255.0f;
}

#define ATMOS_V2_GLINT_REF 1.2341215f

float atmos_v2_glint_tilt(float3 n_base, float3 up_v, float height_m)
{
    float ramp = saturate(smoothstep(2.5f, 6.5f, height_m) * 6.0f);
    float th   = acos(clamp(dot(n_base, up_v), -1.0f, 1.0f));
    return saturate(th / ATMOS_V2_GLINT_REF) * ramp;
}

float atmos_v2_glint_code(float tilt, float2 uv)
{
    float2 cell = floor(uv * 1024.0f);
    float  dth  = frac(sin(dot(cell, float2(12.9898f, 78.233f))) * 43758.5453f);
    return min(floor(saturate(tilt) * 3.0f + dth), 3.0f);
}

float3 atmos_encode_pflora_v2t(float3 rgb, float transl, float tilt_code)
{
    int q3 = (int)round(saturate((transl - 0.45f) / 0.55f) * 7.0f);
    int tq = (int)clamp(tilt_code, 0.0f, 3.0f);
    rgb.r  = atmos_encode_2lsb(rgb.r, q3 & 3);
    rgb.g  = atmos_encode_2lsb(rgb.g, ((q3 >> 2) & 1) | ((tq & 1) << 1));
    rgb.b  = atmos_encode_2lsb(rgb.b, (tq >> 1) & 1);
    return rgb;
}

float3 atmos_encode_pflora_v2(float3 rgb, bool is_grass, float transl)
{
    if (!is_grass)
        return atmos_encode_pflora_v2t(rgb, transl, 0.0f);
    rgb.b  = atmos_set_bit5(rgb.b);
    int q4 = (int)round(saturate(transl) * 15.0f);
    rgb.r  = atmos_encode_2lsb(rgb.r, q4 & 3);
    rgb.g  = atmos_encode_2lsb(rgb.g, (q4 >> 2) & 3);
    return rgb;
}

float atmos_v2_decode_transl(float4 alb_gloss)
{
    uint kr = (uint)round(saturate(alb_gloss.r) * 255.0f) & 3u;
    uint kg = (uint)round(saturate(alb_gloss.g) * 255.0f) & 3u;
    uint kb = (uint)round(saturate(alb_gloss.b) * 255.0f) & 3u;
    if ((kb & 2u) == 0u)
        return 0.45f + (float)(kr | ((kg & 1u) << 2)) * (0.55f / 7.0f);
    return (float)(kr | (kg << 2)) * (1.0f / 15.0f);
}

float atmos_v2_decode_tilt(float4 alb_gloss)
{
    uint kg = (uint)round(saturate(alb_gloss.g) * 255.0f) & 3u;
    uint kb = (uint)round(saturate(alb_gloss.b) * 255.0f) & 3u;
    return (float)((kg >> 1) | ((kb & 1u) << 1)) * (1.0f / 3.0f);
}

#endif
