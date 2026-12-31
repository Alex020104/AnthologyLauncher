/**
 * @ Description: Enhanced Shaders and Color Grading 1.10
 * @ Author: https://www.moddb.com/members/kennshade
 * @ Mod: https://www.moddb.com/mods/stalker-anomaly/addons/screen-space-shaders
 */

#ifndef HMODEL_H
#define HMODEL_H

#include "atmos_shared.h"
#include "atmos_features.h"

#define CUBE_MIPS 5
#define CUBE_IRR_MIP 6

#define CMFT_GLOSS_SCALE 10.0f
#define CMFT_GLOSS_BIAS   1.0f
#define HM_WIDEN_ROUGH    0.6148f

#define HORIZON_SLACK_HUD 0.15f

static float3 hm_geo_dPx = 0;
static float3 hm_geo_dPy = 0;
static float  hm_geo_ulp = 0;

#ifndef USE_MSAA
void hm_geo_gather(float2 pix, out float3 dPx, out float3 dPy)
{
    float2 gc = (pix + 0.5f) * screen_res.zw;
    float4 g0 = s_position.GatherBlue(smp_rtlinear, gc);
    float4 g1 = s_position.GatherBlue(smp_rtlinear, gc, int2(-1, -1));

    float3 pc = g0.w * float3((pix                     ) * pos_decompression_params.zw - pos_decompression_params.xy, 1.0f);
    float3 pr = g0.z * float3((pix + float2( 1.0f, 0.0f)) * pos_decompression_params.zw - pos_decompression_params.xy, 1.0f);
    float3 pd = g0.x * float3((pix + float2( 0.0f, 1.0f)) * pos_decompression_params.zw - pos_decompression_params.xy, 1.0f);
    float3 pl = g1.x * float3((pix + float2(-1.0f, 0.0f)) * pos_decompression_params.zw - pos_decompression_params.xy, 1.0f);
    float3 pu = g1.z * float3((pix + float2( 0.0f,-1.0f)) * pos_decompression_params.zw - pos_decompression_params.xy, 1.0f);

    float3 l = pc - pl;
    float3 r = pr - pc;
    float3 u = pc - pu;
    float3 d = pd - pc;
    dPx = (abs(l.z) < abs(r.z)) ? l : r;
    dPy = (abs(u.z) < abs(d.z)) ? u : d;
}
#endif

static float g_specaa_amb_var = 0.0f;

void hm_geo_setup(float3 P, float2 pix)
{
#if ATMOS_HORIZON
#ifndef USE_MSAA
    float3 dPx, dPy;
    hm_geo_gather(pix, dPx, dPy);
#else
    float3 dPx = ddx(P);
    float3 dPy = ddy(P);
#endif
    float3 ng  = cross(dPy, dPx);
    bool ng_ok = max(abs(dPx.z), abs(dPy.z)) < 0.04f * P.z && dot(ng, ng) > 1e-8f * dot(dPx, dPx) * dot(dPy, dPy);
    hm_geo_dPx = ng_ok ? dPx : 0;
    hm_geo_dPy = ng_ok ? dPy : 0;
    hm_geo_ulp = exp2(floor(log2(max(P.z, 1e-4f))) - 10.0f);
#endif
}

#define HO_LOBE_K 4.75f
#define HO_LOBE_MIN 0.1f

float ho_vis_lobe_pre(float3 R, float3 n_geo, float3 V, float inv_w, float inv_fs, float slack)
{
    n_geo = normalize(n_geo);
    n_geo = (dot(n_geo, V) > 0.0f) ? -n_geo : n_geo;
    float f_g = saturate(0.5f + 0.5f * (dot(R, n_geo) + slack) * inv_w);
    return saturate(f_g * inv_fs);
}

float ho_vis_lobe(float3 R, float3 n_geo, float3 n_sh, float3 V, float rough, float slack)
{
    float w      = max(sin(min(HO_LOBE_K * atan(rough * rough), 1.5f)), HO_LOBE_MIN);
    float inv_w  = rcp(w);
    float f_s    = saturate(0.5f + 0.5f * dot(R, n_sh) * inv_w);
    return ho_vis_lobe_pre(R, n_geo, V, inv_w, rcp(max(f_s, 1e-3f)), slack);
}

#define HUD_ENVS_NONMETAL 0.14f
#define HUD_ENVS_METAL 0.09f

#define HUD_PBR_ENVS_NONMETAL 0.14f
#define HUD_PBR_ENVS_METAL 0.09f
#define HUD_GROUND_RATIO 0.535f
#define HUD_GROUND_REFL 0.88f

#include "ssfx_il_shared.h"
#include "pbr_cubemap_check.h"
#include "pbr_brdf_terrain.h"
#include "pbr_skin.h"
#include "atmos_cloth.h"
#include "atmos_specaa.h"

void hm_specaa_setup(float3 n, float m)
{
    g_specaa_amb_var = atmos_specaa_var(normalize(n), m);
}

float SpecularOcclusion(float NdotV, float ao, float a)
{
    return saturate(pow(NdotV + ao, exp2(-16.0f * a - 1.0f)) - 1.0f + ao);
}

#define HM_SO_STRENGTH 0.5f
#define HM_SO_AO_POW 0.8f
#define HM_SO_SPREAD 1.5f

float hm_horizon_x(float y)
{
    y = clamp(y, 1e-6f, 0.5f);
    return min(sqrt(3.0f * y) * (1.0f + y * (0.339717f + y * (-0.166176f + y * 1.200131f))), 1.5707964f);
}

float hm_open_at(float phi, float ao)
{
    phi = clamp(phi, 0.0f, 1.5707964f);
    if (ao >= 0.5f)
        return saturate(phi / max(hm_horizon_x(1.0f - ao), 1e-4f));
    float tb = max(hm_horizon_x(ao), 1e-4f);
    return saturate(1.0f - (1.5707964f - phi) / tb);
}

