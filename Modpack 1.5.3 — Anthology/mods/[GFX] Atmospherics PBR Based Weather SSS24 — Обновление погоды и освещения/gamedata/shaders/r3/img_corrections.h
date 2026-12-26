#ifndef IMG_CORRECTIONS_H
#define IMG_CORRECTIONS_H
#include "common.h"
#include "anomaly_shaders.h"

static const float3 IMGC_LUMA = float3(0.2126f, 0.7152f, 0.0722f);

#define IMGC_GRADE_STRENGTH   0.25f
#define IMGC_GRADE_FADE_START 0.02f
#define IMGC_GRADE_FADE_END   0.50f
#define IMGC_GRADE_MAX_GAIN   3.0f

float3 img_corrections(float3 img)
{
    float exposure   = pp_img_corrections.x;
    float gamma      = pp_img_corrections.y;
    float saturation = pp_img_corrections.z;
    bool  grade_any  = any(pp_img_cg.rgb > 0.0f);
    bool  grade_on   = grade_any
                    && (any(pp_img_cg.rgb != pp_img_cg.ggg) || pp_img_cg.g < 0.002f);

    [branch]
    if (exposure == 1.0f && gamma == 1.0f && saturation == 1.0f && !grade_on)
        return grade_any ? saturate(img) : img;

    float3 lin = SRGBToLinear(saturate(img));

    lin *= exposure;

    if (grade_on)
    {
        float3 tint = SRGBToLinear(saturate(pp_img_cg.rgb));
        tint = tint / max(dot(tint, IMGC_LUMA), 1e-4f);
        tint = min(tint, IMGC_GRADE_MAX_GAIN);

        float luma = dot(lin, IMGC_LUMA);
        float w    = IMGC_GRADE_STRENGTH
                   * (1.0f - smoothstep(IMGC_GRADE_FADE_START, IMGC_GRADE_FADE_END, luma));
        lin *= lerp(1.0f, tint, w);
    }

    float Y = dot(lin, IMGC_LUMA);
    lin = Y + (lin - Y) * saturation;

    float minc = min(lin.r, min(lin.g, lin.b));
    [branch]
    if (minc < 0.0f)
        lin = Y + (lin - Y) * (Y / max(Y - minc, 1e-5f));

    float maxc = max(lin.r, max(lin.g, lin.b));
    [branch]
    if (maxc > 1.0f)
        lin /= maxc;

    img = LinearTosRGB(saturate(lin));
    [branch]
    if (gamma != 1.0f)
        img = pow(img, 1.0f / max(gamma, 0.01f));

    return saturate(img);
}

#endif
