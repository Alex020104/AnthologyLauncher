#ifndef ATMOS_DITHER_H
#define ATMOS_DITHER_H

#define ATMOS_DEBAND_THRESHOLD  3.0f
#define ATMOS_DEBAND_RADIUS     20.0f
#define ATMOS_DITHER_STEPS      1.75f

float atmos_ign(float2 pix)
{
    return frac(52.9829189f * frac(dot(pix, float2(0.06711056f, 0.00583715f))));
}

float atmos_tpdf(float2 pix)
{
    return atmos_ign(pix) + atmos_ign(pix + float2(47.0f, 17.0f)) - 1.0f;
}

#endif
