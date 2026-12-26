#ifndef ATMOS_HUD_HS_H
#define ATMOS_HUD_HS_H

#include "atmos_shared.h"

float atmos_hud_hs_read(int2 p)
{
#ifdef USE_MSAA
	return -1.0f;
#else
	int2 b0 = int2(p.x - p.x % 3, p.y & ~1);
	[loop] for (int a = 0; a < 5; a++)
	{
		int2 b  = b0 + ((a == 1) ? int2(-3, 0) : (a == 2) ? int2(3, 0) : (a == 3) ? int2(0, -2) : (a == 4) ? int2(0, 2) : int2(0, 0));
		uint c  = 0u;
		bool ok = true;
		[unroll] for (int i = 0; i < 6; i++)
		{
			int3   q = int3(b + int2(i % 3, i / 3), 0);
			float4 P = s_position.Load(q);
			float  m = gbuf_unpack_mtl(P.w);
			ok = ok && P.z > SKY_EPS && (hud_mtl_encoded(m) || hud_mtl_pbr(m));
			c |= ((uint)round(s_diffuse.Load(q).a * 255.0f) & 3u) << (2u * (uint)i);
		}
		if (ok)
			return exp2(lerp(ATMOS_HS_LOG_LO, ATMOS_HS_LOG_HI, (float)c / 4095.0f));
	}
	return -1.0f;
#endif
}

void atmos_hud_hs_load(int2 p, float m)
{
	if (!SSFX_IS_TERRAIN(m) && abs(m - MAT_FLORA_SENTINEL) > MAT_FLORA_SENTINEL_E && atmos_is_hud_mtl(m))
		g_atmos_hs = atmos_hud_hs_read(p);
}

#endif
