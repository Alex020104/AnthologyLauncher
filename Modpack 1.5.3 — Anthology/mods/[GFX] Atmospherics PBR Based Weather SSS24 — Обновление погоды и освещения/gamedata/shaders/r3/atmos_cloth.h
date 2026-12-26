#ifndef ATMOS_CLOTH_H
#define ATMOS_CLOTH_H

float cloth_alpha(float rough) { return clamp(rough * rough, 0.07f, 1.0f); }

float cloth_E(float nv, float a)
{
    float x = sqrt(sqrt(saturate(nv))), y = log(clamp(a, 0.07f, 1.0f));
    float x2 = x * x, x3 = x2 * x, x4 = x2 * x2, x5 = x4 * x;
    return saturate((+0.74783f + y * (-0.08033f + y * (-0.02936f + y * -0.02431f)))
         + x * (+1.87373f + y * (+1.23609f + y * (+0.55298f + y * +0.31272f)))
         + x2 * (-4.74969f + y * (-4.62040f + y * (-2.54330f + y * -1.35058f)))
         + x3 * (+2.17412f + y * (+8.42488f + y * (+5.51987f + y * +2.89826f)))
         + x4 * (+0.60270f + y * (-7.55201f + y * (-6.22618f + y * -3.05272f)))
         + x5 * (-0.48141f + y * (+2.71719f + y * (+2.74111f + y * +1.21329f))));
}

float cloth_E_avg(float a)
{
    float y = log(clamp(a, 0.07f, 1.0f));
    return ((-0.00748f * y - 0.02196f) * y + 0.08673f) * y + 0.30034f;
}

float3 cloth_sheen(float3 f0, float3 albedo, float rough, float a)
{
    float  r  = clamp(rough, 0.04f, 1.0f);
    float  A  = ggx_env_avg_a(r), B = ggx_env_avg_b(r);
    float  e1 = A + B;
    float3 ms = min(1.0f + f0 * ((1.0f - e1) / max(e1, 0.05f)), 3.0f);
    float3 Eg = (f0 * A + B) * ms;
    float3 c  = saturate(albedo) + 0.002f;
    return min(Eg / max(cloth_E_avg(a), 1e-3f) * (0.5f + 0.5f * c / dot(c, float3(0.2126f, 0.7152f, 0.0722f))), 1.0f);
}

float cloth_D(float nDotH, float a)
{
    float k  = 1.0f / a;
    float s2 = saturate(1.0f - nDotH * nDotH);
    return (2.0f + k) / (2.0f * 3.14159265f) * pow(max(s2, 1e-8f), 0.5f * k);
}

float cloth_L(float x, float a)
{
    float w = 1.32805f - 1.59612f / (1.0f + 0.20375f * pow(a, -0.55825f));
    float A = lerp(11.9095f, 13.7000f, w), B = lerp(4.68753f, 2.92754f, w), C = lerp(0.33467f, 0.28670f, w);
    float D = lerp(-2.22664f, -0.81757f, w), E = lerp(-1.76591f, -1.22466f, w);
    return A / (1.0f + B * pow(max(x, 1e-6f), C)) + D * x + E;
}

float cloth_lambda(float c, float a)
{
    return exp((c < 0.5f) ? cloth_L(c, a) : 2.0f * cloth_L(0.5f, a) - cloth_L(1.0f - c, a));
}

float cloth_V(float nDotL, float nDotV, float a)
{
    float ll = pow(cloth_lambda(nDotL, a), 1.0f + 2.0f * pow(1.0f - saturate(nDotL), 8.0f));
    return 1.0f / max((1.0f + cloth_lambda(nDotV, a) + ll) * 4.0f * nDotV * nDotL, 1e-6f);
}

float cloth_diffuse_share(float3 sheen, float Ev, float El)
{
    return saturate(1.0f - max(sheen.r, max(sheen.g, sheen.b)) * max(Ev, El));
}

#endif
