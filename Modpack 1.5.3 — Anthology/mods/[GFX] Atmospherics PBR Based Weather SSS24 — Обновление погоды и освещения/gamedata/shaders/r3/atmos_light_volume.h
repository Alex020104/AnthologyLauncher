#ifndef ATMOS_LIGHT_VOLUME_H
#define ATMOS_LIGHT_VOLUME_H

#include "atmos_shared.h"

float4 atmos_light_volume(float4 P, bool near_fix)
{
	float3 v  = mul(m_WV, P);
	float3 c  = mul(m_WV, float4(0.0f, 0.0f, 0.0f, 1.0f));
	float  r  = length(mul((float3x3)m_WV, float3(1.0f, 0.0f, 0.0f)));
	float  rz = length(mul((float3x3)m_WV, float3(0.0f, 0.0f, 1.0f)));
	[branch] if (abs(rz - r) > 0.01f * r)
		return mul(m_WVP, P);

	float k = atmos_hud_light(c.z, r) ? max(1.0f / atmos_hud_view_scale_min(), 1.0f) : 1.0f;
	float3 o  = v - c;
	float3 cs = float3(c.xy / k, c.z);
	v.xy = c.xy + o.xy * k;

	float4 h = mul(m_P, float4(v, 1.0f));
	[flatten] if (near_fix && length(cs) > r && length(cs) - r < 1.0f && v.z > 0.0f && dot(o, cs) < -r * r)
		h.z = 0.0f;
	return h;
}

#endif
