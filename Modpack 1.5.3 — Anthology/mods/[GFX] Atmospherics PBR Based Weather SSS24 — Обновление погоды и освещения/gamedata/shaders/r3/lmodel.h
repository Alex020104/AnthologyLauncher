/**
 * @ Description: Enhanced Shaders and Color Grading 1.10
 * @ Author: https://www.moddb.com/members/kennshade
 * @ Mod: https://www.moddb.com/mods/stalker-anomaly/addons/enhanced-shaders-and-color-grading-for-151
 */

#ifndef LMODEL_H
#define LMODEL_H

#include "common.h"
#include "atmos_shared.h"
#include "common_brdf.h"
#include "pbr_brdf_character.h"
#include "pbr_brdf_flora.h"
#include "pbr_brdf_hud.h"
#include "pbr_brdf_terrain.h"
#include "pbr_skin.h"
#include "atmos_cloth.h"
#include "atmos_specaa.h"

static float g_grass_res = 0.0f;
static float g_ls_dist = 0.0f;
static float g_ls_z = 0.0f;
static bool  g_canopy_ss = true;
static bool  g_ls_sun = false;

float3 Lit_GrassLAD(float rough, float3 f0, float3 V, float3 N, float3 L)
{
    float3 h  = V + L;
    float3 H  = h * rsqrt(max(dot(h, h), 1e-8f));
    float  w  = saturate(grass_sheen_k(rough));
    float  ch = dot(N, H), cv = dot(N, V);
    float  g  = (1.0f - w) + w * 1.27323954f * sqrt(saturate(1.0f - ch * ch));
    float  Gv = (1.0f - w) * 0.5f + w * (0.42441318f + 0.1156f * saturate(1.0f - cv * cv));
    float  vh = saturate(dot(V, H));
    float3 F  = f0 + (1.0f - f0) * pow(1.0f - vh, 5.0f);
    float3 spec = F * (g / (8.0f * Gv));

    spec *= _ls_spec_tint(_ls());
    return spec;
}

float3 Lit_GrassLAD_PFlora(float rough, float3 f0, float3 V, float3 N, float3 L)
{
    float3 h  = V + L;
    float3 H  = h * rsqrt(max(dot(h, h), 1e-8f));
    float  w  = saturate(grass_sheen_k(rough));
    float  ch = dot(N, H), cv = saturate(abs(dot(N, V)));
    float  cl = saturate(dot(N, L));
    float  g  = (1.0f - w) + w * 1.27323954f * sqrt(saturate(1.0f - ch * ch));
    float  Gv = (1.0f - w) * 0.5f + w * (0.42441318f + 0.1156f * saturate(1.0f - cv * cv));
    float  vh = saturate(dot(V, H));
    float  f90 = f90_rough_kill(rough);
    float3 F   = f0 + max(f90 - f0, 0.0f) * pow(1.0f - vh, 5.0f);
    float  canopy_mask = saturate(cv * 2.2f + 0.18f) * saturate(cl * 2.5f + 0.15f);
    float3 spec = F * (g / (8.0f * Gv)) * canopy_mask * g_spec_scale;
    spec *= _ls_spec_tint(_ls());
    return spec;
}

float3 Lit_Cloth(float rough, float3 albedo, float3 f0, float3 V, float3 N, float3 L)
{
#ifdef SPECAA_EXTERNAL_VARIANCE
    float  r_aa  = specaa_widen(rough, g_specAA_var);
#else
    float  r_aa  = specaa_widen(rough, SpecAA_Variance(N));
#endif
    float3 hv    = V + L;
    float3 H     = hv * rsqrt(max(dot(hv, hv), 1e-8f));
    float  nDotL = saturate(dot(N, L));
    float  nDotV = max(1e-5f, saturate(abs(dot(N, V))));
    float  a     = cloth_alpha(r_aa);
    float3 sheen = cloth_sheen(f0, albedo, r_aa, a);
    float3 spec  = sheen * (cloth_D(saturate(dot(N, H)), a) * cloth_V(nDotL, nDotV, a));
    float  tDotLV = dot(L, V) - nDotL * dot(N, V);
    float3 diff  = (Lit_Diffuse_SS(nDotL, nDotV, tDotLV, r_aa).rrr + Lit_Diffuse_MS(nDotL, nDotV, tDotLV, r_aa, saturate(albedo))) * albedo
                 * cloth_diffuse_share(sheen, cloth_E(nDotV, a), cloth_E(nDotL, a));

    spec *= _ls_spec_tint(_ls());
    return (diff + spec) * PI * nDotL;
}

