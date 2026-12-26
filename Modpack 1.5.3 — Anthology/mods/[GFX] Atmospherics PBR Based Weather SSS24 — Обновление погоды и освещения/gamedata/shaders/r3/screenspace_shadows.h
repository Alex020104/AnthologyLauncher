/**
 * @ Version: SCREEN SPACE SHADERS - UPDATE 24
 * @ Description: SSS implementation
 * @ Modified time: 2026-11-18 15:53:20
 * @ Author: https://www.moddb.com/members/ascii1457
 * @ Mod: https://www.moddb.com/mods/stalker-anomaly/addons/screen-space-shaders
 */

uniform float4 ssfx_timedelta; // x = delta | y = Device.dwFrame
uniform float4 ssfx_sss; // Dir Len, Omni Len, Grass Shadows, -

#include "screenspace_common.h"
#include "screenspace_materials.h"

#include "settings_screenspace_SSS.h"
#include "screenspace_mvectors.h"
#include "atmos_shared.h"

#define ATMOS_HUD_SSS_REACH 0.1f
#define ATMOS_SSS_FLORA_THICK 0.05f

Texture2D s_pos_special;
Texture2D s_motion_vectors;

static const int SSFX_DIRECT_MODE = 0;
static const int SSFX_OMNI_MODE = 4;

// SSS ray settings [ x = Thickness | y = Length | z = Depth tolerance | w = Far multiplier ) ]
static const float4 SSS_SETUP_GET[8] =
{
	// Direct
	float4(0.05f, 0.10f, 0.50f, 20.0f),	// Scene
	float4(0.20f, 1.00f, 0.10f, 20.0f),	// Flora
	float4(0.20f, 1.00f, 0.50f, 20.0f),	// Terrain
	float4(1.00f, 0.10f, 0.00f,  1.0f),	// HUD

	// Omni
	float4(0.05f, 0.10f, 0.50f, 1.0f),	// Scene
	float4(1.00f, 0.75f, 0.10f, 1.0f),	// Flora
	float4(0.20f, 0.75f, 0.50f, 1.0f),	// Terrain
	float4(1.00f, 0.09f, 0.00f, 1.0f),	// HUD
};