float SpecularOcclusionHorizon(float ao, float rough, float NdotV, float spread)
{
    if (ao >= 0.9999f)
        return 1.0f;
    float x = clamp(rough, 0.1f, 1.0f);
    float y = asin(saturate(NdotV)) * 0.63661977f;
    float mu0 = +0.055454f + y * (+0.777611f + y * (+4.784300f + y * (-8.897279f + y * (+6.354194f + y * (-1.585086f)))));
    float mu1 = -0.685830f + y * (-3.427609f + y * (+4.420636f + y * (+4.862357f + y * (-4.290008f))));
    float mu2 = +9.078545f + y * (-4.727462f + y * (-16.040506f + y * (+5.267955f)));
    float mu3 = -14.744040f + y * (+16.858655f + y * (+4.166342f));
    float mu4 = +8.009407f + y * (-8.355393f);
    float mu5 = -1.138187f;
    float mu = mu0 + x * (mu1 + x * (mu2 + x * (mu3 + x * (mu4 + x * (mu5)))));
    float sd0 = -0.026401f + y * (-0.721878f + y * (+3.815049f + y * (-6.752339f + y * (+5.340368f + y * (-1.622245f)))));
    float sd1 = +1.189019f + y * (-2.559211f + y * (-2.052078f + y * (+4.939896f + y * (-1.881956f))));
    float sd2 = +1.310775f + y * (+9.920928f + y * (-3.821213f + y * (-0.683989f)));
    float sd3 = -8.261890f + y * (-9.656708f + y * (+2.885642f));
    float sd4 = +9.907361f + y * (+2.836024f);
    float sd5 = -3.748705f;
    float sd = sd0 + x * (sd1 + x * (sd2 + x * (sd3 + x * (sd4 + x * (sd5)))));
    float k  = 1.7320508f * max(sd, 0.0f) * spread;
    float3 ph = float3(mu - k, mu, mu + k);
    float3 w  = float3(1.0f, 4.0f, 1.0f) * step(1e-4f, ph);
    float  ws = w.x + w.y + w.z;
    float3 op = float3(hm_open_at(ph.x, ao), hm_open_at(ph.y, ao), hm_open_at(ph.z, ao));
    return (ws > 0.0f) ? dot(w, op) / ws : 1.0f;
}

TextureCube env_s0;
TextureCube env_s1;

uniform float4 env_color;

#define ATMOS_CUBE_SKYCOL  0.5f
#define ATMOS_BNC_CUBEGND  0.35f
#define ATMOS_BVIS_OPEN    0.8f
#define ATMOS_BVIS_WALL    0.65f
#define ATMOS_BHUD_OPEN    0.35f
#define ATMOS_GRASS_SHEEN  1.0f

static float3 g_hm_sky_lin = -1.0f;

float atmos_sky_vis(float h, float ny)
{
    float th = acos(clamp(ny, -1.0f, 1.0f)) * 0.63661977f;
    float f  = (th <= 1.0f) ? lerp(1.0f, ATMOS_BVIS_WALL, th) : lerp(ATMOS_BVIS_WALL, 0.0f, th - 1.0f);
    return saturate(h / max(ATMOS_BVIS_OPEN * f, 1e-3f));
}

float3 hm_env_sample(float3 dir, float mip)
{
    return lerp(env_s0.SampleLevel(smp_base, dir, mip).rgb,
                env_s1.SampleLevel(smp_base, dir, mip).rgb, env_color.w);
}

float3 hm_cube_neutral_from(float3 e_up)
{
    float3 k    = clamp(dot(e_up, LUMINANCE_VECTOR) / max(e_up, 1e-4f), 0.25f, 4.0f);
    return lerp(k, 1.0f, ATMOS_CUBE_SKYCOL);
}

float3 hm_cube_neutral()
{
    return hm_cube_neutral_from(SRGBToLinear(hm_env_sample(float3(0.0f, 1.0f, 0.0f), CUBE_IRR_MIP)));
}

#define HM_AMB_ENGINE_SCALE  2.0f

#define HUD_HORIZON_LO -0.2f
#define HUD_HORIZON_HI 0.26f
#define HUD_HORIZON_FEATHER 0.2f
#define HUD_HORIZON_TAPS     6
#define HUD_HORIZON_MEAN_MIP 4.0f
#define HUD_HORIZON_KERNEL   2.0f
#define HUD_HORIZON_GAIN_MAX 1.1f
float hud_horizon_band(float y)
{
    float k = saturate(min((y - (HUD_HORIZON_LO - HUD_HORIZON_FEATHER)) / HUD_HORIZON_FEATHER,
                           ((HUD_HORIZON_HI + HUD_HORIZON_FEATHER) - y) / HUD_HORIZON_FEATHER));
    return k * k * (3.0f - 2.0f * k);
}

float hm_hud_envs(float metal, bool pbr)
{
    return pbr ? lerp(HUD_PBR_ENVS_NONMETAL, HUD_PBR_ENVS_METAL, metal)
               : lerp(HUD_ENVS_NONMETAL,     HUD_ENVS_METAL,     metal);
}

static float3 hm_bounce_response = 0;

static float hm_ssr_intensity = 1.0f;
static float hm_ao = 1.0f;

float3 ao_multibounce(float v, float3 albedo)
{
    float3 a =  2.0404f * albedo - 0.3324f;
    float3 b = -4.7951f * albedo + 0.6417f;
    float3 c =  2.7552f * albedo + 0.6903f;
    return max(v, ((v * a + b) * v + c) * v);
}

static float  g_lad_vis_sky = 0.0f;
static float3 g_lad_e_dn    = 0.0f;
static float3 g_hm_e_up     = 0.0f;

