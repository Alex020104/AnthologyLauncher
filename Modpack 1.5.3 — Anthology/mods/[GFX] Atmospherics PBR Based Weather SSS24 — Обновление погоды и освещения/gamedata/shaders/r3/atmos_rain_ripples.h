#ifndef ATMOS_RAIN_RIPPLES_H
#define ATMOS_RAIN_RIPPLES_H

#define RIP3_TRAVEL       1.5f
#define RIP3_MCM_SIZE     1.55f
#define RIP3_MCM_SPEED    2.0f
#define RIP3_MCM_INTENSITY 0.6f

uniform float4 ssfx_wetsurfaces_1;

uint3 atmos_rip_hash(uint3 v)
{
	v = v * 1664525u + 1013904223u;
	v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
	v ^= v >> 16u;
	v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
	return v;
}

float4 atmos_rip_setup(float size_mul, float int_mul)
{
	float4 ws = ssfx_wetsurfaces_1;
	ws = any(ws != 0.0f) ? ws : float4(1.0f, 1.0f, 1.0f, 1.0f);
	float size  = clamp(2.0f - ws.x, 0.1f, 2.0f) * RIP3_MCM_SIZE * size_mul;
	float speed = ws.y * RIP3_MCM_SPEED;
	float share = (rain_params.x > 0.0f) ? saturate(0.01f + 0.99f * rain_params.x) : 0.0f;
	return float4(size, max(speed, 0.01f), share, ws.w * RIP3_MCM_INTENSITY * int_mul);
}

#define RIP3_CELL    0.32f
#define RIP3_SLOT    2.0f
#define RIP3_LIFE    1.8f
#define RIP3_FADE    0.6f
#define RIP3_TEXEL   0.006f
#define RIP3_SPEED   20.0f
#define RIP3_GAIN    1.8f
#define RIP3_DENSITY 0.75f
#define RIP3_LOBE2   0.55f
#define RIP3_LOBE3   0.35f
#define RIP3_STR_MIN 0.45f

float2 atmos_rain_ripples_tr(float2 wp, float4 dwp, float4 setup, float tr)
{
	float  s    = setup.x;
	float  px   = RIP3_TEXEL * s;
	float  fp   = sqrt(max(dot(dwp.xy, dwp.xy), dot(dwp.zw, dwp.zw))) / px;
	float  life = RIP3_LIFE * tr;
	float  slot = life + (RIP3_SLOT - RIP3_LIFE);
	float  p    = saturate(RIP3_DENSITY * 4.0f * (tr * tr * slot / RIP3_SLOT)) * setup.z;
	float2 sum  = 0.0f;
	[branch] if (p <= 0.0f || setup.w <= 0.0f || fp >= 6.0f)
		return sum;

	float  damp     = 20.0f * -log(max(0.99f - 0.01f * saturate(rain_params.x), 1e-3f)) / tr;
	float  hfd      = 0.8f / tr;
	float  inv_cell = rcp(RIP3_CELL * s * tr);
	float2 q0       = wp * inv_cell;
	float  cell_px  = (RIP3_CELL / RIP3_TEXEL) * tr;
	float  tt_slot  = (timers.x * setup.y) / slot;
	float  inv_fade = rcp(RIP3_FADE * tr);
	float  kaa      = 4.0f * fp / 6.2831853f;

	[loop] for (int layer = 0; layer < 4; layer++)
	{
		float2 q    = q0 + float2(0.5f, 0.37f) * (layer & 1) + float2(0.29f, 0.61f) * (layer >> 1);
		float2 base = floor(q - 0.5f);
		[loop] for (int j = 0; j < 4; j++)
		{
			float2 c  = base + float2(j & 1, j >> 1);
			uint2  ci = asuint((int2)c);
			uint3  h0 = atmos_rip_hash(uint3(ci, (uint)layer));
			float  u  = tt_slot + (float)(h0.x >> 8) * (1.0f / 16777216.0f);
			float  sn = floor(u);
			uint3  h  = atmos_rip_hash(uint3(ci ^ h0.yz, asuint((int)sn) + (uint)layer * 0x9E3779B9u));
			float3 r  = (float3)(h >> 8) * (1.0f / 16777216.0f);

			float  t  = (u - sn) * slot - r.z * (RIP3_SLOT - RIP3_LIFE);
			if (t <= 0.0f || t >= life)
				continue;

			t = max(t, 0.12f);
			float2 dv   = (q - (c + 0.25f + 0.5f * r.xy)) * cell_px;
			float  d2   = dot(dv, dv);
			float  st   = RIP3_SPEED * t;
			float  rmax = st + 7.5f;
			if (d2 >= rmax * rmax)
				continue;

			// Exact Nyquist early-out: when kaa * kk >= 2.0, saturate(2.0 - kaa * kk) == 0.0 exactly.
			float  d  = sqrt(d2);
			float  rr = max(d, 1.5f);
			float  uc = min(rr / st, 0.999f);
			float  kk = 2.0f * acos(uc);
			float  aa = 2.0f - kaa * kk;
			if (aa <= 0.0f)
				continue;

			uint3  hx = atmos_rip_hash(h.zxy);
			float3 rx = (float3)(hx >> 8) * (1.0f / 16777216.0f);
			if (rx.x >= p)
				continue;

			float3 ry    = (float3)(atmos_rip_hash(hx) >> 8) * (1.0f / 16777216.0f);
			float  sk    = sqrt(saturate(1.0f - uc * uc));
			float  s1    = sin(0.3535534f * kk);
			float  bx    = 1.0f - (4.0f / 3.0f) * s1 * s1;
			float  front = max(rr - st, 0.0f);
			float  amp   = 9.0f * bx * bx * exp(-(damp + hfd * sk * sk) * t - front * front * 0.16f)
			             * sqrt(kk / (10.0f * rr * max(sk, 0.05f) * t)) * (1.0f / 6.2831853f);
			float  fade  = saturate((life - t) * inv_fade);
			float  khk   = (8.0f * uc * sk * sk * sk) / max(kk * kk, 1e-6f);
			float2 nd    = dv * rcp(max(d, 1e-4f));
			float  c2    = nd.x * nd.x - nd.y * nd.y;
			float  s2    = 2.0f * nd.x * nd.y;
			float  c3    = nd.x * (4.0f * nd.x * nd.x - 3.0f);
			float  s3    = nd.y * (3.0f - 4.0f * nd.y * nd.y);
			float2 p2, p3;
			sincos(6.2831853f * ry.x, p2.y, p2.x);
			sincos(6.2831853f * ry.y, p3.y, p3.x);
			float  ang   = max(1.0f + RIP3_LOBE2 * rx.z * (c2 * p2.x - s2 * p2.y) + RIP3_LOBE3 * ry.z * (c3 * p3.x - s3 * p3.y), 0.15f);
			float  str   = RIP3_STR_MIN + (2.0f - 2.0f * RIP3_STR_MIN) * rx.y;
			float  sl    = amp * khk * ang * str * sin(kk * rr - 2.0f * st * sk) * saturate(aa) * fade * fade;
			sum += nd * sl;
		}
	}
	return sum * (RIP3_GAIN * setup.w);
}

float2 atmos_rain_ripples(float2 wp, float4 dwp, float4 setup)
{
	return atmos_rain_ripples_tr(wp, dwp, setup, RIP3_TRAVEL);
}

#endif
