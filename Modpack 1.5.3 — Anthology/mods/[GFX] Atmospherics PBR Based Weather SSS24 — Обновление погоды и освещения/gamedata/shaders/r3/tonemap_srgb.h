#define PBRN_START     0.8f
#define PBRN_DESAT     0.17f
#define PBRN_EXPOSURE  0.93f
#define PBRN_BLOOM     1.0f
#define PBRN_WHITE     11.2f
#define SKY_TINT_GAIN  1.34f

float pbrn_peak(float peak)
{
    const float d = 1.0f - PBRN_START;
    return 1.0f - d * d / (peak + d - PBRN_START);
}

float3 tm_pbr_neutral(float3 c)
{
    float peak = max(c.r, max(c.g, c.b));
    [branch]
    if (peak < PBRN_START)
    {
        return c;
    }
    else
    {
        float newPeak = pbrn_peak(peak);
        c *= newPeak / peak;

        float g = 1.0f - 1.0f / (PBRN_DESAT * (peak - newPeak) + 1.0f);
        return lerp(c, newPeak.xxx, g);
    }
}

float3 tonemap_sRGB(float3 x, float w)
{
    x = tm_pbr_neutral(x * PBRN_EXPOSURE) / pbrn_peak(w);

    return saturate(LinearTosRGB(x));
}

float3 tonemap_sRGB_inv(float3 y, float w)
{
    y *= pbrn_peak(w);
    float q = max(y.r, max(y.g, y.b));
    [branch]
    if (q < PBRN_START)
    {
        return y / PBRN_EXPOSURE;
    }
    else
    {
        const float d = 1.0f - PBRN_START;
        float p = min(d * d / max(1.0f - q, 1e-4f) - d + PBRN_START, 64.0f);

        float k = PBRN_DESAT * (p - q) + 1.0f;
        float3 c = (y - (1.0f - 1.0f / k) * q) * k;
        return max(c, 0.0f) * (p / q) / PBRN_EXPOSURE;
    }
}

float3 tonemap_sRGB_delta(float3 img, float3 lin_from, float3 lin_to, float w)
{
    return saturate(img + tonemap_sRGB(lin_to, w) - tonemap_sRGB(lin_from, w));
}

float3 tonemap_add_sRGB(float3 img, float3 add, float w)
{
    float3 lin = tonemap_sRGB_inv(SRGBToLinear(img), w);
    return tonemap_sRGB_delta(img, lin, lin + SRGBToLinear(add) * (PBRN_BLOOM / PBRN_EXPOSURE), w);
}