static float3 g_geo_n = 0.0f;

#ifdef SPECAA_EXTERNAL_VARIANCE
float3 atmos_v2_glint_ms(float rough, float3 f0, float3 V, float3 n)
{
    float  r  = specaa_widen(rough, g_specAA_var);
    float2 ab = GGXEnvironmentBRDFScaleBias(max(1e-5f, saturate(abs(dot(n, V)))), r);
    float  e  = ab.x + ab.y;
    return min(1.0f + f0 * ((1.0f - e) / max(e, 0.05f)), 3.0f);
}

float3 atmos_v2_glint_tap(float rough, float3 f0, float3 V, float3 n, float3 L, float3 ms)
{
    float  r     = specaa_widen(rough, g_specAA_var);
    float3 H     = normalize(V + L);
    float  nDotL = saturate(dot(n, L));
    float  nDotH = saturate(dot(n, H));
    float  nDotV = max(1e-5f, saturate(abs(dot(n, V))));
    float  vDotH = saturate(dot(V, H));
    float  a     = r * r;
    float  r_sun = sqrt(sqrt(a * a + 0.25f * LIGHT_SOURCE_HALF_ANGLE * LIGHT_SOURCE_HALF_ANGLE));
    float3 s     = Lit_GGX(nDotL, nDotH, nDotV, vDotH, f0, r_sun);
    float  g     = saturate(min(nDotV, nDotL));
    s *= lerp(1.0f, lerp(0.74f, 1.0f, smoothstep(0.15f, 0.5f, g)), g_spec_fade);
    s *= ms;
    s *= g_spec_scale;
    s *= _ls_spec_tint(_ls());
    return s * (PI * nDotL);
}

float3 atmos_v2_glint_lit(float rough, float3 f0, float3 V, float3 N, float3 L, float tilt, out float3 spec_out)
{
    float3 gl_up  = normalize(mul((float3x3)m_V, float3(0.0f, 1.0f, 0.0f)));
    float  gl_phi = tilt * ATMOS_V2_GLINT_REF;
    float  gl_nu  = clamp(dot(N, gl_up), -1.0f, 1.0f);
    float  gl_th  = acos(gl_nu);
    float3 gl_hv  = N - gl_up * gl_nu;
    float  gl_hl  = length(gl_hv);
    float3 gl_hd  = (gl_hl > 1e-4f) ? (gl_hv / gl_hl) : float3(0.0f, 0.0f, 0.0f);
    float  gl_k   = gl_th * gl_phi / 0.09f;
    float  gl_a   = gl_k / (0.5f + sqrt(gl_k * gl_k + 2.25f));
    float  gl_s, gl_c;
    sincos(gl_th - gl_phi * gl_a, gl_s, gl_c);
    float3 gl_mid  = gl_up * gl_c + gl_hd * gl_s;
    float3 gl_side = cross(gl_up, gl_hd) * (gl_phi * sqrt(saturate(1.0f - gl_a * gl_a)) * 0.9674f);
    float  gl_sc   = g_spec_scale;
    float3 gl_acc  = 0.0f;
    float3 gl_ms   = atmos_v2_glint_ms(rough, f0, V, N);
    [unroll]
    for (int gi = -1; gi <= 1; gi++)
    {
        float3 gl_n  = normalize(gl_mid + gl_side * (float)gi);
        float  gl_vs = smoothstep(-0.10f, 0.15f, dot(gl_n, V));
        [branch]
        if (dot(gl_n, L) > 0.0f && gl_vs > 0.0f)
        {
            g_spec_scale = gl_sc * gl_vs;
            gl_acc += atmos_v2_glint_tap(rough, f0, V, gl_n, L, gl_ms);
        }
    }
    float3 gl_dome = 0.0f;
    float  gl_ds   = smoothstep(-0.10f, 0.15f, dot(N, V));
    [branch]
    if (dot(N, L) > 0.0f && gl_ds > 0.0f)
    {
        g_spec_scale = gl_sc * gl_ds;
        gl_dome = atmos_v2_glint_tap(rough, f0, V, N, L, gl_ms);
    }
    spec_out = lerp(gl_dome, gl_acc * (1.0f / 3.0f), 0.35f);
    g_spec_scale = gl_sc;
    return spec_out;
}
#endif