float SSFX_DoSSS(float4 P, float dz_px, float2 tc, float4 L, float matID, int SetupNum, float LenMul, int STEPS, uint iSample)
{
	// Material conditions...
	bool IsTerrain = ssfx_check_MATID(matID, SSFX_MAT_TERRAIN);
	bool IsFlora = ssfx_check_MATID(matID, SSFX_MAT_FLORA);
	bool IsHUD = ssfx_check_MATID(matID, SSFX_MAT_HUD);
	bool CanopyPass = abs(matID - ATMOS_MAT_PBR_GRASS) < 0.015f;

	// Select Type of Position to sample ( Without HUD or with HUD )
	int Index = !IsHUD ? 1 : 2;

	// Setup scene
	float4 ray_set = SSS_SETUP_GET[max(max((int)IsFlora * 1, (int)IsTerrain * 2), (int)IsHUD * 3) + SetupNum];

	// Thickness and length factor ( Far shadows )
	float far_factor = saturate((length(P.xyz) - 80) * 0.01f);

	float ray_detail	= G_SSS_DETAIL + dz_px * ray_set.z * (!IsHUD);
	float ray_thick		= lerp(ray_set.x, ray_set.w * 0.5, far_factor);
	float ray_len		= lerp(ray_set.y, ray_set.w * 1.0, far_factor);
	float ray_dist 		= ray_len * LenMul;

	float  hs = IsHUD ? atmos_hud_view_scale() : 1.0f;
	float3 Pt = float3(P.xy * hs, P.z);
	float3 L_dirpos = L.xyz;
	if (L.w > 0.5f)
	{
		float3 toL  = L.xyz - Pt;
		float  lenL = length(toL);
		L_dirpos    = toL / max(lenL, 1e-6f);
		ray_dist    = min(ray_dist, lenL);
	}

	// Fix black shadow when light is behind the camera.
	if (L_dirpos.z < 0)
		ray_dist = min(ray_dist, max(P.z - 0.05f, 0.0f) / -L_dirpos.z);

	float3 E = Pt + L_dirpos * ray_dist;
	E.xy /= hs;
	float3 d  = E - P.xyz;
	float  dl = length(d);
	float3 d_dir = d / max(dl, 1e-6f);

	float2 taa_uv = (L.w > 0.5f) ? ssfx_jitter.xy * float2(0.5f, -0.5f) : 0.0f;

	// Noise
	float noise = SSFX_IGN_Noise(tc * screen_res.xy, ssfx_timedelta.y);

	// Init SSFX Ray
	RayTrace sss_ray = SSFX_ray_init(P.xyz, d_dir, dl, STEPS, noise);
	float prev_z = P.z;

	// Loop-invariant precomputations
	float  r_len_inv      = rcp(max(sss_ray.r_length, 1e-6f));
	float  alpha          = length(sss_ray.r_pos - sss_ray.r_start) * r_len_inv;
	float  alpha_step     = length(sss_ray.r_step) * r_len_inv;
	float  z_prod         = sss_ray.z_start * sss_ray.z_end;
	float2 abs_pdp_zw     = abs(pos_decompression_params.zw);
	float2 step_dxy_scale = hs * sss_ray.r_step * screen_res.xy * abs_pdp_zw;

	float canopy_rise  = CanopyPass ? dot(d_dir, normalize(mul((float3x3)m_V, float3(0.0f, 1.0f, 0.0f)))) : 0.0f;
	float canopy_h     = CanopyPass ? 0.275f * pow(saturate(log(max(atmos_grass_tag_ao(matID), 0.47f)) / log(0.47f)), 1.0f / 2.75f) : 0.0f;
	float canopy_scale = CanopyPass ? (dl * canopy_rise / max(sss_ray.z_end, 1e-4f)) : 0.0f;

	float occ  = 0.0f;
	bool  soft = (SetupNum == SSFX_DIRECT_MODE) && !IsHUD;

	[unroll (STEPS)]
	for (int i = 0; i < STEPS; i++)
	{
		// Break the march if ray go out of screen...
		float2 uv = sss_ray.r_pos + taa_uv;
		if (!SSFX_is_valid_uv(uv))
			return 1.0f - occ;

		// Sample current ray pos
		float4 Pos = s_pos_special.SampleLevel(smp_nofilter, uv, 0);

		float d_ray   = z_prod / lerp(sss_ray.z_end, sss_ray.z_start, alpha);
		float d_scene = Pos[Index];
		float diff    = d_ray - d_scene;
		float ssfx_id = Pos.w;

		// No Sky
		if (d_scene <= SKY_EPS || ssfx_check_MATID(ssfx_id, SSFX_MAT_ICE))
			return 1.0f - occ;

		// Disable interaction between HUD and any other element
		if (IsHUD && !ssfx_check_MATID(ssfx_id, SSFX_MAT_HUD))
			return 1.0f - occ;

		// Only unpack normal and refine thickness when diff is inside the possible hit band
		// A depth edge behind a thin blade is not the slope of the blade.
        // Keep the precision guard below and exclude the receiver texel.
        bool bladePair = CanopyPass && SetupNum == SSFX_DIRECT_MODE &&
            abs(ssfx_id - ATMOS_MAT_PBR_GRASS) < 0.015f;
        float hitDetail = bladePair ? min(ray_detail,G_SSS_DETAIL + 0.003f) : ray_detail;
        [branch] if (diff > hitDetail && diff < ray_thick)
		{
			float  detail     = hitDetail;
			float  thick      = ray_thick;
			bool   flora_thin = false;
			float2 n_pk       = ssfx_unpack_float2_f16(Pos.x);
			float2 n_sc;
			sincos(n_pk.x * 3.14159f, n_sc.x, n_sc.y);
			float3 n          = float3(n_sc.yx * sqrt(1.0f - n_pk.y * n_pk.y), n_pk.y);
			float2 dxy        = d_scene * step_dxy_scale;

			if (IsHUD)
			{
				float sl = 1.0f / max(abs(n.z), 0.25f);
				thick = min(ray_thick, ATMOS_HUD_SSS_REACH + abs(d_ray - prev_z) + abs(dot(n.xy, dxy)) * sl);
			}
			else
			{
				float step_dz = abs(d_ray - prev_z);
				float sl      = ssfx_check_MATID(ssfx_id, SSFX_MAT_HUD) ? 0.0f : abs(dot(n.xy, dxy)) / max(abs(n.z), 0.25f);
				float win     = 0.18f + step_dz + sl;
				float t_near  = min(ray_set.x, win);
				float t_far   = min(ray_set.w * 0.5f, win + 0.015f * d_scene);
				thick = lerp(t_near, t_far, far_factor);
				float mz = max(max(P.z, d_scene), 1e-4f);
				detail = hitDetail + asfloat((asuint(mz) & 0x7F800000u) - (10u << 23u));
				flora_thin = !IsFlora && ssfx_check_MATID(ssfx_id, SSFX_MAT_FLORA);
				if (flora_thin)
					thick = lerp(min(t_near, detail + max(ATMOS_SSS_FLORA_THICK, step_dz * 1.05f)), t_far, far_factor);
			}

			// Do not reject an entire clump on a shallow sun angle. Retain the
            // original local-light path and the immediate self-hit guard.
            bool sameBlade = SetupNum != SSFX_DIRECT_MODE ||
                             alpha * d_ray * dl / max(sss_ray.z_end,1e-4f) < 0.035f;
            bool canopy_own = sameBlade && CanopyPass && abs(ssfx_id - ATMOS_MAT_PBR_GRASS) < 0.015f
			               && alpha * d_ray * canopy_scale < canopy_h;
			// For nearby, distinct texels demand a real depth break before
            // accepting another blade within the 35 mm canopy guard.
            if (bladePair && diff > detail + 0.022f) canopy_own = false;
            bool ownPixel = bladePair && all(int2(uv * screen_res.xy) == int2(tc * screen_res.xy));
            if (diff > detail && diff < thick && !canopy_own && !ownPixel)
			{
				float t  = (i + noise) / STEPS;
				float sh = G_SSS_INTENSITY * (1.0f - smoothstep(0.5f, 1.0f, t));
				if (!soft)
					return 1.0f - sh;
				float edge_w = saturate((diff - detail) / 0.015f);
				if (flora_thin)
					edge_w *= saturate((thick - diff) / max(0.015f, (thick - detail) * 0.35f));
				occ = max(occ, sh * edge_w);
				if (occ > 0.98f)
					return 1.0f - occ;
			}
		}

		prev_z = d_ray;

		// Step the ray
		sss_ray.r_pos += sss_ray.r_step;
		alpha         += alpha_step;
	}

	return 1.0f - occ;
}

