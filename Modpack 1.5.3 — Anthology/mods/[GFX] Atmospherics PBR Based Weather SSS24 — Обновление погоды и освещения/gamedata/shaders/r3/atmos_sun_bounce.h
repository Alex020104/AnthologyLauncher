#ifndef ATMOS_SUN_BOUNCE_H
#define ATMOS_SUN_BOUNCE_H

#include "atmos_dither.h"
#include "hmodel.h"

#ifndef SSFX_SSS
uniform float4 ssfx_timedelta;
#endif

#define ATMOS_BNC_RAYS   2
#define ATMOS_BNC_REACH  4.0f
#define ATMOS_BNC_ALBEDO 0.8f
#define ATMOS_BNC_THICK  1.0f

#if defined(SSFX_INDIRECT_LIGHT) && ATMOS_IL
uniform float4 ssfx_il_setup;
uniform float4 ssfx_il_setup2;
#endif

float4 atmos_bnc_screen(float3 A)
{
    if (A.z <= 0.05f)
        return float4(0.0f, 0.0f, -1.0f, 0.0f);
    float2 px = (A.xy / A.z + pos_decompression_params.xy) / pos_decompression_params.zw;
    if (any(px < 0.0f) || any(px >= screen_res.xy))
        return float4(0.0f, 0.0f, -1.0f, 0.0f);
#ifndef USE_MSAA
    return s_position.SampleLevel(smp_nofilter, px / screen_res.xy, 0);
#else
    return s_position.Load(int3(px, 0), 0);
#endif
}

bool atmos_bnc_seen(float3 G)
{
    float4 S = atmos_bnc_screen(G);
    if (S.z <= 0.0f)
        return false;
    float sm = gbuf_unpack_mtl(S.w);
    if (!SSFX_IS_TERRAIN(sm) && abs(sm - MAT_FLORA_SENTINEL) > MAT_FLORA_SENTINEL_E && atmos_is_hud_mtl(sm))
        return false;
    return abs(S.z - G.z) < 0.05f + 0.02f * G.z;
}

