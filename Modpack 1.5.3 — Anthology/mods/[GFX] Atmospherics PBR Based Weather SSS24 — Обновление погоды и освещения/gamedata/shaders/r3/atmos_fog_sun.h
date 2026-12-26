#ifndef ATMOS_FOG_SUN_H
#define ATMOS_FOG_SUN_H

uniform float4 ssfx_is_underground;
#ifndef ATMOS_SSFX_FOG_DECLARED
uniform float4 ssfx_fog;
#endif

#define ATMOS_FOG_OUT         ( 1.0f - saturate(ssfx_is_underground.x) )
#define ATMOS_FOG_HAZE        ( 0.20f * ATMOS_FOG_OUT )
#define ATMOS_FOG_GROUND      ( 0.25f * ATMOS_FOG_OUT )
#define ATMOS_FOG_SKY_HAZE    ( 0.10f * ATMOS_FOG_OUT )
#define ATMOS_SUN_GLOW        ( 0.55f * ATMOS_FOG_OUT )
#define ATMOS_SUN_SCATTER     ( 0.35f * ATMOS_FOG_OUT )
#define ATMOS_SUN_CORONA      ( 0.25f * ATMOS_FOG_OUT )
#define ATMOS_SUN_WARMTH      ( 0.50f * ATMOS_FOG_OUT )
#define ATMOS_SUN_REFRACT     ( 1.00f * ATMOS_FOG_OUT )
#define ATMOS_SUN_DISC        ( 1.00f * ATMOS_FOG_OUT )

#define ATMOS_SUN_TIGHT       0.63f
#define ATMOS_SUN_CORONA_SIZE 0.30f
#define ATMOS_SUN_DISC_SIZE   0.30f
#define ATMOS_SUN_DISC_HALO   0.2f
#define ATMOS_FOG_CURVE       1.30f
#define ATMOS_FOG_LAYER       -30.0f
#define ATMOS_FOG_FULL_DIST   230.0f
#define ATMOS_FOG_SKY_FALL    8.0f

float atmos_fog_sky_fall(float tan_el)
{
    return exp(-ATMOS_FOG_SKY_FALL * max(tan_el, 0.0f));
}

float atmos_fog_sun_w(float c)
{
    float g = ATMOS_SUN_TIGHT;
    float k = (1.0f - g) * (1.0f - g) / (1.0f + g * g - 2.0f * g * c);
    return ATMOS_SUN_GLOW * k * sqrt(k);
}

float3 atmos_fog_sun_tint(float sun_el)
{
    float low_sun = (1.0f - smoothstep(0.02f, 0.35f, sun_el)) * smoothstep(-0.04f, 0.05f, sun_el);
    float w       = saturate(low_sun * ATMOS_SUN_WARMTH);
    return lerp(float3(1.0f, 1.0f, 1.0f), float3(1.18f, 0.88f, 0.56f), w);
}

float atmos_fog_sun_vis(float3 sun_lin, float sun_el)
{
    float lum = dot(max(sun_lin, 0.0f), float3(0.2126f, 0.7152f, 0.0722f));
    return ATMOS_FOG_OUT * smoothstep(0.008f, 0.06f, lum) * smoothstep(-0.04f, 0.05f, sun_el);
}

float atmos_fog_refr_w(float3 sun_lin_raw, float sun_el)
{
    if (ATMOS_SUN_REFRACT <= 0.0f)
        return 0.0f;
    float lum       = dot(max(sun_lin_raw, 0.0f), float3(0.2126f, 0.7152f, 0.0722f));
    float warm_gate = smoothstep(0.80f, 1.02f, sun_lin_raw.r / max(sun_lin_raw.b, 1e-4f));
    float low_el    = (1.0f - smoothstep(0.04f, 0.34f, sun_el)) * smoothstep(-0.09f, -0.01f, sun_el);
    return ATMOS_FOG_OUT * low_el * smoothstep(0.010f, 0.070f, lum) * warm_gate * ATMOS_SUN_REFRACT;
}