float3 hm_ground_keep(float3 e_g, float ff)
{
    float3 e_sky = min(e_g, ATMOS_BNC_GROUND * g_hm_e_up * ff);
    return e_sky + (e_g - e_sky) * ATMOS_BNC_CUBEGND;
}

void hm_lad_parts(float3 d, out float3 e_s, out float3 e_g, out float ff)
{
    float3 c = SRGBToLinear(hm_env_sample(d, CUBE_IRR_MIP));
    ff  = saturate(0.5f - 0.5f * d.y);
    e_g = g_lad_e_dn * ff;
    e_s = max(c - e_g, 0.0f);
}

float3 hm_lad_face(float3 d, float vis, float3 env_col_lin, float3 amb_col_lin)
{
    float3 e_s, e_g;
    float  ff;
    hm_lad_parts(d, e_s, e_g, ff);
    return (e_s * g_lad_vis_sky + hm_ground_keep(e_g, ff) * vis) * env_col_lin + amb_col_lin;
}

struct HmMaterial
{
    float3 albedo;
    float3 specular;
    float  rough;
    float  metal;
    bool   terrain;
    bool   flora;
    bool   hud;
    bool   hud_pbr;
    float  skin;
    bool   world_pbr;
    bool   flora_pbr;
    float  leaf_w;
    bool   grass_sheen;
    bool   cloth;
    float  grass_res;
    bool   terrain_pbr;
    float  puddle;
};

