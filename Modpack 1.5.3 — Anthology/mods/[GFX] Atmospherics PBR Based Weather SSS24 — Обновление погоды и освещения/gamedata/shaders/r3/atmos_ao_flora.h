#ifndef ATMOS_AO_FLORA_H
#define ATMOS_AO_FLORA_H

#define ATMOS_AO_FLORA_MTL      1.182796f

float3 atmos_ao_normal(float3 N, float3 P, float2 pix, float mtl_hemi)
{
    if (abs(gbuf_unpack_mtl(mtl_hemi) - ATMOS_AO_FLORA_MTL) > 0.03f)
        return N;
    // Keep a camera-facing component on double-sided cards, but retain relief.
    float3 V = -P * rsqrt(max(dot(P,P),1e-8f));
    float3 F = dot(N,V) < 0.0f ? -N : N;
    float3 H = lerp(V,F,0.42f);
    return H * rsqrt(max(dot(H,H),1e-8f));
}

#endif
