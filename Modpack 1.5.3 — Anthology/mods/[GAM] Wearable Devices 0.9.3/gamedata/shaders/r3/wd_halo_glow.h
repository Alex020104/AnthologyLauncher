#include "common.h"
#include "wd_arc_field.h"

static const float WD_HALO_FLICKER = 0.22;

struct v2p_nixie
{
	float2 tc0 : TEXCOORD0;
	float3 N   : TEXCOORD1;
	float3 P   : TEXCOORD2;
};

uniform float4 bus_ant_detector;
float ant64_power() { return bus_ant_detector.w > 0.5f ? saturate(bus_ant_detector.y) : 1.0f; }
float ant64_readout() { return bus_ant_detector.w > 0.5f ? lerp(0.10f,0.30f,saturate(bus_ant_detector.z)) : 0.30f; }

float4 main( v2p_nixie I ) : SV_Target
{
	float mask = s_base.Sample( smp_base, I.tc0 ).r;

	// same phase as the digit shader so the halo breathes with the digits
	float flicker = 1.0f - WD_HALO_FLICKER * (0.5f + 0.5f * sin(timers.x * 41.0f) * sin(timers.x * 13.7f));
#ifdef WD_ARC_FIELD
	flicker *= wd_tube_surge();
#endif

	return float4(WD_HALO_COLOR * flicker * mask * ant64_power(), 0.0f);
}
