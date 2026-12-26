#include "common.h"
#include "atmos_light_volume.h"

float4 main(float4 P : POSITION) : SV_Position
{
	return atmos_light_volume(P, true);
}
FXVS;