// Direct Light
float SSFX_ScreenSpaceShadows(float4 P, float dz_px, float2 tc, float matID, uint iSample)
{	
	// Setup Light
	float4 L = float4(-L_sun_dir_e, 0.0f);
	float LenSetup = ssfx_sss.x;

	return SSFX_DoSSS(P, dz_px, tc, L, matID, SSFX_DIRECT_MODE, LenSetup, SSFX_SSS_DIR_QUALITY, iSample);
}

// Spot Light
float SSFX_ScreenSpaceShadows_Point(float4 P, float dz_px, float2 tc, float3 LightPos, float matID, uint iSample)
{
	// Setup Light
	float4 L = float4(LightPos, 1.0f);
	float LenSetup = ssfx_sss.y;

	return SSFX_DoSSS(P, dz_px, tc, L, matID, SSFX_OMNI_MODE, LenSetup, SSFX_SSS_OMNI_QUALITY, iSample);
}

float atmos_sss_point_hud(float4 P, float2 tc, float4 Light, float MaxLen, uint iSample)
{
	float  hs       = atmos_hud_view_scale();
	float3 P_true   = float3(P.xy * hs, P.z);
	float3 LightPos = float3(atmos_hud_light(Light.z, rsqrt(max(Light.w, 1e-8f))) ? Light.xy * hs : Light.xy, Light.z);
	float3 toL      = LightPos - P_true;
	float  lenL     = length(toL);
	float3 E_true   = P_true + (toL / max(lenL, 1e-6f)) * min(MaxLen, max(lenL - 0.005f, 0.0f));
	float3 d        = float3(E_true.xy / hs, E_true.z) - P.xyz;
	float  dl       = length(d);
	RayTrace sss_ray = SSFX_ray_init(P.xyz, d / max(dl, 1e-6f), dl, SSFX_SSS_OMNI_QUALITY, SSFX_IGN_Noise(tc * screen_res.xy, ssfx_timedelta.y));
	float2 taa_uv   = ssfx_jitter.xy * float2(0.5f, -0.5f);
	float  prev_z   = P.z;
	float2 step_dxy_scale = hs * sss_ray.r_step * screen_res.xy * abs(pos_decompression_params.zw);

	[unroll (SSFX_SSS_OMNI_QUALITY)]
	for (int i = 0; i < SSFX_SSS_OMNI_QUALITY; i++)
	{
		RayTrace drawn = sss_ray;
		drawn.r_start += taa_uv;
		drawn.r_pos += taa_uv;
		if (!SSFX_is_valid_uv(drawn.r_pos))
			return 1;

		float3 depth_ray = SSFX_ray_intersect(drawn, iSample);
		if (depth_ray.y <= SKY_EPS)
			return 1;

		float ray_z = depth_ray.x + depth_ray.y;
		[branch] if (depth_ray.x > G_SSS_DETAIL && depth_ray.x < 1.0f)
		{
			float3 n     = gbuf_unpack_normal(SSFX_get_position(drawn.r_pos, iSample).xy);
			float  sl    = 1.0f / max(abs(n.z), 0.25f);
			float2 dxy   = depth_ray.y * step_dxy_scale;
			float  thick = min(1.0f, ATMOS_HUD_SSS_REACH + abs(ray_z - prev_z) + abs(dot(n.xy, dxy)) * sl);
			if (depth_ray.x < thick)
				return 1.0f - saturate(G_SSS_INTENSITY - smoothstep(SSFX_SSS_OMNI_QUALITY * 0.5f, SSFX_SSS_OMNI_QUALITY + 1, i));
		}
		prev_z = ray_z;
		sss_ray.r_pos += sss_ray.r_step;
	}
	return 1;
}