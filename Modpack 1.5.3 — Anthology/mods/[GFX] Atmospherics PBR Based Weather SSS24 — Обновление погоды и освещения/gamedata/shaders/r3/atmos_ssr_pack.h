#ifndef ATMOS_SSR_PACK_H
#define ATMOS_SSR_PACK_H

#define SSR_F_REL_MAX  4.0f

float ssr_ign(float2 px)
{
    return frac(52.9829189f * frac(dot(px, float2(0.06711056f, 0.00583715f))));
}

float4 ssr_pack(float3 W, float rough, float f_rel, float2 px)
{
    float n  = ssr_ign(px);
    uint3 wq = (uint3)min(floor(sqrt(saturate(W)) * 63.0f + n), 63.0f);
    uint  rq = (uint)round(saturate(rough) * 63.0f);
    uint3 v  = (wq << 2) | uint3((rq >> 4) & 3, (rq >> 2) & 3, rq & 3);
    float fq = min(floor(sqrt(saturate(f_rel / SSR_F_REL_MAX)) * 255.0f + n), 255.0f);
    return float4(float3(v) / 255.0f, fq / 255.0f);
}

void ssr_unpack(float4 g, out float3 W, out float rough, out float f_rel)
{
    uint3  v = (uint3)round(saturate(g.rgb) * 255.0f);
    float3 e = float3(v >> 2) / 63.0f;
    W     = e * e;
    rough = float(((v.r & 3) << 4) | ((v.g & 3) << 2) | (v.b & 3)) / 63.0f;
    float ef = saturate(g.a);
    f_rel = ef * ef * SSR_F_REL_MAX;
}

float ssr_unpack_weight(float4 g)
{
    uint3  v = (uint3)round(saturate(g.rgb) * 255.0f);
    float3 e = float3(v >> 2) / 63.0f;
    return max(e.r * e.r, max(e.g * e.g, e.b * e.b));
}

#endif
