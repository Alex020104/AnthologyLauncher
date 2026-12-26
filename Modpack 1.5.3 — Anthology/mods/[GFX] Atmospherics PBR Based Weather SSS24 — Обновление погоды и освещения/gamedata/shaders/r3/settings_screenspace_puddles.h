// [ SETTINGS ] [ PUDDLES ]

#include "atmos_features.h"
#include "atmos_opt_puddles.h"

#define G_PUDDLES_GLOBAL_SIZE				1.1f
#define G_PUDDLES_SIZE						1.0f
#define G_PUDDLES_BORDER_HARDNESS			0.7f
#define G_PUDDLES_TERRAIN_EXTRA_WETNESS		0.25f
#if ATMOS_SSR
#define G_PUDDLES_REFLECTIVITY				0.8f
#else
#define G_PUDDLES_REFLECTIVITY				0.5f
#endif
#define G_PUDDLES_TINT						float3(1.0f, 1.0f, 1.0f) // Puddles tint RGB.

#define G_PUDDLES_RIPPLES
#define G_PUDDLES_RIPPLES_SCALE				1.0f
#define G_PUDDLES_RIPPLES_INTENSITY			1.0f
#define G_PUDDLES_RIPPLES_RAINING_INT		0.1f
#define G_PUDDLES_RIPPLES_SPEED				1.0f

#define G_PUDDLES_RAIN_RIPPLES_INTENSITY	1.0f
#define G_PUDDLES_RAIN_RIPPLES_SCALE		1.0f	// Rain ripples scale

#define G_PUDDLES_REFRACTION_INTENSITY		1.0f	// Refraction intensity

