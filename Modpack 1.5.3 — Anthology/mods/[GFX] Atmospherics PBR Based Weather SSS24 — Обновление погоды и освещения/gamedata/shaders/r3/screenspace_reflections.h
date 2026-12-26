/**
 * @ Version: SCREEN SPACE SHADERS - UPDATE 21
 * @ Description: SSR Ray-march
 * @ Modified time: 2026-10-16 22:33:27
 * @ Author: https://www.moddb.com/members/ascii1457
 * @ Mod: https://www.moddb.com/mods/stalker-anomaly/addons/screen-space-shaders
 */

#ifndef SSFX_SSR_QUALITY
    #define SSFX_SSR_QUALITY 0
#endif

#include "screenspace_common.h"
#include "settings_screenspace_SSR.h"

uniform float4 ssr_setup;
uniform float4 ssfx_ssr_2;
uniform float4 ssfx_is_underground;

Texture2D blue_noise;

#include "atmos_ssr_pack.h"
#define SSR_W_DECODE(x) ((x) * (x))

#define SSR_LOBE_TAPS       6
#define SSR_LOBE_SIGMA_MAX  36.0f

float3 SSR_LobeSample(float2 hit_tc, float hit_z, float3 P, float rough, float2 pix, uint iSample)
{
    float3 P_hit    = hit_z * float3(hit_tc * screen_res.xy * pos_decompression_params.zw - pos_decompression_params.xy, 1.0f);
    float  alpha    = rough * rough;
    float  sigma_px = 1.70f * alpha * length(P_hit - P) / max(hit_z * abs(pos_decompression_params.w), 1e-6f);
    sigma_px = min(sigma_px, SSR_LOBE_SIGMA_MAX);

    float3 center_srgb = SSFX_get_image(hit_tc, iSample);

    [branch]
    if (sigma_px < 0.5f)
        return center_srgb;

    float rot = 6.2831853f * frac(52.9829189f * frac(dot(pix, float2(0.06711056f, 0.00583715f))) + frac(timers.x * 37.0f) * 0.618034f);

    float3 sum  = SRGBToLinear(center_srgb) * 0.25f;
    float  wsum = 0.25f;

    [unroll]
    for (int i = 0; i < SSR_LOBE_TAPS; i++)
    {
        float  r = 2.0f * sigma_px * sqrt((i + 0.5f) / SSR_LOBE_TAPS);
        float  a = rot + i * 2.39996323f;
        float2 tap_tc = saturate(hit_tc + float2(cos(a), sin(a)) * r * screen_res.zw);

        float tap_z = SSFX_get_depth(tap_tc, iSample);
        float depth_valid = (tap_z > 1.3f) ? saturate(1.0f - abs(tap_z - hit_z) / max(0.15f * hit_z, 0.25f)) : 0.0f;

        float  w = exp(-0.5f * r * r / (sigma_px * sigma_px)) * depth_valid;
#ifndef USE_MSAA
        float3 c = s_rimage.SampleLevel(smp_rtlinear, tap_tc, 0).rgb;
#else
        float3 c = s_rimage.Load(int3(tap_tc * screen_res.xy, 0), iSample).rgb;
#endif

        sum  += SRGBToLinear(c) * w;
        wsum += w;
    }
    return LinearTosRGB(sum / max(wsum, 1e-5f));
}

float SSR_SkyOcclusion(float NdotV, float vis)
{
    return saturate(sqrt(NdotV + vis) - 1.0f + vis);
}

static const int2 q_ssr_steps[6] =
{
    int2(8,72),
    int2(16,36),
    int2(24,18),
    int2(32,5),
    int2(48,1),
    int2(64,1),
};

#define SSR_PLANE_EPS    0.05f
#define SSR_REFINE_STEPS 5
#define SSR_HIDDEN_T0    0.12f
#define SSR_HIDDEN_TREL  0.035f
#define SSR_PLANE_SLOPE  0.05f
#define SSR_FLORA_THICK  0.05f

#define SSR_EDGE_BAND    0.12f

#define SSR_COVER_LO     0.15f
#define SSR_COVER_HI     0.50f

