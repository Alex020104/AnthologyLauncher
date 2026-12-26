#ifndef ATMOS_PBR_CODE_H
#define ATMOS_PBR_CODE_H

uint atmos_pbr_code(float4 alb_gloss)
{
    uint3 k = (uint3)round(saturate(alb_gloss.rgb) * 255.0f);
    return (k.r & 3u) | ((k.g & 3u) << 2) | ((k.b & 3u) << 4);
}

float atmos_pbr_metal(float4 alb_gloss)
{
    uint c = atmos_pbr_code(alb_gloss);
    return ((c & 32u) || c == 31u) ? 0.0f : (float)c / 30.0f;
}

bool atmos_pbr_cloth(float4 alb_gloss)
{
    return atmos_pbr_code(alb_gloss) == 31u;
}

float atmos_pbr_sss(float4 alb_gloss)
{
    return (atmos_pbr_code(alb_gloss) & 32u) ? 1.0f : 0.0f;
}

float atmos_pbr_transl(float4 alb_gloss)
{
    uint c = atmos_pbr_code(alb_gloss);
    return (c & 32u) ? (float)(c & 31u) / 31.0f : 0.0f;
}

#endif
