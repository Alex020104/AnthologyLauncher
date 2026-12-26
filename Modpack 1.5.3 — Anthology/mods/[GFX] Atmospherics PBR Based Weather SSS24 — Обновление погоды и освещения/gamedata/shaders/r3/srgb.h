float LinearTosRGB(float gammaPre)
{
    float Low  = gammaPre * 12.92f;
    float High = 1.055f * pow(max(gammaPre, 0.0f), 1.0f / 2.4f) - 0.055f;
    return (gammaPre < 0.0031308f) ? Low : High;
}

float3 LinearTosRGB(float3 gammaPre)
{
    gammaPre = max(0.0f, gammaPre);
    return float3(
        LinearTosRGB(gammaPre.r),
        LinearTosRGB(gammaPre.g),
        LinearTosRGB(gammaPre.b));
}

float SRGBToLinear(float gammaPre)
{
    float Low  = gammaPre / 12.92f;
    float High = pow(max((gammaPre + 0.055f) / 1.055f, 0.0f), 2.4f);
    return (gammaPre <= 0.04045f) ? Low : High;
}

float3 SRGBToLinear(float3 gammaPre)
{
    gammaPre = max(0.0f, gammaPre);
    return float3(
        SRGBToLinear(gammaPre.r),
        SRGBToLinear(gammaPre.g),
        SRGBToLinear(gammaPre.b));
}

#include "tonemap_srgb.h"