float SSR_EdgeTruncationFade(float2 tc, float2 hit_tc, float hit_z, uint iSample)
{
    float2 d   = hit_tc - tc;
    float  len = length(d);
    if (len < 1e-4f)
        return 1.0f;
    d /= len;

    float2 to_edge = float2(d.x > 0.0f ? (1.0f - hit_tc.x) / max(d.x, 1e-4f) : hit_tc.x / max(-d.x, 1e-4f),
                            d.y > 0.0f ? (1.0f - hit_tc.y) / max(d.y, 1e-4f) : hit_tc.y / max(-d.y, 1e-4f));
    float  t_edge  = min(to_edge.x, to_edge.y);
    if (t_edge >= SSR_EDGE_BAND)
        return 1.0f;

    float  edge_z    = SSFX_get_depth(saturate(hit_tc + d * t_edge * 0.995f), iSample);
    bool   continues = (edge_z > 1.3f) && (abs(edge_z - hit_z) < max(0.15f * hit_z, 0.5f));
    return continues ? smoothstep(0.0f, SSR_EDGE_BAND, t_edge) : 1.0f;
}

bool SSR_OffPlane(float2 uv, float depth, float3 plane_p, float3 plane_n)
{
    if (dot(plane_n, plane_n) < 0.25f)
        return true;
    float3 Ps = depth * float3(uv * screen_res.xy * pos_decompression_params.zw - pos_decompression_params.xy, 1.0f);
    float3 d  = Ps - plane_p;
    return dot(d, plane_n) > SSR_PLANE_EPS + SSR_PLANE_SLOPE * length(d);
}

