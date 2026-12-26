/**
 * @ Version: SCREEN SPACE SHADERS - UPDATE 22
 * @ Description: Water implementation (Zero-visual-loss optimized raymarch)
 * @ Author: https://www.moddb.com/members/ascii1457
 */

#include "screenspace_common.h"
#include "settings_screenspace_WATER.h"

uniform float3 eye_direction;

static const int2 q_steps[5] =
{
	int2(8,3),
	int2(16,2),
	int2(24,2),
	int2(32,2),
	int2(64,1)
};

static const float lat_px[5] = { 0.012f, 0.030f, 0.070f, 0.160f, 0.340f };
static float wtr_ray_beside = 0.0f;

#ifndef MAT_FLORA_SENTINEL
#define MAT_FLORA_SENTINEL   1.182796f
#define MAT_FLORA_SENTINEL_E 0.030f
#endif

float3 SSFX_ssr_water_ray_ex(float3 ray_start_vs, float3 ray_dir_vs, float noise, out float HitDepth, float2 tc, uint iSample, bool lite, bool track, out float ray_state)
{
	ray_state      = 0.0f;
	wtr_ray_beside = 0.0f;
	float seen_d   = -1.0f;
	bool  covered  = false;
	float3 n_up    = normalize(ray_dir_vs - normalize(ray_start_vs));
	float2 lat_dir = float2(n_up.y, n_up.x);
	lat_dir        = lat_dir * rsqrt(max(dot(lat_dir, lat_dir), 1e-8f)) / screen_res.xy;
	int    lat_k    = 0;
	float  lat_side = 1.0f;
	bool   lat_wide = false;
	bool   lat_skip = false;
	float3 lat_last = 0;

	float4 prev_step;
	int    prev_sign;
	float3 behind_hit = 0;

	HitDepth = 0;

	int   w_steps  = lite ? max(q_steps[SSFX_WATER_QUALITY].x >> 2, 2) : q_steps[SSFX_WATER_QUALITY].x;
	int   w_bin    = lite ? 0 : q_steps[SSFX_WATER_QUALITY].y;
	float RayThick = clamp( 48.0f / (float)w_steps, 1.0f, 3.0f);
	int   lat_left = w_steps * 2;

	// Initialize Ray
	float ray_len = (ray_dir_vs.z < 0.0f) ? min(150.0f, max(ray_start_vs.z - 0.2f, 0.01f) / -ray_dir_vs.z) : 150.0f;
	RayTrace ssr_ray = SSFX_ray_init(ray_start_vs, ray_dir_vs, ray_len, w_steps, noise);

	// Horizontal stretch to avoid borders
	float2 stretch_uv = 1.0f - smoothstep(0.9f, 1.0f, float2(tc.x, 1.0f - tc.x));

	// Apply stretch
	ssr_ray.r_step.x *= saturate(stretch_uv.x * stretch_uv.y + saturate(eye_direction.y * 3.0f));

	// Incremental alpha replaces length(r_pos - r_start) * r_len_inv inside all 64 steps + binary search (0 sqrts in loop!)
	float r_len_inv  = rcp(max(ssr_ray.r_length, 1e-6f));
	// Horizontal edge compression changes screen X, never ray depth.
    float step_alpha = rcp((float)w_steps);
	float r_alpha    = noise * step_alpha;

	// Adjust the starting Point
	ssr_ray.r_pos = ssr_ray.r_start + ssr_ray.r_step * noise;

	// Depth from the start of the ray
	float ray_depthstart = max(SSFX_get_depth(ssr_ray.r_start, iSample), ray_start_vs.z);
	float z_prod         = ssr_ray.z_start * ssr_ray.z_end;
	float prev_rz        = ssr_ray.z_start;

	// Ray-march
	[loop]
	for (int st = 1; st <= w_steps; st++)
	{
		// Ray out of screen...
		if (!SSFX_is_valid_uv(ssr_ray.r_pos.xy))
		{
			ray_state = (track && covered && (seen_d < 0.0f || (seen_d > 0.0f && prev_rz > seen_d + 0.15f))) ? 1.0f : 0.0f;
			return 0;
		}

		float  r_ds      = SSFX_get_depth(ssr_ray.r_pos, iSample);
		float  cur_rz    = z_prod / lerp(ssr_ray.z_end, ssr_ray.z_start, r_alpha);
		float  step_dz   = abs(cur_rz - prev_rz);
		prev_rz          = cur_rz;
		float  eff_thick = max(RayThick, step_dz * 1.15f);
		bool   fwd_ok = (ray_dir_vs.z <= 0.0f) || (r_ds >= ray_start_vs.z - 0.15f);
		bool   sky_s  = (r_ds <= 0.01f);
		bool   cover  = track && !sky_s && !fwd_ok;
		float2 lat    = 0;

		if (!cover)
		{
			lat_wide = false;
			lat_k    = 0;
			lat_skip = false;
		}
		[branch]
		if (cover && !lat_wide)
		{
			bool found = false;
			[branch]
			if (lat_skip)
			{
				found    = true;
				lat      = lat_last.xy;
				r_ds     = lat_last.z;
				lat_skip = false;
			}
			else
			{
				[loop]
				for (int kk = 0; kk < 5; kk++)
				{
					if (found || lat_left <= 0)
						break;
					int   k       = (kk < 5 - lat_k) ? lat_k + kk : 4 - kk;
					float far_d   = -1.0f;
					float side    = lat_side;
					bool  settled = false;
					[unroll]
					for (int si = 0; si < 2; si++)
					{
						float  sgn = (si == 0) ? lat_side : -lat_side;
						float2 o   = lat_dir * (lat_px[k] * screen_res.y * sgn);
						float2 tq  = ssr_ray.r_pos + o;
						[branch]
						if (!settled && SSFX_is_valid_uv(tq))
						{
							lat_left--;
							float dq   = SSFX_get_depth(tq, iSample);
							bool  open = (dq <= 0.01f || dq >= ray_start_vs.z - 0.15f);
							float key  = (dq <= 0.01f) ? 1e30f : dq;
							if (open && key > far_d)
							{
								far_d = key;
								found = true;
								lat   = o;
								r_ds  = dq;
								side  = sgn;
							}
							settled = open && (dq <= 0.01f || cur_rz <= dq);
						}
					}
					if (found)
					{
						lat_k    = k;
						lat_side = side;
					}
				}
				lat_skip = found && (r_ds <= 0.01f || r_ds - cur_rz > 4.0f * max(step_dz, 0.05f));
				lat_last = float3(lat, r_ds);
			}
			if (found)
			{
				sky_s          = (r_ds <= 0.01f);
				fwd_ok         = true;
				cover          = false;
				wtr_ray_beside = 1.0f;
			}
			else
				lat_wide = true;
		}
		float2 s_pos     = ssr_ray.r_pos + lat;
		float3 ray_check = float3(cur_rz - r_ds, r_ds, 0.0f);

		HitDepth = ray_check.y;

		// Sampled depth is not weapon or sky ( SKY_EPS float(0.001) )
		bool NoWpnSky = ray_check.y > 1.3f;

		// Don't want interaction with weapons or sky
		ray_check.x *= (NoWpnSky && fwd_ok);

		// Depth difference positive...
		if (ray_check.x > 0)
		{
			bool  hit_flora   = abs(gbuf_unpack_mtl(SSFX_get_position(s_pos, iSample).w) - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E;
			float flora_thick = max(0.12f, abs(ray_check.y - ray_start_vs.z) * 0.08f);
			float hit_thick   = hit_flora ? min(eff_thick, flora_thick) : eff_thick;

			// Conditions to use as reflection...
			if (ray_check.x <= hit_thick || (!hit_flora && (ray_depthstart + 40.0f < ray_check.y)))
				return float3(s_pos, ray_check.y);

			if (covered)
			{
				bool past = (cur_rz > seen_d + 0.15f);
				if ((seen_d > 0.0f) ? (past && r_ds > seen_d - 0.15f) : (seen_d < 0.0f && !hit_flora))
					return float3(s_pos, ray_check.y);
				if (seen_d <= 0.0f || past)
				{
					ray_state = 1.0f;
					return 0;
				}
				covered = false;
			}
			bool b_cov = false;

			// Current ray pos & step to use later...
			prev_step.xy = ssr_ray.r_pos;
			prev_step.zw = ssr_ray.r_step;
			float b_alpha = r_alpha;
			float b_step_a = step_alpha;

			prev_sign = -1;

			// Binary Search (1 position fetch per step instead of 2, incremental b_alpha instead of sqrt!)
			[loop]
			for (int x = 0; x < w_bin; x++)
			{
				// Half and flip depending on depth difference sign
				if (sign(ray_check.x) != prev_sign)
				{
					ssr_ray.r_step *= -0.5f;
					b_step_a       *= -0.5f;
					prev_sign       = sign(ray_check.x);
				}

				// Step ray
				ssr_ray.r_pos += ssr_ray.r_step;
				b_alpha       += b_step_a;

				// Single merged position read for both depth and material ID
				if (!SSFX_is_valid_uv(ssr_ray.r_pos + lat)) break;
                float4 bp   = SSFX_get_position(ssr_ray.r_pos + lat, iSample);
				float  b_ds = bp.z;
				ray_check   = float3(z_prod / lerp(ssr_ray.z_end, ssr_ray.z_start, b_alpha) - b_ds, b_ds, 0.0f);

				// Depth test... Conditions to use as reflections...
				bool  b_fwd = (ray_dir_vs.z <= 0.0f) || (b_ds >= ray_start_vs.z - 0.15f);
				bool  b_fl  = abs(gbuf_unpack_mtl(bp.w) - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E;
				float b_th  = b_fl ? min(eff_thick, max(0.12f, abs(b_ds - ray_start_vs.z) * 0.08f)) : eff_thick;
				if (b_ds > 1.3f && b_fwd && abs(ray_check.x) <= b_th)
					{
                    HitDepth = b_ds;
                    return float3(ssr_ray.r_pos + lat, b_ds);
                }
				b_cov = b_cov || (b_ds > 0.01f && !b_fwd);
			}

			if (track && b_cov)
			{
				ray_state = 1.0f;
				return 0;
			}

			// Restore previous ray position & step
			ssr_ray.r_pos  = prev_step.xy;
			ssr_ray.r_step = prev_step.zw;
		}
		else
		{
			// Sample behind... Let's use this coor to fill...
			behind_hit = float3(s_pos, ray_check.y);

			// Reset or keep depending on... ( > 1.3f = no interaction with weapons and sky )
			behind_hit *= fwd_ok && (ray_depthstart - 2.0f < ray_check.y) && NoWpnSky;

			if (cover)
				covered = true;
			else
			{
				if (covered && (seen_d > 0.0f ? (cur_rz > seen_d + 0.15f) : (seen_d < 0.0f && sky_s)))
				{
					ray_state = 1.0f;
					return 0;
				}
				covered = false;
				seen_d  = sky_s ? 0.0f : r_ds;
			}
		}

		// Pass through condition
		bool  PTh  = (!NoWpnSky && ray_check.y > 0.01f && st > (float)w_steps * 0.4f);
		float mult = 1.0f + 2.5f * PTh;

		// Step ray... Try to pass through closer objects ( Like weapons and sights )
		ssr_ray.r_pos += ssr_ray.r_step * mult;
		r_alpha       += step_alpha * mult;
	}

	if (track && covered && (seen_d < 0.0f || (seen_d > 0.0f && prev_rz > seen_d + 0.15f)))
	{
		ray_state = 1.0f;
		return 0;
	}
	if (all(behind_hit.xy))
		HitDepth = behind_hit.z;
	return behind_hit;
}

float3 SSFX_ssr_water_ray(float3 ray_start_vs, float3 ray_dir_vs, float noise, out float HitDepth, float2 tc, uint iSample : SV_SAMPLEINDEX)
{
	float ray_state;
	return SSFX_ssr_water_ray_ex(ray_start_vs, ray_dir_vs, noise, HitDepth, tc, iSample, false, false, ray_state);
}
