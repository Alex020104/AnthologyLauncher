/*
	Common functions used by lighting 
	Material table
	
	/////////////////
	Anomaly Team 2020
	/////////////////
*/
#include "common.h"

// SSS Settings
#include "settings_screenspace_FLORA.h"

//Material table
#define MAT_FLORA_SENTINEL   1.182796f
#define MAT_FLORA_SENTINEL_E 0.030f

#define MAT_TERRAIN_SENTINEL   1.311828f
#define MAT_TERRAIN_SENTINEL_E 0.030f

#define MAT_HUD_MIN  1.180f

#define MAT_FLORA        0.15f
#define MAT_FLORA_ELIPSON 0.04f

// Simple subsurface scattering
float3 SSS(float3 N, float3 V, float3 L)
{
	float S = saturate(dot(V, -(L + N))) * ssfx_florafixes_2.x;
    // The light pass already applies radiance. Only tint transmission here.
    float3 sun = SRGBToLinear(max(L_sun_color.rgb, 0.0f));
    float3 tint = sun / max(max(sun.x, max(sun.y, sun.z)), 1.0f);
    return saturate(S) * lerp(1.0f.xxx, tint, saturate(ssfx_florafixes_2.y));
}