float4 SSFX_ssr_fast_ray(float3 ray_start_vs, float3 ray_dir_vs, float3 plane_n, float2 tc, float HudMask, inout float2 noise, out float hit_conf, uint iSample : SV_SAMPLEINDEX)
{
    hit_conf = 1.0f;
    float2 sky_tc = 0;
    float2 behind_hit = 0;

    float2 uv_noise = tc + timers.x * (ssr_setup.w > 0);
    uv_noise.x *= screen_res.x / screen_res.y;
    noise = blue_noise.Sample(smp_linear, uv_noise).x * ssr_setup.w * 0.5f * HudMask;
    noise = noise * 2.0f - 1.0f;

    float3 start_biased = ray_start_vs + plane_n * clamp(ray_start_vs.z * 0.005f, 0.002f, 0.03f);

    // Initialize Ray
    RayTrace ssr_ray = SSFX_ray_init(start_biased, ray_dir_vs, 150, q_ssr_steps[SSFX_SSR_QUALITY].x, 1.0f - noise);

    float ray_depthstart = SSFX_get_depth(ssr_ray.r_start, iSample);
    float prev_scene_z   = ray_depthstart;
    float2 ray_check     = 0;
    int   max_steps      = q_ssr_steps[SSFX_SSR_QUALITY].x;
    float alpha_step     = 1.0f / (float)max_steps;
    float alpha          = (1.0f - noise.x) * alpha_step;
    float z_prod         = ssr_ray.z_start * ssr_ray.z_end;
    bool  has_plane      = dot(plane_n, plane_n) >= 0.25f;

    [loop]
    for (int i = 0; i < max_steps; i++)
    {
        if (any(ssr_ray.r_pos < 0.0f) || any(ssr_ray.r_pos > 1.0f))
            return float4(0.0f, 0.0f, 0.0f, sky_tc.y);

        float ray_z = z_prod / lerp(ssr_ray.z_end, ssr_ray.z_start, abs(alpha));
        float ds    = SSFX_get_depth(ssr_ray.r_pos, iSample);
        ray_check   = float2(ray_z - ds, ds);

        bool NoWpnSky = ray_check.y > 1.3f;
        bool fwd_ok   = (ray_dir_vs.z <= 0.0f) || (ds >= ray_start_vs.z - 0.15f);
        ray_check.x *= (NoWpnSky && fwd_ok);

        bool need_op  = has_plane && NoWpnSky && (ray_check.x > 0.0f || (ray_depthstart - 2.0f < ray_check.y));
        bool OffPlane = !has_plane || (need_op && SSR_OffPlane(ssr_ray.r_pos, ray_check.y, ray_start_vs, plane_n));
        ray_check.x *= OffPlane;

        if (ray_check.x > 0)
        {
            float4 cur_step  = float4(ssr_ray.r_pos, ssr_ray.r_step);
            float2 lo        = ssr_ray.r_pos - ssr_ray.r_step;
            float2 hi        = ssr_ray.r_pos;
            float  a_lo      = alpha - alpha_step;
            float  a_hi      = alpha;
            float3 hit_check = float3(ray_check, 0.0f);

            float ray_z_before = prev_scene_z;
            float ray_z_after  = ray_z;
            float step_z_span  = abs(ray_z_after - ray_z_before);

            [loop]
            for (int b = 0; b < SSR_REFINE_STEPS; b++)
            {
                ssr_ray.r_pos = 0.5f * (lo + hi);
                float a_mid   = 0.5f * (a_lo + a_hi);
                float rz_m    = z_prod / lerp(ssr_ray.z_end, ssr_ray.z_start, abs(a_mid));
                float ds_m    = SSFX_get_depth(ssr_ray.r_pos, iSample);
                float3 c      = float3(rz_m - ds_m, ds_m, 0.0f);
                if (c.x > 0.0f && c.y > 1.3f && ((ray_dir_vs.z <= 0.0f) || (c.y >= ray_start_vs.z - 0.15f)) && (!has_plane || SSR_OffPlane(ssr_ray.r_pos, c.y, ray_start_vs, plane_n)))
                {
                    hi        = ssr_ray.r_pos;
                    a_hi      = a_mid;
                    hit_check = c;
                }
                else
                {
                    lo   = ssr_ray.r_pos;
                    a_lo = a_mid;
                }
            }

            bool  hit_flora = abs(gbuf_unpack_mtl(SSFX_get_position(hi, iSample).w) - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E;

            float t         = (hit_flora ? SSR_FLORA_THICK : (SSR_HIDDEN_T0 + SSR_HIDDEN_TREL * hit_check.y)) + step_z_span * 0.08f;
            float max_thick = hit_flora ? 2.5f * t : max((float)q_ssr_steps[SSFX_SSR_QUALITY].y, 1.5f + 0.08f * hit_check.y);
            if (hit_check.x <= max_thick)
            {
                hit_conf = 1.0f - smoothstep(t, 2.5f * t, hit_check.x);
                return float4(hi, hit_check.y, 0);
            }

            ssr_ray.r_pos  = cur_step.xy;
            ssr_ray.r_step = cur_step.zw;
        }
        else
        {

            if (ray_check.y <= SKY_EPS)
                sky_tc = ssr_ray.r_pos;

            behind_hit = ssr_ray.r_pos;
            behind_hit *= fwd_ok && (ray_depthstart - 2.0f < ray_check.y) && NoWpnSky && OffPlane;
            prev_scene_z = ray_z;
        }

        ssr_ray.r_pos += ssr_ray.r_step;
        alpha         += alpha_step;
    }

    return float4(behind_hit, ray_check.y, sky_tc.y);
}

float4 SSFX_ssr_fast_ray(float3 ray_start_vs, float3 ray_dir_vs, float2 tc, float HudMask, inout float2 noise, uint iSample : SV_SAMPLEINDEX)
{
    float conf;
    return SSFX_ssr_fast_ray(ray_start_vs, ray_dir_vs, float3(0.0f, 0.0f, 0.0f), tc, HudMask, noise, conf, iSample);
}

float3 atmos_puddle_amb()
{
    float3 env_col_lin, amb_col_lin;
    hm_weather_colors(env_col_lin, amb_col_lin);
    float4 lo, hi;
    tonemap_linear(lo, hi, amb_col_lin, 1.0f);
    return lo.rgb;
}

float atmos_puddle_so(float3 P, float3 rv, uint iSample, out float3 first)
{
    float occ = 0.0f;
    first = 0.0f;
    [unroll] for (int i = 0; i < 6; i++)
    {
        float  dist = 0.4f * exp2((float)i);
        float3 q    = P + rv * dist;
        float4 c    = mul(m_P, float4(q, 1.0f));
        float2 uv   = c.xy / max(c.w, 1e-4f) * float2(0.5f, -0.5f) + 0.5f;
        [branch] if (q.z <= 0.2f || any(uv < 0.0f) || any(uv > 1.0f))
            break;
#ifndef USE_MSAA
        float4 sp = s_position.SampleLevel(smp_nofilter, uv, 0);
#else
        float4 sp = s_position.Load(int3(uv * screen_res.xy, 0), iSample);
#endif
        float z         = sp.z;
        bool  fwd_ok    = (rv.z <= 0.0f) || (z >= P.z - 0.15f);
        bool  hit_flora = abs(gbuf_unpack_mtl(sp.w) - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E;
        float base_th   = max(1.5f, 0.25f * dist);
        float thick     = hit_flora ? min(max(0.12f, abs(z - P.z) * 0.08f), base_th) : base_th;
        bool  blocked   = fwd_ok && (z > SKY_EPS && z < q.z * 0.98f && z > q.z - thick);
        if (blocked && first.z <= 0.0f)
            first = float3(uv, z);
        occ += blocked ? 1.0f : 0.0f;
    }
    return 1.0f - saturate(occ / 3.0f);
}

void SSFX_ScreenSpaceReflections(float2 tc, float4 P, float3 N, float4 gloss, float hemi, inout float4 color, float HudMask, inout float2 noise, inout float hitdepth, uint iSample : SV_SAMPLEINDEX)
{
    bool m_terrain = abs(P.w - MAT_TERRAIN_SENTINEL) <= MAT_TERRAIN_SENTINEL_E;

    float3 w3       = SSR_W_DECODE(gloss.rgb);
    float  rough_px = gloss.w;
    if (!m_terrain)
    {
        float f_unused;
        ssr_unpack(gloss, w3, rough_px, f_unused);
    }
    float  weight = m_terrain ? SSR_W_DECODE(gloss.w) : max(w3.r, max(w3.g, w3.b));
    float  rough  = m_terrain ? TERRAIN_PUDDLE_WATER_ROUGH : rough_px;

    float3 inVec = normalize(P.xyz);
    float3 reVec = reflect(inVec, N);

    float4 hit_uv   = 0;
    float  hit_conf = 1.0f;

    bool  hud_ray  = (HudMask < 0.5f) || (!m_terrain && atmos_is_hud_mtl(P.w)) || (P.z < 1.0f);
    float ray_z_lo = hud_ray ? 0.7f : -0.65f;
    bool valid_ray_dir = reVec.z > ray_z_lo;

    if (weight > 0.002f && valid_ray_dir)
        hit_uv = SSFX_ssr_fast_ray(P.xyz, reVec, N, tc, HudMask, noise, hit_conf, iSample);

    bool self_intersect = m_terrain
                       && (hit_uv.y >= tc.y)
                       && (abs(hit_uv.z - P.z) < 2.0f);

    #define SSR_STEEP_LO -0.25f
    #define SSR_STEEP_HI -0.70f
    float view_dot      = dot(inVec, N);
    float steep_blend   = m_terrain ? smoothstep(SSR_STEEP_LO, SSR_STEEP_HI, view_dot) : 0.0f;
    bool  self_or_steep = self_intersect || (steep_blend >= 1.0f);

    bool   saw_sky      = (hit_uv.w > 0.0f) && !all(hit_uv.xy);
    float  sky_occ      = saw_sky ? 1.0f : SSR_SkyOcclusion(saturate(-dot(inVec, N)), saturate(hemi));
    if (m_terrain && !saw_sky)
        sky_occ = smoothstep(SSR_COVER_LO, SSR_COVER_HI, saturate(hemi));
    sky_occ = lerp(sky_occ, smoothstep(SSR_COVER_LO, SSR_COVER_HI, saturate(hemi)), steep_blend);
    float  so     = 1.0f;
    float3 so_hit = 0.0f;
    [branch] if (m_terrain && !saw_sky)
        so = atmos_puddle_so(P.xyz, reVec, iSample, so_hit);
    sky_occ *= so;
    float3 sky_fallback = gloss.rgb * sky_occ;
    float  cover = 1.0f - sky_occ;
    [branch] if (m_terrain && !saw_sky && cover > 0.0f)
    {
        [branch] if (so_hit.z > 0.0f)
            sky_fallback += SSR_LobeSample(so_hit.xy, so_hit.z, P.xyz, rough, tc * screen_res.xy, iSample) * cover;
        else
            sky_fallback += atmos_puddle_amb() * cover;
    }
    float3 reflection   = 0.0f;
    float  coverage     = 0.0f;

    if (all(hit_uv.xy) && !self_or_steep && hit_conf > 1e-3f)
    {
        float3 scene = SSR_LobeSample(hit_uv.xy, hit_uv.z, P.xyz, rough, tc * screen_res.xy, iSample);

        float fade_y   = saturate(hit_uv.y * G_SSR_VERTICAL_SCREENFADE) * saturate((1.0f - hit_uv.y) * 12.0f);
        float fade_x   = saturate(hit_uv.x * 12.0f) * saturate((1.0f - hit_uv.x) * 12.0f);
        float ray_fade = smoothstep(ray_z_lo, hud_ray ? ray_z_lo + 0.25f : -0.20f, reVec.z);
        float HitFade  = fade_y * fade_x * ray_fade * hit_conf * SSR_EdgeTruncationFade(tc, hit_uv.xy, hit_uv.z, iSample);

        if (m_terrain)
        {
            float3 puddle_hit = max(scene, sky_fallback * 0.12f);
            reflection = lerp(lerp(sky_fallback, puddle_hit, HitFade), sky_fallback, steep_blend);
            coverage   = 1.0f;
        }
        else
        {
            reflection = scene * HitFade;
            coverage   = HitFade;
        }
    }
    else
    {
        reflection = m_terrain ? sky_fallback : 0.0f;
        coverage   = m_terrain ? 1.0f : 0.0f;
    }

    color    = float4(reflection, coverage);
    hitdepth = hit_uv.z;
}