bool atmos_bnc_blocked(float3 A)
{
    if (A.z <= 0.05f)
        return false;
    float2 px = (A.xy / A.z + pos_decompression_params.xy) / pos_decompression_params.zw;
    if (any(px < 0.0f) || any(px >= screen_res.xy))
        return false;
#ifndef USE_MSAA
    float4 S = s_position.SampleLevel(smp_nofilter, px / screen_res.xy, 0);
#else
    float4 S = s_position.Load(int3(px, 0), 0);
#endif
    float sm = gbuf_unpack_mtl(S.w);
    if (S.z <= 0.0f || abs(sm - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E || (!SSFX_IS_TERRAIN(sm) && atmos_is_hud_mtl(sm)))
        return false;
    float dz = A.z - S.z;
    return dz > 0.05f + 0.01f * A.z && dz < ATMOS_BNC_THICK;
}

float atmos_bnc_u(float3 X, float g)
{
    float4 S = mul(m_shadow, float4(X, 1.0f));
    S.xyz /= S.w;
    return (s_smap.SampleLevel(smp_nofilter, S.xy, 0).x - S.z) / g;
}

float2 atmos_bnc_pcg2d(uint2 v)
{
    v = v * 1664525u + 1013904223u;
    v.x += v.y * 1664525u;
    v.y += v.x * 1664525u;
    v ^= v >> 16u;
    v.x += v.y * 1664525u;
    v.y += v.x * 1664525u;
    v ^= v >> 16u;
    return (float2)(v >> 8u) * (1.0f / 16777216.0f);
}

float2 atmos_bounce_view(float3 P, float3 N, float3 up, float3 Ls, float2 pix, int lane)
{
    float4 dL = mul(m_shadow, float4(Ls, 0.0f));
    if (abs(dL.z) < 1e-9f)
        return 0.0f;

    float3 Tu     = normalize(mul((float3x3)m_V, float3(1.0f, 0.0f, 0.0f)));
    float3 Bu     = cross(-up, Tu);
    float  nup    = dot(N, up);
    float3 nh_v   = N - up * nup;
    float  nh2    = dot(nh_v, nh_v);
    float3 nh     = (nh2 > 1e-8f) ? (nh_v * rsqrt(nh2)) : float3(0.0f, 0.0f, 0.0f);
    float  cone_w = lerp(0.55f, 0.98f, saturate(nup + 1.0f));

    uint   fseed = uint(ssfx_timedelta.y);
    float2 fofs  = floor(atmos_bnc_pcg2d(uint2(fseed, fseed * 1664525u)) * 64.0f);
    float2 dq    = float2(uint2(pix) >> 1u) + fofs;
    float  rot_a = atmos_ign(dq) * 6.2831853f;
    float  jit   = atmos_ign(dq + float2(37.0f, 91.0f));

    float reach = ATMOS_BNC_REACH;
    float lim2  = 9.0f * reach * reach;

    float res, res_h;
    s_smap.GetDimensions(res, res_h);
    float3 r0 = m_shadow[0].xyz;
    float3 r1 = m_shadow[1].xyz;
    float3 eu = r0 / max(dot(r0, r0) * res, 1e-12f);
    float3 ev = r1 / max(dot(r1, r1) * res, 1e-12f);
    float4 PS0 = mul(m_shadow, float4(P, 1.0f));
    float4 dSu = mul(m_shadow, float4(eu, 0.0f));
    float4 dSv = mul(m_shadow, float4(ev, 0.0f));

    bool two = nup > 0.30f;
    int  par = ((lane == 1) || (lane == 2)) ? 1 : 0;

    float hit = 0.0f, valid = 0.0f;
    [loop]
    for (int i = 0; i < 4; i++)
    {
        if (two && (((i + par) & 1) != 0))
            continue;
        int   k   = i * 4 + ((lane + i) & 3);
        float r   = sqrt((k + 0.5f) / 16.0f) * cone_w;
        float ang = k * 2.3999632f + rot_a;
        float len = reach * (0.35f + 0.65f * frac(jit + k * 0.5698403f));
        float sa, ca;
        sincos(ang, sa, ca);
        float3 w = Tu * (r * ca) + Bu * (r * sa) - up * sqrt(saturate(1.0f - r * r));
        if (nh2 > 1e-8f && dot(w, N) < 0.0f && dot(w, nh) < 0.0f)
            w -= 2.0f * nh * dot(w, nh);
        float  wd = saturate(dot(w, N));
        float3 Q   = P + w * len;
        float4 dQ  = mul(m_shadow, float4(w * len, 0.0f));
        float4 QSr = PS0 + dQ;
        float4 QS  = QSr;
        QS.xyz /= QS.w;

        bool inside = all(QS.xy > 0.0f) && all(QS.xy < 1.0f);
        if (!inside)
        {
            float2 p0  = PS0.xy / PS0.w;
            float2 dxy = QS.xy - p0;
            float  tc  = 1.0f;
            if (abs(dxy.x) > 1e-6f)
                tc = min(tc, ((dxy.x > 0.0f ? 0.998f : 0.002f) - p0.x) / dxy.x);
            if (abs(dxy.y) > 1e-6f)
                tc = min(tc, ((dxy.y > 0.0f ? 0.998f : 0.002f) - p0.y) / dxy.y);
            tc  = saturate(tc);
            Q   = P + w * (len * tc);
            QSr = PS0 + dQ * tc;
            QS  = QSr;
            QS.xyz /= QS.w;
            inside = all(QS.xy > 0.0f) && all(QS.xy < 1.0f);
        }
        valid += inside ? wd : 0.0f;

        [branch]
        if (inside && wd > 0.0f)
        {
            float  ds  = s_smap.SampleLevel(smp_nofilter, QS.xy, 0).x;
            float  den = dL.z - ds * dL.w;
            float  u   = (abs(den) > 1e-9f) ? ((ds * QSr.w - QSr.z) / den) : 0.0f;
            float3 A   = Q;
            bool   ok  = true;
            [branch]
            if (u > 0.0f)
            {
                float3 D = Q + Ls * u;
                float3 d = D - P;
                ok = dot(d, N) > 0.0f && dot(d, up) < 0.0f && dot(d, d) < lim2;
                [branch]
                if (ok)
                {
                    float4 Sur  = QSr + dSu; float4 Su = Sur; Su.xyz /= Su.w;
                    float4 Svr  = QSr + dSv; float4 Sv = Svr; Sv.xyz /= Sv.w;
                    float  dsu  = s_smap.SampleLevel(smp_nofilter, Su.xy, 0).x;
                    float  dsv  = s_smap.SampleLevel(smp_nofilter, Sv.xy, 0).x;
                    float  denu = dL.z - dsu * dL.w;
                    float  denv = dL.z - dsv * dL.w;
                    float  uu   = (abs(denu) > 1e-9f) ? ((dsu * Sur.w - Sur.z) / denu) : u;
                    float  uv_  = (abs(denv) > 1e-9f) ? ((dsv * Svr.w - Svr.z) / denv) : u;
                    float3 n = cross(eu + Ls * (uu - u), ev + Ls * (uv_ - u));
                    n *= (dot(n, Ls) < 0.0f) ? -1.0f : 1.0f;
                    ok = dot(n, d) <= 0.05f * length(n);
                    A  = D;
                }
            }
            float w_hit = 1.0f;
            [branch]
            if (ok)
            {
                ok = !atmos_bnc_blocked(lerp(P, A, 0.4f));
                [branch]
                if (ok)
                {
                    float4 SA = atmos_bnc_screen(A);
                    if (SA.z > 0.0f)
                    {
                        float smA = gbuf_unpack_mtl(SA.w);
                        if (abs(smA - MAT_FLORA_SENTINEL) > MAT_FLORA_SENTINEL_E && (SSFX_IS_TERRAIN(smA) || !atmos_is_hud_mtl(smA)))
                        {
                            float dzA = A.z - SA.z;
                            if (dzA > 0.05f + 0.01f * A.z && dzA < ATMOS_BNC_THICK)
                                ok = false;
                        }
                    }
#if defined(SSFX_INDIRECT_LIGHT) && ATMOS_IL
                    [branch]
                    if (ok && P.z < ssfx_il_setup2.x)
                    {
                        float3 G  = (u > 0.0f) ? A : (Q + Ls * u);
                        float4 SG = (u > 0.0f) ? SA : atmos_bnc_screen(G);
                        float  smG = gbuf_unpack_mtl(SG.w);
                        bool   g_flora = abs(smG - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E;
                        bool   seen_g  = (SG.z > 0.0f)
                                      && (SSFX_IS_TERRAIN(smG) || g_flora || !atmos_is_hud_mtl(smG))
                                      && (abs(SG.z - G.z) < 0.05f + 0.02f * G.z);
                        if (seen_g)
                        {
                            float  f_dist = saturate((1.0f - length(G - P) * 0.1f) * 4.0f);
                            float2 pxG    = (G.xy / max(G.z, 1e-4f) + pos_decompression_params.xy) / pos_decompression_params.zw;
                            float  max_px = min(10.0f / max(P.z * abs(pos_decompression_params.z), 1e-5f), 0.6f * screen_res.y);
                            float  f_scr  = saturate((1.0f - length(pxG - pix) / max(max_px, 1.0f)) * 4.0f);
                            float  f_far  = 1.0f - smoothstep(ssfx_il_setup2.x * 0.7f, ssfx_il_setup2.x, P.z);
                            float  f_fl   = g_flora ? saturate(ssfx_il_setup2.z) : 1.0f;
                            w_hit = 1.0f - saturate(ssfx_il_setup.y) * (min(f_dist, f_scr) * f_far * f_fl);
                        }
                    }
#endif
                }
            }
            hit += ok ? w_hit * wd : 0.0f;
        }
    }
    return float2(hit, valid);
}

float3 atmos_sun_bounce(float m, float3 P, float3 N, float4 C, float2 pix, float3 sun_col)
{
    float3 up = normalize(mul((float3x3)m_V, float3(0.0f, 1.0f, 0.0f)));
    float3 Ls = normalize(-Ldynamic_dir.xyz);
    float  sh = saturate(dot(up, Ls));

    [branch]
    if (sh <= 0.0f)
        return 0.0f;

    float  n2       = dot(N, N);
    float3 Nn       = (n2 > 1e-8f) ? (N * rsqrt(n2)) : float3(0.0f, 1.0f, 0.0f);
    bool   is_grass = (abs(m - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E) && flora_is_grass(C, m);
    float  n_up     = dot(Nn, up);
    bool   do_bnc   = (P.z < 20.0f) && !is_grass && (n_up <= 0.90f);
    float  smask    = 0.0f;
    float2 hv       = 0.0f;
    int2   qi       = int2(pix) & 1;
    int    lane     = qi.x + (qi.y << 1);

    [branch]
    if (do_bnc)
    {
        smask = sunmask(float4(P, 1.0f));
        [branch]
        if (smask > 0.0f)
            hv = atmos_bounce_view(P, Nn, up, Ls, pix, lane);
    }

    float  sx     = (qi.x == 0) ? 1.0f : -1.0f;
    float  sy     = (qi.y == 0) ? 1.0f : -1.0f;
    float3 hvz    = float3(hv, clamp(P.z, 0.0f, 1000.0f));
    float3 hvz_x  = hvz + ddx_fine(hvz) * sx;
    float3 hvz_y  = hvz + ddy_fine(hvz) * sy;
    float3 hvz_xy = hvz_x + ddy_fine(hvz_x) * sy;

    [branch]
    if (!do_bnc || smask <= 0.0f)
        return 0.0f;

    float  tz     = 0.10f * P.z;
    float  wx     = (abs(hvz_x.z  - P.z) < tz) ? 1.0f : 0.0f;
    float  wy     = (abs(hvz_y.z  - P.z) < tz) ? 1.0f : 0.0f;
    float  wxy    = (abs(hvz_xy.z - P.z) < tz) ? 1.0f : 0.0f;
    float2 hv_sum = hv + hvz_x.xy * wx + hvz_y.xy * wy + hvz_xy.xy * wxy;
    float  vis_g  = saturate(0.5f * (1.0f - n_up)) * saturate((0.90f - n_up) * 20.0f);
    float  F      = ((hv_sum.y > 0.0f) ? (hv_sum.x / hv_sum.y) : 0.0f) * vis_g;

    [branch]
    if (F <= 0.0f)
        return 0.0f;

    float  d_fade = 1.0f - smoothstep(14.0f, 20.0f, P.z);
    bool   is_pbr = atmos_world_pbr(m) || hud_mtl_pbr(m);
    float  met_a  = is_pbr ? atmos_pbr_metal(C) : 0.0f;
    float3 c_b    = is_pbr ? saturate(C.rgb) : saturate(calc_albedo_boost(C.rgb, met_a));
    float3 Rd     = SRGBToLinear(c_b) * ((1.0f - met_a) * 0.92f);

    float3 E = ATMOS_BNC_GROUND * ATMOS_BNC_ALBEDO * sun_col * (sh * smask * F * d_fade);
    return max(E * Rd, 0.0f);
}

#endif
