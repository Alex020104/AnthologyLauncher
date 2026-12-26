#include "common.h"
#include "atmos_light_volume.h"

uniform float4x4	m_texgen;
#ifdef	USE_SJITTER
uniform float4x4	m_texgen_J;
#endif

v2p_volume main(float4 P : POSITION)
{
	v2p_volume O;
	float4 h0 = mul(m_WVP, P);
	O.hpos    = atmos_light_volume(P, false);
	float4 dh = O.hpos - h0;
	O.tc      = mul(m_texgen, P) + float4(0.5f * (dh.x + dh.w), 0.5f * (dh.w - dh.y), dh.z, dh.w);
#ifdef	USE_SJITTER
	O.tcJ     = mul(m_texgen_J, P);
#endif
	return O;
}
FXVS;
