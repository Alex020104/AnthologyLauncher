#ifndef SSFX_IL_SHARED_H
#define SSFX_IL_SHARED_H

#define IL_STORE_GAIN 20.0f

float3 il_encode_x(float3 x)
{
    return sqrt(x * (1.0f / (1.0f + max(x.r, max(x.g, x.b)))));
}

float3 il_decode_x(float3 enc)
{
    float3 y = enc * enc;
    return y * (1.0f / max(1.0f - max(y.r, max(y.g, y.b)), 1.0f / 64.0f));
}

float3 il_encode(float3 bounce) { return il_encode_x(bounce * IL_STORE_GAIN); }
float3 il_decode(float3 enc)    { return il_decode_x(enc) * (1.0f / IL_STORE_GAIN); }

#define IL_DEPTH_LOG_MIN   (-4.321928f)
#define IL_DEPTH_LOG_RANGE 12.550747f
#define IL_DEPTH_VALID     (0.5f / 255.0f)

float il_encode_depth(float z)
{
    return (1.0f + 254.0f * saturate((log2(z) - IL_DEPTH_LOG_MIN) / IL_DEPTH_LOG_RANGE)) / 255.0f;
}

float  il_depth_log2(float  a) { return (a * 255.0f - 1.0f) * (IL_DEPTH_LOG_RANGE / 254.0f) + IL_DEPTH_LOG_MIN; }
float4 il_depth_log2(float4 a) { return (a * 255.0f - 1.0f) * (IL_DEPTH_LOG_RANGE / 254.0f) + IL_DEPTH_LOG_MIN; }

#define GB_GROUND_COS  0.7f
#define GB_ALBEDO      float3(0.121f, 0.121f, 0.121f)

#define GB_FLORA_VIEW_MIN 0.3f

#define GB_OPEN_LO 0.0f
#define GB_OPEN_HI 0.5f

#endif
