/**
 * @ Version: SCREEN SPACE SHADERS - UPDATE 12.5
 * @ Description: Debanding implementation
 * @ Modified time: 2022-11-23 15:47
 * @ Author: https://www.moddb.com/members/ascii1457
 * @ Mod: https://www.moddb.com/mods/stalker-anomaly/addons/screen-space-shaders
 */

#include "screenspace_common.h"
#include "settings_screenspace_DEBAND.h"
#include "atmos_dither.h"

float atmos_deband_pair_w(float3 s_sum, float3 s0, float3 s1, float3 c, float inv_t_mid, float inv_t_span)
{
    float3 dm = abs(0.5f * s_sum - c);
    float3 ds = abs(s0 - s1);
    float  e  = max(max(dm.r, max(dm.g, dm.b)) * inv_t_mid,
                    max(ds.r, max(ds.g, ds.b)) * inv_t_span);
    return saturate(2.5f - e);
}

float3 ssfx_debanding_atmos_n(float3 color, float2 tc, float n, float thr_scale)
{
    float  lum  = dot(color, float3(0.299f, 0.587f, 0.114f));
    float  T    = (ATMOS_DEBAND_THRESHOLD * thr_scale) / 255.0f * saturate(lum / 0.4f);
    float2 px_r = (ATMOS_DEBAND_RADIUS * (screen_res.y * (1.0f / 1080.0f))) * ssfx_pixel_size;
    float  a    = n * 6.2831853f;
    float2 u;
    sincos(a, u.y, u.x);
    float2 v  = float2(-u.y, u.x);
    float  j0 = frac(n * 1.61803399f + 0.25f);
    float  j1 = frac(n * 2.32471796f + 0.50f);

    float inv_t_mid  = 1.0f / max(0.55f * T, 1e-5f);
    float inv_t_span = 1.0f / max(2.20f * T, 1e-5f);

    float3 sum  = color;
    float  wsum = 1.0f;

    float2 o0  = u * ((0.28f + 0.28f * j0) * px_r);
    float2 o1  = v * ((0.68f + 0.32f * j1) * px_r);

    float3 a0  = s_image.SampleLevel(smp_rtlinear, tc + o0, 0).rgb;
    float3 b0  = s_image.SampleLevel(smp_rtlinear, tc - o0, 0).rgb;
    float3 ab0 = a0 + b0;
    float  w0  = atmos_deband_pair_w(ab0, a0, b0, color, inv_t_mid, inv_t_span * 1.15f);
    sum  += w0 * ab0;
    wsum += 2.0f * w0;

    float3 a1  = s_image.SampleLevel(smp_rtlinear, tc + o1, 0).rgb;
    float3 b1  = s_image.SampleLevel(smp_rtlinear, tc - o1, 0).rgb;
    float3 ab1 = a1 + b1;
    float  w1  = atmos_deband_pair_w(ab1, a1, b1, color, inv_t_mid, inv_t_span * 0.85f);
    sum  += w1 * ab1;
    wsum += 2.0f * w1;

    return sum / wsum;
}

float3 ssfx_debanding_atmos_n(float3 color, float2 tc, float n)
{
    return ssfx_debanding_atmos_n(color, tc, n, 1.0f);
}

float3 ssfx_debanding_atmos(float3 color, float2 tc, float2 pix)
{
    return ssfx_debanding_atmos_n(color, tc, atmos_ign(pix));
}

float3 ssfx_debanding(float3 color, float2 tc)
{
    return ssfx_debanding_atmos(color, tc, tc * screen_res.xy);
}