float4 compute_lighting(float3 N, float3 V, float3 L, float4 alb_gloss, float mat_id)
{
    bool m_terrain = SSFX_IS_TERRAIN(mat_id);
    bool m_flora = (!m_terrain) &&
                   (abs(mat_id - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E);

    bool m_hud = (!m_terrain) && (!m_flora) && atmos_is_hud_mtl(mat_id);
    bool m_world_pbr = (!m_terrain) && (!m_flora) && (!m_hud) && atmos_world_pbr(mat_id);
    bool flora_pbr = m_flora && atmos_flora_pbr(mat_id);
    float leaf_w   = m_flora ? flora_leaf_w(alb_gloss, mat_id) : 1.0f;
    bool grass_sheen = m_flora && flora_is_grass(alb_gloss, mat_id);
    g_flora_lad = flora_pbr ? (grass_sheen ? 0.8f : 0.0f) : 0.35f;
    bool cloth = ((m_hud && hud_mtl_pbr(mat_id)) || m_world_pbr) && atmos_pbr_cloth(alb_gloss);
    bool pflora_grass = m_flora && !flora_pbr && ((flora_code(alb_gloss) & 32u) != 0u);
    float gl_tilt = 0.0f;
#ifdef SPECAA_EXTERNAL_VARIANCE
    if (g_ls_sun && m_flora && !flora_pbr && !pflora_grass)
        gl_tilt = atmos_v2_decode_tilt(alb_gloss);
#endif
    bool gl_on = gl_tilt > 0.0f;
    g_specaa_flora = m_flora ? 1.0f : 0.0f;
    g_specaa_grass_k = (grass_sheen || (m_flora && !flora_pbr)) ? 0.25f : -1.0f;
    g_specaa_water = m_terrain ? terrain_puddle(alb_gloss, mat_id) : 0.0f;

    g_spec_fade  = 1.0f;
    g_spec_scale = 1.0f;
#if ATMOS_HORIZON
    if (!m_flora)
        g_spec_fade = 0.0f;
#endif
    if (m_flora)
        g_spec_fade = 0.0f;

    float slot_idA, slot_idB, slot_w;
    bool is_dual = !m_terrain && !m_flora && !m_hud && !m_world_pbr && world_slot_dual(mat_id, slot_idA, slot_idB, slot_w);

    float3 albedo = 0.0f, specular = 0.0f;
    float  rough = 1.0f;
    g_terrain_nv = saturate(dot(N, V));
    float  surf_metal = 0.0f;
    float3 light = 0.0f;
    float3 spec_cached = 0.0f;
    int    brdf_passes = 1;
    float  brdf_w = 0.0f;

    [branch]
    if (is_dual)
    {
        calc_metalness(alb_gloss, mat_id);
        g_char_dual_gm  = g_char_last_gm;
        g_char_dual_lum = g_char_last_lum;
        brdf_passes = 2;
        brdf_w      = slot_w;
    }
    else
    {
        if (m_terrain)
        {
            albedo   = terrain_calc_albedo  (alb_gloss, mat_id);
            specular = terrain_calc_specular(alb_gloss, mat_id);
            rough    = terrain_calc_rough   (alb_gloss, mat_id);
            if (g_specaa_water > 0.0f && g_specaa_water < 1.0f)
            {
                rough       = terrain_ground_rough(alb_gloss, mat_id);
                brdf_passes = 2;
                brdf_w      = g_specaa_water;
            }
        }
        else if (m_flora)
        {
            albedo   = flora_calc_albedo  (alb_gloss, mat_id);
            specular = flora_calc_specular(alb_gloss, mat_id);
            rough    = flora_calc_rough   (alb_gloss, mat_id);
            if (!flora_pbr)
            {
                float ao_t = atmos_v2_ao_tex(alb_gloss.rgb, rain_params.y, pflora_grass);
                float hz_t = pflora_grass ? smoothstep(0.0f, 0.25f, dot(N, V)) : (gl_on ? 1.0f : smoothstep(-0.10f, 0.15f, dot(N, V)));
                if (pflora_grass)
                {
                    float  unres_g = smoothstep(15.0f, 55.0f, g_ls_dist);
                    rough = sqrt(min(rough * rough + unres_g * 0.049005f, 0.99f));
                    float3 up_g    = normalize(mul((float3x3)m_V, float3(0.0f, 1.0f, 0.0f)));
                    float  v_up    = saturate(dot(up_g, V));
                    float  wet_r   = 1.0f - saturate(rain_params.y) * 0.35f;
                    hz_t *= lerp(1.0f, smoothstep(0.05f, 0.55f, v_up), unres_g * wet_r * 0.40f);
                }
                g_spec_scale = ao_t * hz_t;
            }
            else
                g_spec_scale = 1.0f;
            if (grass_sheen)
                brdf_passes = (g_grass_res > 0.0f) ? 1 : 0;
        }
        else if (m_hud)
        {
            MatParams P = hud_calc_all(alb_gloss, mat_id);
            albedo     = P.albedo;
            specular   = P.specular;
            rough      = P.rough;
            surf_metal = P.metalness;
        }
        else
        {
            MatParams P = calc_char_all(alb_gloss, mat_id);
            albedo     = P.albedo;
            specular   = P.specular;
            rough      = P.rough;
            surf_metal = P.metalness;
        }
        if (cloth)
        {
            light = Lit_Cloth(rough, albedo, specular, V, N, L);
            brdf_passes = 0;
        }
    }

    [loop]
    for (int bp = 0; bp < brdf_passes; bp++)
    {
        float  bp_r = rough;
        float3 bp_a = (grass_sheen || (m_flora && !flora_pbr)) ? 0.0f.xxx : (flora_pbr ? albedo * (1.0f - leaf_w) : albedo);
        float3 bp_s = specular;
        float  bp_m = grass_sheen ? 0.0f : surf_metal;
        if (is_dual)
        {
            MatParams Pd = calc_char_all(alb_gloss, (bp == 0) ? slot_idA : slot_idB);
            bp_r = Pd.rough; bp_a = Pd.albedo; bp_s = Pd.specular; bp_m = Pd.metalness;
        }
        else if (brdf_passes == 2)
        {
            bp_r = (bp == 0) ? rough : TERRAIN_PUDDLE_WATER_ROUGH;
            bp_m = 0.0f;
        }
        float3 sp_t = 0.0f;
        float3 l_t  = 0.0f;
#ifdef SPECAA_EXTERNAL_VARIANCE
        bool   hl_zero = m_flora && !gl_on && (dot(N, L) <= 0.0f || (!flora_pbr && g_spec_scale <= 0.0f));
        [branch] if (!hl_zero)
        {
            [branch] if (gl_on)
                l_t = atmos_v2_glint_lit(bp_r, bp_s, V, N, L, gl_tilt, sp_t);
            else
                l_t = Lit_BRDF_Ex(bp_r, bp_a, bp_s, V, N, L, bp_m, sp_t);
        }
#else
        l_t = Lit_BRDF_Ex(bp_r, bp_a, bp_s, V, N, L, bp_m, sp_t);
#endif
        float  wt  = (brdf_passes == 2) ? ((bp == 0) ? (1.0f - brdf_w) : brdf_w) : 1.0f;
        light += l_t * wt;
        spec_cached = sp_t;
    }
    if (is_dual)
        g_char_dual_gm = -1.0f;
    float3 upV = m_flora ? normalize(mul((float3x3)m_V, float3(0.0f, 1.0f, 0.0f))) : float3(0.0f, 1.0f, 0.0f);
    if (grass_sheen)
    {
        light = lerp(Lit_GrassLAD(rough, specular, V, upV, L), light, g_grass_res);
    }

    float3 tau_cached = 0.0f;

    if (m_flora)
    {
        float  ly     = dot(L, upV);
        float  vy     = dot(V, upV);
        float  Gv     = flora_lad_G(sqrt(saturate(1.0f - vy * vy)));
        float  tr_eff = flora_pbr ? (PBR_FLORA_TR * flora_sss_mask(alb_gloss, mat_id))
                                  : (pflora_sss_tr(3.0f) * atmos_v2_decode_transl(alb_gloss));
        tau_cached = min(albedo * tr_eff, 1.0f - saturate(albedo));
        float  wph = (1.0f - FLORA_LAD_VERT) + 4.0f * FLORA_LAD_VERT * (0.63661977f * sqrt(saturate(1.0f - ly * ly)))
                                                         * (0.63661977f * sqrt(saturate(1.0f - vy * vy)));
        float  c_raw  = dot(N, L);
        float  fr_l   = flora_pbr ? ((dot(N, V) >= 0.0f) ? 1.0f : 0.0f)
                                  : (pflora_grass ? 1.0f : smoothstep(-0.35f, 0.35f, dot(N, V)));
        float3 lit_f  = albedo * max( c_raw, 0.0f) + tau_cached * max(-c_raw, 0.0f);
        float3 lit_b  = albedo * max(-c_raw, 0.0f) + tau_cached * max( c_raw, 0.0f);
        float  leaf_nw = flora_pbr ? atmos_leaf_resolved(g_ls_z) : 1.0f;
        float3 ph  = lerp(lit_b, lit_f, fr_l);
        [branch] if (flora_pbr)
            ph = lerp(flora_phase_bilambert(albedo, tau_cached, dot(V, -L)) * (wph / max(Gv, 0.1f)), ph, leaf_nw);
        if (grass_sheen)
        {
            float  k  = min(grass_sheen_k(rough), 1.25f);
            float  nv = saturate(abs(dot(upV, V))), nlc = saturate(dot(upV, L));
            float  ev = specular.x * grass_sheen_Ea(nv,  k) + grass_sheen_Eb(nv,  k);
            float  el = specular.x * grass_sheen_Ea(nlc, k) + grass_sheen_Eb(nlc, k);
            [branch] if (g_grass_res > 0.0f)
            {
                float2 av = GGXEnvironmentBRDFScaleBias(nv, rough), al = GGXEnvironmentBRDFScaleBias(nlc, rough);
                ev = lerp(ev, specular.x * av.x + av.y, g_grass_res);
                el = lerp(el, specular.x * al.x + al.y, g_grass_res);
            }
            ph *= saturate(1.0f - max(ev, el));
        }
        light += ph * (FLORA_LAD_GAIN * leaf_w);
    }

    [branch] if (grass_sheen && g_canopy_ss)
    {
        float  od  = -log(max(flora_grass_canopy_ao(alb_gloss), 0.5f)) * 0.6f / max(dot(L, upV), 0.4f);
        od *= 1.0f - grass_hotspot(dot(V, L));
        float3 tau = flora_pbr ? tau_cached : min(albedo * (PBR_FLORA_TR * flora_sss_mask(alb_gloss, mat_id)), 1.0f - saturate(albedo));
        light *= exp(-od * sqrt(saturate(1.0f - saturate(albedo) - tau)));
    }

    float skin = ((m_hud && hud_mtl_pbr(mat_id)) || m_world_pbr) ? atmos_pbr_sss(alb_gloss) : 0.0f;
    g_skin_light = 0.0f;
    float spec_a = 0.0f;
    [branch]
    if (skin > 0.0f)
    {
        float3 spec   = spec_cached;
        float  transl = atmos_pbr_transl(alb_gloss);
        float  dscale = SKIN_DIFFUSE_SCALE;
        spec_a = dot(spec, float3(0.2126f, 0.7152f, 0.0722f));
        light  = max(light - spec, 0.0f) * (1.0f - skin_trans_share(skin, transl, dscale));
        g_skin_light = skin_direct(N, V, L, albedo, skin, transl, dscale);
        light += g_skin_light;
    }

    return float4(light, spec_a);
}

bool atmos_skin_sun_pass(float m, float4 alb_gloss)
{
    if (SSFX_IS_TERRAIN(m) || abs(m - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E)
        return false;
    bool hud = atmos_is_hud_mtl(m);
    return ((hud && hud_mtl_pbr(m)) || (!hud && atmos_world_pbr(m))) && atmos_pbr_sss(alb_gloss) > 0.0f;
}

float3 atmos_view_dir(float m, float3 pnt)
{
    if (!SSFX_IS_TERRAIN(m) && (abs(m - MAT_FLORA_SENTINEL) > MAT_FLORA_SENTINEL_E) && atmos_is_hud_mtl(m))
        pnt.xy *= atmos_hud_view_scale();
    return normalize(-pnt);
}

float3 atmos_ring_normal(float3 pnt, float3 N)
{
    float2 pu  = (pnt.xy / pnt.z + pos_decompression_params.xy) / pos_decompression_params.zw;
    float2 pr  = pu + ssfx_jitter.xy * (float2(screen_res.x, -screen_res.y) * 0.5f);
    int2   p0  = int2(floor(pr));
    float  iz  = 1.0f / pnt.z;
    float  tol = 4.0f * exp2(floor(log2(max(pnt.z, 1e-4f))) - 10.0f) * iz * iz;
    float3 s   = 0.0f;
    float  w   = 0.0f;
    [loop]
    for (int i = 0; i < 2; i++)
    {
        int2 d = (i == 0) ? int2(3, 0) : int2(0, 3);
#ifndef USE_MSAA
        float4 Ga = s_position.Load(int3(p0 + d, 0));
        float4 Gb = s_position.Load(int3(p0 - d, 0));
#else
        float4 Ga = s_position.Load(int3(p0 + d, 0), 0);
        float4 Gb = s_position.Load(int3(p0 - d, 0), 0);
#endif
        float ia = 1.0f / max(Ga.z, 1e-4f), ib = 1.0f / max(Gb.z, 1e-4f);
        float k  = (Ga.z > SKY_EPS && Gb.z > SKY_EPS && abs(ia + ib - 2.0f * iz) < tol + 0.1f * abs(ia - ib)) ? 1.0f : 0.0f;
        s += (gbuf_unpack_normal(Ga.xy) + gbuf_unpack_normal(Gb.xy)) * k;
        w += 2.0f * k;
    }
    if (w < 2.0f || dot(s, s) < 1e-6f)
        return 0.0f;
    float3 ng = normalize(s);
    return (dot(ng, N) > 0.0f) ? ng : 0.0f;
}

static bool g_geo_ready = false;

void atmos_geo_setup(float m, float3 pnt, float3 N)
{
    if (g_geo_ready)
        return;
    g_geo_ready = true;
    g_geo_n = 0.0f;
#if ATMOS_HORIZON
    [branch]
    if (abs(m - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E)
        return;
    g_geo_n = atmos_ring_normal(pnt, N);
#endif
}

float3 atmos_shadow_offset_n(float m, float3 pnt, float3 N)
{
#if ATMOS_HORIZON
    atmos_geo_setup(m, pnt, normalize(N));
    float3 ng = g_geo_n;
#else
    float3 ng = atmos_ring_normal(pnt, normalize(N));
#endif
    return (dot(ng, ng) > 0.5f) ? ng : N;
}

float4 plight_infinity(float m, float3 pnt, float3 normal, float4 c_tex, float3 light_direction)
{
    float3 N = normalize(normal);
    float3 V = atmos_view_dir(m, pnt);
    float3 L = normalize(-light_direction);
    g_ls_dist   = length(pnt);
    g_ls_z      = pnt.z;
    g_grass_res = atmos_grass_resolved(pnt.z);
    g_ls_sun = true;
    // Only the sun pass uses the projected blade area. The screen-space
    // contact pass skips nearby blades inside the same canopy, so keep the
    // analytical transmission even where the screen mask is fully open.
    bool sunGrass = abs(m - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E && flora_is_grass(c_tex, m);
    if (sunGrass)
        g_canopy_ss = true;
    float4 lit = compute_lighting(N, V, L, c_tex, m);
    if (sunGrass)
    {
        float3 up = normalize(mul((float3x3)m_V, float3(0.0f, 1.0f, 0.0f)));
        float bladeNL = dot(N, L);
        float projected = saturate(bladeNL) + saturate(-bladeNL) * flora_sss_mask(c_tex, m);
        lit.rgb *= saturate(projected / max(dot(up, L), 0.333333f));
    }
    return lit;
}

float3 atmos_light_vec(float m, float3 pnt, float4 lpos)
{
    float3 d = lpos.xyz - pnt;
    [branch] if (!SSFX_IS_TERRAIN(m) && abs(m - MAT_FLORA_SENTINEL) > MAT_FLORA_SENTINEL_E && atmos_is_hud_mtl(m))
    {
        float hs = atmos_hud_view_scale();
        bool  hl = atmos_hud_light(lpos.z, rsqrt(max(lpos.w, 1e-8f)));
        d.xy = (hl ? lpos.xy * hs : lpos.xy) - pnt.xy * hs;
    }
    return d;
}

float plight_local_att_d(float3 d, float light_range_rsq, out float rsqr)
{
    float atteps = 0.0025f;
	float3 L2P = -d;
	rsqr = dot(L2P, L2P);
	rsqr = max(rsqr, atteps);

	float r2 = rsqr * light_range_rsq;

	float window = saturate(1.0f - r2 * r2);
	window *= window;

	float distance_curve = 1.0f / (1.0f + rsqr * light_range_rsq * 4.0f);

	return distance_curve * window;
}

float plight_local_att(float3 pnt, float3 light_position, float light_range_rsq, out float rsqr)
{
    return plight_local_att_d(light_position - pnt, light_range_rsq, rsqr);
}

float4 plight_local_shade_d(float m, float3 pnt, float3 normal, float4 c_tex, float3 d, float att)
{
    float3 N = normalize(normal);
    float3 V = atmos_view_dir(m, pnt);
    float3 L = normalize(d);
    g_ls_dist   = length(pnt);
    g_ls_z      = pnt.z;
    g_grass_res = atmos_grass_resolved(pnt.z);

    float4 r = att * compute_lighting(N, V, L, c_tex, m);
    g_skin_light *= att;
    return r;
}

float4 plight_local_shade(float m, float3 pnt, float3 normal, float4 c_tex,
                          float3 light_position, float att)
{
    return plight_local_shade_d(m, pnt, normal, c_tex, light_position - pnt, att);
}

float4 atmos_light_out(float3 lc, float aw, float4 lit)
{
    return float4(lc * lit.rgb, (dot(lc, LUMINANCE_VECTOR)) * lit.a);
}

float4 plight_local(float m, float3 pnt, float3 normal, float4 c_tex,
                    float3 light_position, float light_range_rsq, out float rsqr)
{
    float3 d   = atmos_light_vec(m, pnt, float4(light_position, light_range_rsq));
    float  att = plight_local_att_d(d, light_range_rsq, rsqr);
    return plight_local_shade_d(m, pnt, normal, c_tex, d, att);
}

float3 specular_phong(float3 pnt, float3 normal, float3 light_direction)
{
    float3 N    = normalize(normal);
    float3 V    = normalize(-pnt);
    float3 L    = normalize(-light_direction);
    float3 H    = normalize(V + L);
    float nDotL = saturate(dot(N, L));
    float nDotH = saturate(dot(N, H));
    float nDotV = max(1e-5f, saturate(dot(N, V)));
    float vDotH = saturate(dot(V, H));
    return SRGBToLinear(L_sun_color.rgb) * Lit_GGX(nDotL, nDotH, nDotV, vDotH, 0.02f, 0.1f);
}

half4 blendp(half4 value, float4 tcp) { return value; }
half4 blend (half4 value, float2 tc)  { return value; }

float3 atmos_grass_canopy_n(float m, float4 c_tex, float3 N)
{
    [branch] if (abs(m - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E && (flora_is_grass(c_tex, m) || (!atmos_flora_pbr(m) && (flora_code(c_tex) & 32u) != 0u)))
        return normalize(mul((float3x3)m_V, float3(0.0f, 1.0f, 0.0f)));
    return N;
}

#endif