float3 atmos_fog_sun_fogcol(float3 fog_srgb, float3 sun_srgb, float cos_sun, float sun_el, float w_sun)
{
    float3 col  = fog_srgb;
    float3 tint = atmos_fog_sun_tint(sun_el);
    if (ATMOS_SUN_GLOW > 0.0f)
        col = lerp(col, max(col, sun_srgb * tint), saturate(w_sun));

    [branch]
    if ((ATMOS_SUN_SCATTER > 0.0f) || (ATMOS_SUN_REFRACT > 0.0f))
    {
        float3 col_lin     = SRGBToLinear(col);
        float3 sun_lin_raw = SRGBToLinear(sun_srgb);
        float3 sun_lin     = sun_lin_raw * tint;
        float  vis         = atmos_fog_sun_vis(sun_lin, sun_el);
        float  refr_w      = atmos_fog_refr_w(sun_lin_raw, sun_el);

        if (ATMOS_SUN_SCATTER > 0.0f)
        {
            float g     = ATMOS_SUN_TIGHT;
            float d     = 1.0f + g * g - 2.0f * g * cos_sun;
            float phase = saturate((1.0f - g) * (1.0f - g) * (1.0f - g) / max(d * sqrt(d), 1e-4f));
            float anti  = 1.0f - 0.12f * saturate(-cos_sun) * saturate(ATMOS_SUN_SCATTER) * vis;
            col_lin     = col_lin * anti + sun_lin * (phase * ATMOS_SUN_SCATTER * 0.65f * vis);
        }

        if (refr_w > 0.0f)
        {
            float  fwd   = saturate(cos_sun * 0.5f + 0.5f);
            float3 r_col = lerp(float3(0.92f, 0.94f, 1.06f), float3(1.26f, 0.72f, 0.34f), fwd * fwd);
            col_lin     *= lerp(float3(1.0f, 1.0f, 1.0f), r_col, saturate(refr_w * 0.55f));
        }

        col = LinearTosRGB(max(col_lin, 0.0f));
    }
    return col;
}

float3 atmos_fog_sky_apply(float3 sky, float fall, float3 fog_s, float3 sun_s, float w_sun, float cos_sun, float sun_el, float view_el)
{
    float3 tint = atmos_fog_sun_tint(sun_el);
    sky = lerp(sky, fog_s, ATMOS_FOG_SKY_HAZE * fall);
    sky = lerp(sky, max(sky, sun_s * tint), saturate(w_sun) * fall);

    [branch]
    if ((ATMOS_SUN_CORONA > 0.0f) || (ATMOS_SUN_REFRACT > 0.0f))
    {
        float3 sky_lin     = SRGBToLinear(sky);
        float3 sun_lin_raw = SRGBToLinear(sun_s);
        float3 sun_lin     = sun_lin_raw * tint;
        float  vis         = atmos_fog_sun_vis(sun_lin, sun_el);
        float  refr_w      = atmos_fog_refr_w(sun_lin_raw, sun_el);

        float cld_t = smoothstep(0.06f, 0.45f, dot(sky_lin, float3(0.2126f, 0.7152f, 0.0722f)));

        float ang2_iso = max(1.0f - cos_sun, 0.0f);
        float dy       = view_el - max(sun_el, -0.02f);
        float dx2      = max(2.0f * ang2_iso - dy * dy, 0.0f);

        float  disp_el   = smoothstep(-0.01f, 0.16f, max(view_el, 0.0f));
        float3 disp_spec = lerp(float3(1.34f, 0.54f, 0.18f), float3(1.14f, 0.88f, 0.56f), disp_el);
        float3 disp_tint = lerp(float3(1.0f, 1.0f, 1.0f), disp_spec, saturate(refr_w));

        if ((ATMOS_SUN_CORONA > 0.0f) && (vis > 0.0f || refr_w > 0.0f))
        {
            float  sz       = max(ATMOS_SUN_CORONA_SIZE, 0.25f);
            float  inv_sz2  = 1.0f / (sz * sz);
            float  rw_c     = saturate(refr_w);
            float  y_sc     = 1.0f + 1.15f * rw_c;
            float  x_sc     = 1.0f / (1.0f + 0.85f * rw_c);
            float  ang2     = 0.5f * (dx2 * x_sc * x_sc + dy * dy * y_sc * y_sc);
            float  limb     = saturate(0.5f + dy * 14.0f);
            float3 limb_col = lerp(float3(1.26f, 0.62f, 0.24f), float3(0.96f, 1.02f, 1.12f), limb);
            float3 corona_t = disp_tint * lerp(float3(1.0f, 1.0f, 1.0f), limb_col, rw_c * 0.45f);
            float  core     = exp(-ang2 * (320.0f * inv_sz2));
            float  halo     = exp(-ang2 * (18.0f  * inv_sz2));
            float  air      = lerp(1.35f, 0.85f, smoothstep(0.05f, 0.55f, sun_el));
            float  sun_pk   = max(sun_lin.r, max(sun_lin.g, sun_lin.b));
            float3 core_col = lerp(sun_lin, max(sun_lin, float3(1.0f, 0.96f, 0.90f) * sun_pk), 0.45f) * corona_t;
            float  c_vis    = max(vis, refr_w * 0.45f);
            sky_lin += (core_col * (core * 1.40f * cld_t) + sun_lin * disp_tint * (halo * 0.28f * cld_t))
                     * (ATMOS_SUN_CORONA * air * c_vis);
        }

        if (refr_w > 0.0f)
        {
            float  el_pos   = max(view_el, 0.0f);
            float  h_band   = exp(-el_pos * 13.0f) * exp(-dx2 * 1.5f);
            float3 band_col = sun_lin * disp_spec * 0.34f;
            sky_lin        += band_col * (h_band * refr_w * lerp(0.35f, 1.0f, cld_t));

            float  anti_s   = pow(saturate(-cos_sun), 1.5f);
            float  venus_el = smoothstep(0.01f, 0.09f, el_pos) * (1.0f - smoothstep(0.10f, 0.30f, el_pos));
            float  earth_sh = exp(-el_pos * 24.0f) * anti_s * saturate(refr_w);
            float  sun_luma = dot(sun_lin_raw, float3(0.2126f, 0.7152f, 0.0722f));
            sky_lin        *= lerp(float3(1.0f, 1.0f, 1.0f), float3(0.92f, 0.95f, 1.04f), earth_sh * 0.45f);
            sky_lin        += float3(1.15f, 0.62f, 0.88f) * (sun_luma * 0.08f * venus_el * anti_s * refr_w * lerp(0.45f, 1.0f, cld_t));
        }

        sky = LinearTosRGB(max(sky_lin, 0.0f));
    }
    return sky;
}

