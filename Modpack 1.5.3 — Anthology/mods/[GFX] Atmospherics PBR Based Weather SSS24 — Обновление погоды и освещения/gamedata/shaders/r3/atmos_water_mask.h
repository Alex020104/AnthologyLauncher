#ifndef ATMOS_WATER_MASK_H
#define ATMOS_WATER_MASK_H

// Four-bit sky coverage in the existing premultiplied RGBA8 reflection target.
#define ATMOS_WTR_BIT (1.0f / 255.0f)
float ant_encode_sky(float v) { return round(saturate(v) * 15.0f) * ATMOS_WTR_BIT; }
float ant_decode_sky(float a) { return saturate(a * (255.0f / 15.0f)); }

float atmos_wtr_dither(float2 p)
{
	return frac(52.9829189f * frac(dot(floor(p), float2(0.06711056f, 0.00583715f))));
}

float2 atmos_wtr_mask_tap(Texture2D t, float2 tc)
{
	uint w, h;
	t.GetDimensions(w, h);
	int2 px = clamp(int2(tc * float2(w, h)), int2(0, 0), int2(w, h) - 1);
	float a = t.Load(int3(px, 0)).a;
	return float2(ant_decode_sky(a), step(a, 0.5f));
}

#define ATMOS_WTR_NONE    float4(0.0f, 0.0f, 0.0f, 1.0f)
#define ATMOS_WTR_A_MIXED ( 1.25f / 255.0f )
#define ATMOS_WTR_M_MAX   ( 254.0f / 255.0f )
#define ATMOS_WTR_M_NONE  ( 254.5f / 255.0f )
#define ATMOS_WTR_K_LOW   8.0f

float atmos_wtr_pack(float mask, float w)
{
	return (floor(saturate(mask) * 31.0f + 0.5f) * 8.0f + clamp(round(6.0f + log2(max(w, 1e-4f))), 0.0f, 6.0f)) / 255.0f;
}

float3 atmos_wtr_unpack(float a)
{
	float c = floor(a * 255.0f + 0.5f);
	float m = floor(c / 8.0f);
	return float3(m / 31.0f, exp2(c - m * 8.0f - 6.0f), step(c, 254.5f));
}

float4 atmos_wtr_tap(Texture2D t, float2 tc)
{
	uint w, h;
	t.GetDimensions(w, h);
	return t.Load(int3(clamp(int2(tc * float2(w, h)), int2(0, 0), int2(w, h) - 1), 0));
}

#endif