HmMaterial hm_material(float m, float4 alb_gloss)
{
    HmMaterial M;
    M.terrain = SSFX_IS_TERRAIN(m);
    M.flora   = (!M.terrain) && (abs(m - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E);
    M.hud     = (!M.terrain) && (!M.flora) && atmos_is_hud_mtl(m);
    M.hud_pbr = M.hud && hud_mtl_pbr(m);
    M.skin    = (M.hud_pbr || (!M.terrain && !M.flora && !M.hud && atmos_world_pbr(m))) ? atmos_pbr_sss(alb_gloss) : 0.0f;
    M.puddle  = M.terrain ? terrain_puddle(alb_gloss, m) : 0.0f;
    M.world_pbr   = !M.terrain && !M.flora && !M.hud && atmos_world_pbr(m);
    M.flora_pbr   = M.flora && atmos_flora_pbr(m);
    M.leaf_w      = M.flora ? flora_leaf_w(alb_gloss, m) : 1.0f;
    M.grass_sheen = M.flora && flora_is_grass(alb_gloss, m);
    M.grass_res   = 0.0f;
    g_flora_lad   = M.flora_pbr ? (M.grass_sheen ? 0.8f : 0.0f) : 0.35f;
    M.terrain_pbr = M.terrain && terrain_is_pbr(m);
    M.cloth       = (M.hud_pbr || M.world_pbr) && atmos_pbr_cloth(alb_gloss);

    float3 albedo, specular;
    float  rough;
    float  surf_metal = 0.0f;

    if (M.terrain)
    {
        albedo   = terrain_calc_albedo  (alb_gloss, m);
        specular = terrain_calc_specular(alb_gloss, m);
        rough    = terrain_calc_rough   (alb_gloss, m);
    }
    else if (M.flora)
    {
        albedo   = flora_calc_albedo  (alb_gloss, m);
        specular = flora_calc_specular(alb_gloss, m);
        rough    = flora_calc_rough   (alb_gloss, m);
    }
    else if (M.hud)
    {
        MatParams P = hud_calc_all(alb_gloss, m);
        albedo     = P.albedo;
        specular   = P.specular;
        rough      = P.rough;
        surf_metal = P.metalness;
    }
    else
    {
        MatParams P = calc_char_all(alb_gloss, m);
        albedo     = P.albedo;
        specular   = P.specular;
        rough      = P.rough;
        surf_metal = P.metalness;
    }

    M.albedo   = albedo;
    M.specular = specular;
    M.rough    = rough;
    M.metal    = surf_metal;
    return M;
}

#define FLORA_ENVS_CUT 0.00f
#define TERRAIN_ENVS_CUT 0.3f
#define WORLD_ENVS_NONMETAL_CUT 0.0f

static float3 g_rs_sheen = 0.0f;
static float3 g_rs_blade = 0.0f;
static float  g_rs_w     = 0.0f;
static float  g_rs_cut   = 1.0f;
static float3 g_rs_leaf  = 0.0f;

void hm_response(HmMaterial M, float4 alb_gloss, float3 V, float3 nw, out float3 Rd, out float3 Rs)
{
    [branch]
    if (M.cloth)
    {
        float  nv    = saturate(abs(dot(nw, V)));
        float  a     = cloth_alpha(M.rough);
        float3 sheen = cloth_sheen(M.specular, M.albedo, M.rough, a);
        Rd = (Amb_Diffuse_Uncoated(M.rough, nv) + Amb_Diffuse_MS(nv, M.rough, saturate(M.albedo))) * M.albedo;
        float  Ev    = cloth_E(nv, a);
        Rd *= cloth_diffuse_share(sheen, Ev, cloth_E_avg(a));
        Rs  = sheen * Ev;
    }
    else
    {
        float3 nr = nw;
        bool leaf_nr = M.flora && (!M.flora_pbr || M.leaf_w > 0.5f);
        if (leaf_nr)
        {
            float  nv = flora_leaf_nv(V);
            float3 p  = nw - V * dot(nw, V);
            p  = (dot(p, p) > 1e-6f) ? normalize(p) : normalize(cross(V, float3(0.0f, 0.0f, 1.0f)) + 1e-4f);
            nr = V * nv + p * sqrt(saturate(1.0f - nv * nv));
        }
        Amb_Response(M.rough, M.albedo, M.specular, V, nr, M.metal, Rd, Rs);
        if (M.flora && !M.flora_pbr)
        {
            float  nv_l = flora_leaf_nv(V);
            float2 AB_l = GGXEnvironmentBRDFScaleBias(max(1e-5f, saturate(abs(nv_l))), M.rough);
            float3 rs_l = M.specular * AB_l.x + AB_l.y * f90_rough_kill_amb(M.rough);
#if !ATMOS_HORIZON
            float  hz_l = saturate(nv_l * 1.3f + 0.3f);
            rs_l *= lerp(1.0f, lerp(0.7f, 1.0f, hz_l * hz_l), 1.0f - M.rough);
#endif
            g_rs_leaf = rs_l;
        }
        [branch]
        if (M.grass_sheen)
        {
            float3 rs_blade = Rs;
            if (leaf_nr)
            {
                float  dnv_b = dot(nw, V);
                float2 AB_b  = GGXEnvironmentBRDFScaleBias(max(1e-5f, saturate(abs(dnv_b))), M.rough);
                rs_blade = M.specular * AB_b.x + AB_b.y * f90_rough_kill_amb(M.rough);
#if !ATMOS_HORIZON
                float  hz_b = saturate(dnv_b * 1.3f + 0.3f);
                rs_blade *= lerp(1.0f, lerp(0.7f, 1.0f, hz_b * hz_b), 1.0f - M.rough);
#endif
            }
            float nv = saturate(abs(dot(float3(0.0f, 1.0f, 0.0f), V)));
            float k  = min(grass_sheen_k(M.rough), 1.25f);
            Rs = M.specular * grass_sheen_Ea(nv, k) + grass_sheen_Eb(nv, k);
            g_rs_sheen = Rs;
            g_rs_blade = rs_blade;
            g_rs_w     = M.grass_res;
            Rs = lerp(Rs, rs_blade, g_rs_w);
        }
    }

    bool  m_world_pseudo = !M.terrain && !M.flora && !M.hud && !M.world_pbr;
    float flora_cut      = (M.flora   && !M.flora_pbr)   ? FLORA_ENVS_CUT   : 0.0f;
    float terrain_cut    = (M.terrain && !M.terrain_pbr) ? TERRAIN_ENVS_CUT * (1.0f - M.puddle) : 0.0f;
    float hud_cut        = M.hud ? hm_hud_envs(M.metal, M.hud_pbr) : 0.0f;
    float world_cut      = m_world_pseudo ? WORLD_ENVS_NONMETAL_CUT * (1.0f - M.metal) * smoothstep(0.15f, 0.55f, M.rough) : 0.0f;
    g_rs_cut = (1.0f - flora_cut) * (1.0f - terrain_cut) * (1.0f - hud_cut) * (1.0f - world_cut);
    Rs *= g_rs_cut;
    g_rs_leaf *= g_rs_cut;

    Rs *= 1.0f - M.puddle * saturate(hm_ssr_intensity);
}

void hm_weather_colors(out float3 env_col_lin, out float3 amb_col_lin)
{
    float3 env_prev = env_color.rgb;
    float3 amb_prev = SRGBToLinear(max(L_ambient.rgb, 0.0f));
    float3 env_tint = SRGBToLinear(max(L_hemi_color.rgb, 0.0f));
    float3 amb_tint = SRGBToLinear(max(L_ambient.rgb, 0.0f) / HM_AMB_ENGINE_SCALE);
    env_col_lin = env_tint * (dot(env_prev, LUMINANCE_VECTOR) / max(dot(env_tint, LUMINANCE_VECTOR), 1e-6f));
    amb_col_lin = amb_tint * (dot(amb_prev, LUMINANCE_VECTOR) / max(dot(amb_tint, LUMINANCE_VECTOR), 1e-6f));
    env_col_lin *= ATMOS_CUBE_LEVEL;
}

struct HmRefl
{
    float3 env_s;
    float3 amb_fill;
    float3 so_ao3;
    float  spec_occ;
    float  vis;
    float  ao;
    float3 nw;
    float3 nwRemap;
    float3 v2Pnt;
};

HmRefl hm_reflection(HmMaterial M, float h, float3 Pnt, float3 normal, float ao_in, float3 env_col_lin, float3 amb_col_lin, bool need_s)
{
    bool   m_flora    = M.flora;
    bool   m_hud      = M.hud;
    float3 specular   = M.specular;
    float  rough      = M.rough;

    float rough2      = rough * rough;
    float rough4      = max(rough2 * rough2, 1e-6f);
    float blinn_power = 2.0f / rough4 - 2.0f;
    float phong_power = max(blinn_power * 0.25f - 1.0f, 2.0f);
    float RoughMip    = (float)CUBE_MIPS * (1.0f - (log2(phong_power) - CMFT_GLOSS_BIAS) / CMFT_GLOSS_SCALE);
    RoughMip          = clamp(RoughMip, 0.0f, (float)CUBE_MIPS);

    normal = normalize(normal);
    float3 nw      = normalize(mul((float3x3)m_inv_V, normal));
    float3 nwRemap = nw;

    Pnt = normalize(Pnt);

    float  hud_hs  = m_hud ? atmos_hud_view_scale() : 1.0f;
    float3 Vhud    = normalize(float3(Pnt.xy * hud_hs, Pnt.z));
    float3 v2Pnt   = mul((float3x3)m_inv_V, Pnt);

    float3 vreflectRemap = getSpecularDominantDir(nwRemap, normalize(reflect(v2Pnt, nw)), rough);

    if (m_flora && !M.flora_pbr)
    {
        float side = clamp(dot(nwRemap, -v2Pnt) * 8.0f, -1.0f, 1.0f);
        vreflectRemap = getSpecularDominantDir(nwRemap * side, normalize(reflect(v2Pnt, nw)), rough);
    }

    float3 env_s = 0.0f;
    [branch]
    if (!M.cloth && need_s)
    {
        float sampleMip = (rough > HM_WIDEN_ROUGH)
                        ? ((float)CUBE_MIPS + saturate((rough - HM_WIDEN_ROUGH) / (1.0f - HM_WIDEN_ROUGH)))
                        : RoughMip;
        float3 env_s_raw = hm_env_sample(vreflectRemap, sampleMip);

        float hz_k    = 0.0f;
        float hz_gain = 1.0f;
        [branch]
        if (m_hud)
        {
            float3 rd = normalize(vreflectRemap);
            hz_k = hud_horizon_band(rd.y);
            [branch]
            if (hz_k > 0.0f)
            {
                float  lvl = HUD_HORIZON_MEAN_MIP;
                float  r   = sqrt(saturate(1.0f - rd.y * rd.y));
                float2 hd  = rd.xz / max(r, 1e-4f);
                float  la  = 0.0f, lm = 0.0f, wm = 0.0f;
                [loop]
                for (int i = 0; i < HUD_HORIZON_TAPS; i++)
                {
                    float  sa, ca;
                    sincos(i * (6.2831853f / HUD_HORIZON_TAPS), sa, ca);
                    float3 d  = float3(ca * r, rd.y, sa * r);
                    float  l  = dot(SRGBToLinear(hm_env_sample(d, lvl)), LUMINANCE_VECTOR);
                    float  w  = pow(saturate(dot(float2(ca, sa), hd)), HUD_HORIZON_KERNEL);
                    la += l;
                    lm += l * w;
                    wm += w;
                }
                la *= 1.0f / HUD_HORIZON_TAPS;
                lm /= max(wm, 1e-4f);
                hz_gain = lerp(1.0f, clamp(la / max(lm, 1e-4f), 1.0f / HUD_HORIZON_GAIN_MAX, HUD_HORIZON_GAIN_MAX), hz_k);
            }
        }

        env_s = SRGBToLinear(env_s_raw) * hz_gain;
    }

    float vis      = saturate(h);
    if (m_hud && M.hud_pbr)
        vis = saturate(vis / ATMOS_BHUD_OPEN);
    float NdotV    = m_flora ? saturate(abs(dot(nw, -v2Pnt))) : saturate(dot(nw, -v2Pnt));
    if (m_flora && (!M.flora_pbr || M.leaf_w > 0.5f))
        NdotV = flora_leaf_nv(-v2Pnt);
    float spec_occ = SpecularOcclusion(NdotV, vis, rough2);
    float ao       = ao_in;
    float ao_so    = pow(ao, HM_SO_AO_POW);
    float so_ao    = SpecularOcclusion(NdotV, ao_so, rough2);
    [branch] if (ao_so < 0.9999f)
        so_ao = saturate(lerp(so_ao, SpecularOcclusionHorizon(ao_so, rough, NdotV, HM_SO_SPREAD), HM_SO_STRENGTH));
    float3 so_ao3  = ao_multibounce(so_ao, saturate(specular));

    [branch]
    if (!M.cloth && need_s)
    {
        env_s *= env_col_lin * spec_occ * so_ao3;

        float lobe_w = 0.0f;
        if (m_hud)
        {
            float occ = 1.0f - HUD_GROUND_REFL;
            lobe_w = max(sin(min(HO_LOBE_K * atan(rough2), 1.5f)), HO_LOBE_MIN);
            float below = 1.0f - smoothstep(-lobe_w, lobe_w, normalize(vreflectRemap).y);
            env_s *= 1.0f - occ * below;
        }

#if ATMOS_HORIZON
        if (dot(hm_geo_dPx, hm_geo_dPx) > 0.0f && !m_flora)
        {
            float3 Vt = Vhud;
            float3 Rv = reflect(Vt, normal);
            float3 a  = float3(hm_geo_dPx.xy * hud_hs, hm_geo_dPx.z);
            float3 b  = float3(hm_geo_dPy.xy * hud_hs, hm_geo_dPy.z);
            float  slack   = m_hud ? HORIZON_SLACK_HUD : 0.0f;
            float  w       = m_hud ? lobe_w : max(sin(min(HO_LOBE_K * atan(rough2), 1.5f)), HO_LOBE_MIN);
            float  inv_w   = rcp(w);
            float  inv_fs  = rcp(max(saturate(0.5f + 0.5f * dot(Rv, normal) * inv_w), 1e-3f));
            float  horizon = ho_vis_lobe_pre(Rv, cross(b, a), Vt, inv_w, inv_fs, slack);
            if (m_hud)
            {
                float3 du = (Vt / Vt.z) * hm_geo_ulp;
                horizon = max(horizon, ho_vis_lobe_pre(Rv, cross(b, a + du), Vt, inv_w, inv_fs, slack));
                horizon = max(horizon, ho_vis_lobe_pre(Rv, cross(b, a - du), Vt, inv_w, inv_fs, slack));
                horizon = max(horizon, ho_vis_lobe_pre(Rv, cross(b + du, a), Vt, inv_w, inv_fs, slack));
                horizon = max(horizon, ho_vis_lobe_pre(Rv, cross(b - du, a), Vt, inv_w, inv_fs, slack));
            }

            env_s *= ao_multibounce(horizon, saturate(specular));
        }
#endif
    }

    float3 amb_fill = amb_col_lin * (m_hud ? 1.0f - spec_occ : 1.0f);
    if (!m_hud)
        env_s += amb_fill * so_ao3;

    HmRefl O;
    O.env_s    = env_s;
    O.amb_fill = amb_fill;
    O.so_ao3   = so_ao3;
    O.spec_occ = spec_occ;
    O.vis      = vis;
    O.ao       = ao;
    O.nw       = nw;
    O.nwRemap  = nwRemap;
    O.v2Pnt    = v2Pnt;
    return O;
}

float3 hm_reflection_ssr(HmMaterial M, float h, float3 Pnt, float3 normal, float3 env_col_lin, float3 amb_col_lin)
{
    bool   m_flora    = M.flora;
    bool   m_hud      = M.hud;
    float  rough      = M.rough;
    float  rough2     = rough * rough;
    float  rough4     = max(rough2 * rough2, 1e-6f);
    float  phong_pow  = max((2.0f / rough4 - 2.0f) * 0.25f - 1.0f, 2.0f);
    float  RoughMip   = clamp((float)CUBE_MIPS * (1.0f - (log2(phong_pow) - CMFT_GLOSS_BIAS) / CMFT_GLOSS_SCALE), 0.0f, (float)CUBE_MIPS);
    normal = normalize(normal);
    float3 nw = normalize(mul((float3x3)m_inv_V, normal));
    Pnt = normalize(Pnt);
    float3 v2Pnt  = mul((float3x3)m_inv_V, Pnt);
    float3 vrefl  = getSpecularDominantDir(nw, normalize(reflect(v2Pnt, nw)), rough);
    if (m_flora && !M.flora_pbr)
    {
        float side = clamp(dot(nw, -v2Pnt) * 8.0f, -1.0f, 1.0f);
        vrefl = getSpecularDominantDir(nw * side, normalize(reflect(v2Pnt, nw)), rough);
    }
    float  sampleMip = (rough > HM_WIDEN_ROUGH) ? ((float)CUBE_MIPS + saturate((rough - HM_WIDEN_ROUGH) / (1.0f - HM_WIDEN_ROUGH))) : RoughMip;
    float3 env_s     = SRGBToLinear(hm_env_sample(vrefl, sampleMip));
    float  vis       = (m_hud && M.hud_pbr) ? saturate(saturate(h) / ATMOS_BHUD_OPEN) : saturate(h);
    float  NdotV     = (m_flora && (!M.flora_pbr || M.leaf_w > 0.5f)) ? flora_leaf_nv(-v2Pnt) : (m_flora ? saturate(abs(dot(nw, -v2Pnt))) : saturate(dot(nw, -v2Pnt)));
    float  spec_occ  = SpecularOcclusion(NdotV, vis, rough2);
    env_s *= env_col_lin * spec_occ;
    [branch] if (m_hud)
    {
        float lobe_w = max(sin(min(HO_LOBE_K * atan(rough2), 1.5f)), HO_LOBE_MIN);
        float below  = 1.0f - smoothstep(-lobe_w, lobe_w, normalize(vrefl).y);
        env_s *= 1.0f - (1.0f - HUD_GROUND_REFL) * below;
    }
    else
    {
        env_s += amb_col_lin;
    }
    return env_s;
}

float3 hm_reflection_world(float3 specular, float rough, float vis, float3 Pnt_n, float3 normal_n, float3 nw, float3 v2Pnt, float ao_in, float3 env_col_lin, float3 amb_col_lin)
{
    float rough2      = rough * rough;
    float rough4      = max(rough2 * rough2, 1e-6f);
    float blinn_power = 2.0f / rough4 - 2.0f;
    float phong_power = max(blinn_power * 0.25f - 1.0f, 2.0f);
    float RoughMip    = clamp((float)CUBE_MIPS * (1.0f - (log2(phong_power) - CMFT_GLOSS_BIAS) / CMFT_GLOSS_SCALE), 0.0f, (float)CUBE_MIPS);
    float3 vreflectRemap = getSpecularDominantDir(nw, normalize(reflect(v2Pnt, nw)), rough);
    float sampleMip   = (rough > HM_WIDEN_ROUGH) ? ((float)CUBE_MIPS + saturate((rough - HM_WIDEN_ROUGH) / (1.0f - HM_WIDEN_ROUGH))) : RoughMip;
    float3 env_s      = SRGBToLinear(hm_env_sample(vreflectRemap, sampleMip));
    float NdotV       = saturate(dot(nw, -v2Pnt));
    float spec_occ    = SpecularOcclusion(NdotV, vis, rough2);
    float ao_so       = pow(ao_in, HM_SO_AO_POW);
    float so_ao       = SpecularOcclusion(NdotV, ao_so, rough2);
    [branch] if (ao_so < 0.9999f)
        so_ao = saturate(lerp(so_ao, SpecularOcclusionHorizon(ao_so, rough, NdotV, HM_SO_SPREAD), HM_SO_STRENGTH));
    float3 so_ao3     = ao_multibounce(so_ao, saturate(specular));
    env_s *= env_col_lin * spec_occ * so_ao3;
#if ATMOS_HORIZON
    if (dot(hm_geo_dPx, hm_geo_dPx) > 0.0f)
    {
        float3 Rv      = reflect(Pnt_n, normal_n);
        float  w       = max(sin(min(HO_LOBE_K * atan(rough2), 1.5f)), HO_LOBE_MIN);
        float  inv_w   = rcp(w);
        float  inv_fs  = rcp(max(saturate(0.5f + 0.5f * dot(Rv, normal_n) * inv_w), 1e-3f));
        float  horizon = ho_vis_lobe_pre(Rv, cross(hm_geo_dPy, hm_geo_dPx), Pnt_n, inv_w, inv_fs, 0.0f);
        env_s *= ao_multibounce(horizon, saturate(specular));
    }
#endif
    return env_s + amb_col_lin * so_ao3;
}

void hmodel
(
    out float3 hdiffuse, out float3 hspecular,
    float m, float h, float4 alb_gloss, float3 Pnt, float3 normal
)
{
    g_terrain_nv = saturate(dot(normalize(normal), -normalize(Pnt)));
    HmMaterial M = hm_material(m, alb_gloss);
    M.grass_res  = atmos_grass_resolved(Pnt.z);
    bool pflora_grass_hm = M.flora && !M.flora_pbr && ((flora_code(alb_gloss) & 32u) != 0u);
    g_specaa_flora = M.flora ? 1.0f : 0.0f;
    g_specaa_grass_k = (M.flora && !M.flora_pbr) ? 0.25f : -1.0f;
    g_specaa_water = M.puddle;
    M.rough      = specaa_widen(M.rough, g_specaa_amb_var);

    bool   m_terrain  = M.terrain;
    bool   m_flora    = M.flora;
    bool   m_hud      = M.hud;
    float3 albedo     = M.albedo;
    float3 specular   = M.specular;
    float  rough      = M.rough;
    float  surf_metal = M.metal;

    float3 env_col_lin, amb_col_lin;
    hm_weather_colors(env_col_lin, amb_col_lin);
    float3 env_spec_lin = (g_hm_sky_lin.x >= 0.0f) ? g_hm_sky_lin * ATMOS_REFL_LEVEL : env_col_lin * (ATMOS_REFL_LEVEL / ATMOS_CUBE_LEVEL);
    g_hm_e_up = SRGBToLinear(hm_env_sample(float3(0.0f, 1.0f, 0.0f), CUBE_IRR_MIP));
    env_col_lin *= hm_cube_neutral_from(g_hm_e_up);

    float ao_in = saturate(hm_ao);
    float slot_idA = 0.0f, slot_idB = 0.0f, slot_w = 0.0f;
    bool  m_dual   = !m_terrain && !m_flora && !m_hud && !atmos_world_pbr(m) && world_slot_dual(m, slot_idA, slot_idB, slot_w);
    bool  need_s   = !(m_dual || (m_flora && !M.flora_pbr));
    HmRefl Rf = hm_reflection(M, h, Pnt, normal, ao_in, env_spec_lin, amb_col_lin, need_s);
    float3 nw       = Rf.nw;
    float3 nwRemap  = Rf.nwRemap;
    float3 v2Pnt    = Rf.v2Pnt;
    float  vis      = Rf.vis;
    float  spec_occ = Rf.spec_occ;
    float3 so_ao3   = Rf.so_ao3;
    float  ao       = Rf.ao;
    float3 env_s    = Rf.env_s;

    g_lad_e_dn = SRGBToLinear(hm_env_sample(float3(0.0f, -1.0f, 0.0f), CUBE_IRR_MIP));

    float3 env_d = 0.0f;
    if (!m_flora || !M.flora_pbr || M.leaf_w < 0.999f || M.cloth)
    {
        env_d = SRGBToLinear(hm_env_sample(nwRemap, CUBE_IRR_MIP));
        float3 e_dn = g_lad_e_dn;

        [branch]
        if (m_hud)
        {
            float  ff  = saturate(0.5f - 0.5f * nwRemap.y);
            float3 e_g = e_dn * ff;
            float3 e_s = max(env_d - e_g, 0.0f);
            env_d = (e_s + hm_ground_keep(e_g, ff) * HUD_GROUND_RATIO) * env_col_lin * vis;
        }
        else
        {
            float  ff  = saturate(0.5f - 0.5f * nwRemap.y);
            float3 e_g = e_dn * ff;
            float3 e_s = max(env_d - e_g, 0.0f);
            float  v_s = atmos_sky_vis(vis, nwRemap.y);
            env_d = (e_s * v_s + hm_ground_keep(e_g, ff) * vis) * env_col_lin;
        }

        env_d += amb_col_lin;
    }

    float3 Rd = 0.0f, Rs = 0.0f;
    [branch]
    if (!m_dual)
        hm_response(M, alb_gloss, -v2Pnt, nw, Rd, Rs);

    float3 ao_mb = ao_multibounce(ao, saturate(albedo));
    hdiffuse = env_d * Rd * ao_mb;

    [branch]
    if (M.skin > 0.0f)
    {
        float3 env_bk = SRGBToLinear(hm_env_sample(-nwRemap, CUBE_IRR_MIP));
        env_bk = env_bk * env_col_lin * vis + amb_col_lin;
        hdiffuse = skin_ambient(env_d, env_bk, M.skin) * Rd * ao_mb;
    }

    hspecular = env_s * Rs;
    if (M.cloth)
        hspecular = env_d * Rs * (so_ao3 * lerp(1.0f, 1.0f - 0.55f * 0.60f, saturate(rain_params.y) * vis));
    [branch] if (M.grass_sheen)
    {
        float3 env_avg = g_hm_e_up * env_spec_lin * spec_occ * so_ao3;
        hspecular = (env_avg * g_rs_sheen * (1.0f - g_rs_w) + env_s * g_rs_blade * g_rs_w) * (g_rs_cut * ATMOS_GRASS_SHEEN);
        float nv_c = (M.flora_pbr && M.leaf_w > 0.5f) ? flora_leaf_nv(-v2Pnt) : saturate(abs(dot(nw, -v2Pnt)));
        hspecular *= SpecularOcclusion(nv_c, flora_grass_canopy_ao(alb_gloss), M.rough * M.rough);
    }

    [branch]
    if (m_hud && !M.cloth)
    {
        float2 AB0 = GGXEnvironmentBRDFScaleBias(1.0f, rough);
        float3 Rs0 = specular * AB0.x + AB0.y * f90_rough_kill_amb(rough);
        hspecular += amb_col_lin * (1.0f - spec_occ) * Rs0 * (1.0f - hm_hud_envs(surf_metal, M.hud_pbr)) * so_ao3;
    }
    [branch]
    if (m_flora)
    {
        g_lad_vis_sky = atmos_sky_vis(vis, 1.0f);
        float  wv = (1.0f - FLORA_LAD_VERT) / 6.0f;
        float  wh = wv + FLORA_LAD_VERT * 0.25f;
        float3 hd_surf = hdiffuse, Rd_surf = Rd;
        float3 E_up = g_hm_e_up * g_lad_vis_sky * env_col_lin + amb_col_lin;
        float3 E_dn = hm_ground_keep(g_lad_e_dn, 1.0f) * vis * env_col_lin + amb_col_lin;
        // Baked Smooth Forward Er (0 extra taps): samples sky ahead instead of cold sky behind camera
        float3 Vw = normalize(float3(v2Pnt.x, max(-v2Pnt.y, 0.25f), v2Pnt.z));
        float3 Er = wv * (max(Vw.y, 0.0f) * g_lad_vis_sky * g_hm_e_up + max(-Vw.y, 0.0f) * vis * g_lad_e_dn);
        float  Wr = wv * abs(Vw.y);
        float3 E_h = 0.0f;
        [loop] for (int fi = 0; fi < 4; fi++)
        {
            float3 fd = (fi == 0) ? float3(1, 0, 0) : (fi == 1) ? float3(-1, 0, 0) : (fi == 2) ? float3(0, 0, 1) : float3(0, 0, -1);
            float3 e_s, e_g;
            float  ff;
            hm_lad_parts(fd, e_s, e_g, ff);
            E_h += (e_s * g_lad_vis_sky + hm_ground_keep(e_g, ff) * vis) * env_col_lin + amb_col_lin;
            float  fw = wh * max(dot(fd, Vw), 0.0f);
            Er += fw * (e_s * g_lad_vis_sky + e_g * vis);
            Wr += fw;
        }
        float3 E  = wv * (E_up + E_dn) + wh * E_h;
        float3 Rd0, Rs0;
        Amb_Response(rough, albedo, specular, -v2Pnt, -v2Pnt, 0.0f, Rd0, Rs0);

        float  tr = M.flora_pbr ? (PBR_FLORA_TR * flora_sss_mask(alb_gloss, m))
                                : (pflora_sss_tr(3.0f) * atmos_v2_decode_transl(alb_gloss));
        Rd = (Rd0 + Rd0 * tr) / (1.0f + PBR_FLORA_TRANSMIT_SPLIT * tr);

        float3 hd_leaf = lerp(E, E_up, 0.15f) * Rd;
        float3 Ep = hm_lad_face( nwRemap, vis, env_col_lin, amb_col_lin);
        float3 Em = hm_lad_face(-nwRemap, vis, env_col_lin, amb_col_lin);
        float  fr = M.flora_pbr ? ((dot(nw, -v2Pnt) >= 0.0f) ? 1.0f : 0.0f)
                                : (pflora_grass_hm ? 1.0f : smoothstep(-0.35f, 0.35f, dot(nw, -v2Pnt)));
        // Blend front and back irradiance continuously near grazing views.
        if (M.grass_sheen) fr = smoothstep(-0.4f,0.4f,dot(nw,-v2Pnt));
        float3 Ef = lerp(Em, Ep, fr);
        float3 Eb = lerp(Ep, Em, fr);
        float  amb_nw = M.flora_pbr ? atmos_leaf_resolved(Pnt.z) : 0.62f;
        if (M.grass_sheen) amb_nw *= 0.35f;
        hd_leaf = lerp(hd_leaf, (Ef * Rd0 + Eb * Rd0 * tr) / (1.0f + PBR_FLORA_TRANSMIT_SPLIT * tr), amb_nw);
        hdiffuse = lerp(hd_surf, hd_leaf * ao_mb, M.leaf_w);
        Rd       = lerp(Rd_surf, Rd, M.leaf_w);
        if (M.grass_sheen)
            {
            hdiffuse *= saturate(1.0f - Rs.y);
            // Grass cards represent a cluster of thin, rough blades. Constrain
            // the blue sky lobe by diffuse fill. Keep the direct sun and the
            // hue of the season's diffuse light independent of this limit.
            float wet = saturate(rain_params.y);
            float3 Y = float3(0.2126f,0.7152f,0.0722f);
            float energy = max(dot(max(hspecular,0.0f),Y),0.0f);
            float budget = max(dot(max(hdiffuse,0.0f),Y),0.00015f) * lerp(0.19f,0.46f,wet);
            float3 sheen = lerp(energy.xxx,max(hspecular,0.0f),lerp(0.25f,0.52f,wet));
            hspecular = sheen * (budget / (budget + energy));
        }
        if (!M.flora_pbr)
            hspecular = (Er / max(Wr, 1e-4f) * env_spec_lin + amb_col_lin) * so_ao3 * g_rs_leaf * atmos_v2_ao_tex(alb_gloss.rgb, rain_params.y, pflora_grass_hm);
    }
    hm_bounce_response = Rd + Rs * rough;

    [branch]
    if (m_dual)
    {
        calc_metalness(alb_gloss, m);
        g_char_dual_gm  = g_char_last_gm;
        g_char_dual_lum = g_char_last_lum;
        float3 Pnt_n    = normalize(Pnt);
        float3 normal_n = normalize(normal);
        float3 hd_acc = 0.0f, hs_acc = 0.0f, br_acc = 0.0f;
        [loop] for (int dp = 0; dp < 2; dp++)
        {
            float dw = (dp == 0) ? (1.0f - slot_w) : slot_w;
            MatParams P_d = calc_char_all(alb_gloss, (dp == 0) ? slot_idA : slot_idB);
            float r_d     = specaa_widen(P_d.rough, g_specaa_amb_var);
            float3 es_d   = hm_reflection_world(P_d.specular, r_d, vis, Pnt_n, normal_n, nw, v2Pnt, ao_in, env_spec_lin, amb_col_lin);
            float3 RdD, RsD;
            Amb_Response(r_d, P_d.albedo, P_d.specular, -v2Pnt, nw, P_d.metalness, RdD, RsD);
            hd_acc += env_d * RdD * ao_multibounce(ao_in, saturate(P_d.albedo)) * dw;
            hs_acc += es_d * RsD * dw;
            br_acc += (RdD + RsD * r_d) * dw;
        }
        g_char_dual_gm = -1.0f;
        hdiffuse  = hd_acc;
        hspecular = hs_acc;
        hm_bounce_response = br_acc;
    }

}
#endif