float3 atmos_sun_disc(float3 sky_tex, float3 sun_s, float cos_sun, float sun_el)
{
    const float3 lum = float3(0.2126f, 0.7152f, 0.0722f);
    float  r    = ATMOS_SUN_DISC_SIZE * 0.0174533f;
    float  ang2 = 2.0f * max(1.0f - cos_sun, 0.0f);
    float3 add  = 0.0f;
    [branch]
    if ((ATMOS_SUN_DISC > 0.0f) && (ang2 < r * r * 64.0f))
    {
        float  d    = sqrt(ang2) / r;
        float  disc = (1.0f - smoothstep(0.85f, 1.0f, d)) * (0.75f + 0.25f * sqrt(saturate(1.0f - d * d)));
        float  halo = ATMOS_SUN_DISC_HALO * exp(-d * d * 0.16f);
        float  t    = smoothstep(0.06f, 0.45f, dot(SRGBToLinear(sky_tex), lum));
        float3 sun  = SRGBToLinear(sun_s) * atmos_fog_sun_tint(sun_el);
        float  day  = smoothstep(0.09f, 0.15f, dot(L_sun_color.rgb, lum)) * smoothstep(-0.02f, 0.01f, sun_el);
        add = sun / max(max(sun.r, sun.g), max(sun.b, 1e-4f)) * (ATMOS_SUN_DISC * day * (disc * t * t + halo * t));
    }
    return add;
}

float atmos_fog_mix_w(float f)
{
    return pow(saturate(f), ATMOS_FOG_CURVE);
}

float atmos_fog_weather()
{
    float fog_far = (1.0f - fog_params.x) / max(fog_params.w, 1e-5f);
    return saturate(ATMOS_FOG_FULL_DIST * 0.99f / max(fog_far, 1.0f));
}

float atmos_fog_haze_T(float dist)
{
    float amount = ATMOS_FOG_HAZE * atmos_fog_weather();
    return exp2(dist * fog_params.w / max(1.0f - fog_params.x, 1e-4f) * log2(1.0f - amount));
}

float atmos_fog_ground_T(float3 eye, float3 pix, float dist)
{
    float hs    = max(ssfx_fog.x, 0.5f) * 0.667f;
    float y0    = ATMOS_FOG_LAYER - hs * 0.6931f;
    float h1    = (eye.y - y0) / hs;
    float h2    = (pix.y - y0) / hs;
    float lo    = min(h1, h2);
    float hi    = max(h1, h2);
    float below = saturate(-lo / max(hi - lo, 1e-4f));
    float a     = max(lo, 0.0f);
    float b     = max(hi, 0.0f);
    float m     = (b - a > 1e-3f) ? (exp(-a) - exp(-b)) / (b - a) : exp(-a);
    float tau   = ssfx_fog.y * ATMOS_FOG_GROUND * atmos_fog_weather() * dist * fog_params.w / max(1.0f - fog_params.x, 1e-4f) * (below + (1.0f - below) * m);
    return exp(-tau);
}

float atmos_fog_total(float ramp, float fogheight, float dist, float3 eye, float3 pix)
{
    float f = (ATMOS_FOG_GROUND > 0.0f) ? 1.0f - (1.0f - ramp) * atmos_fog_ground_T(eye, pix, dist)
                                        : saturate(ramp + fogheight * (ramp * ssfx_fog.y));
    return (ATMOS_FOG_HAZE > 0.0f) ? 1.0f - (1.0f - f) * atmos_fog_haze_T(dist) : f;
}

#endif
