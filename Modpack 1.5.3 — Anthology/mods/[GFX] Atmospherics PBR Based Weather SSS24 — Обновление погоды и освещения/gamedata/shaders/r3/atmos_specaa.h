#ifndef ATMOS_SPECAA_H
#define ATMOS_SPECAA_H

#include "pbr_brdf_hud.h"

float atmos_specaa_class(float m)
{
    return SSFX_IS_TERRAIN(m) ? 2.0f : (abs(m - MAT_FLORA_SENTINEL) <= MAT_FLORA_SENTINEL_E) ? 1.0f : atmos_is_hud_mtl(m) ? 3.0f : 0.0f;
}

float atmos_specaa_var(float3 N, float m)
{
    float3 dnx = ddx_fine(N), dny = ddy_fine(N);
    float  c   = atmos_specaa_class(m);
    return dot(dnx, dnx) * ((abs(ddx_fine(c)) > 0.5f) ? 0.0f : 1.0f) + dot(dny, dny) * ((abs(ddy_fine(c)) > 0.5f) ? 0.0f : 1.0f);
}

#endif
