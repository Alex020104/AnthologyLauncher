#include "common.h"
#include "wd_arc_field.h"

static const float WD_NIXIE_FLICKER = 0.14;
static const float WD_NIXIE_LIMB = 1.6;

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
	float4 t_base = s_base.Sample( smp_base, I.tc0 );

	float facing = saturate( dot( normalize(I.N), normalize(-I.P) ) );
	float grazing = 1.0f - facing;
	float limb = 1.0f + WD_NIXIE_LIMB * grazing * grazing;
	float3 color = lerp( WD_NIXIE_CORE, WD_NIXIE_EDGE, grazing * grazing ) * limb;

	float flicker = 1.0f - WD_NIXIE_FLICKER * (0.5f + 0.5f * sin(timers.x * 41.0f) * sin(timers.x * 13.7f));
#ifdef WD_ARC_FIELD
	flicker *= wd_tube_surge();
#endif

	// Readable digits without HDR peaks, halo flicker or overdrive.
    float3 unlit = color * (ant64_readout() / max(1.0f,max(color.x,max(color.y,color.z))));
    return float4(lerp(unlit,color*flicker,ant64_power()) * t_base.r,1.0f);
}
