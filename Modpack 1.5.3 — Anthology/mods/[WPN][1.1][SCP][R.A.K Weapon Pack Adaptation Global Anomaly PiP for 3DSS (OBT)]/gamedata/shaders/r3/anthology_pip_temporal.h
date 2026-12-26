#ifndef ANTHOLOGY_PIP_TEMPORAL_INCLUDED
#define ANTHOLOGY_PIP_TEMPORAL_INCLUDED

#include "anthology_pip_motion_sample.h"

uniform float4 scope_lense_detail;
uniform float4 scope_lense_quality;
uniform float4 scope_lense_main_view;

Texture2D<float4> s_pip_main_effects;
Texture2D<float4> s_pip_capture_effects;
float4 scope_lense_live_effects;

float3 pip_refresh_effects(float3 color, float2 lens_uv, float2 captured_uv)
{
    [branch] if (scope_lense_live_effects.x > 0.5)
    {
        float2 main_uv = (lens_uv - 0.5) * scope_lense_main_view.xy + scope_lense_main_view.zw;
        float4 old_fx = s_pip_capture_effects.SampleLevel(smp_base, saturate(captured_uv), 0);
        float4 now_fx = s_pip_main_effects.SampleLevel(smp_base, saturate(main_uv + scope_lense_live_effects.yz), 0);
        if (now_fx.a >= 0.0 && old_fx.a >= 0.0)
            color = max(0.0, color - old_fx.rgb + now_fx.rgb);
    }
    return color;
}

float3 pip_project_capture(float2 uv)
{
    // One camera transform for the whole image. Texture matches and current
    // depth cannot deform individual patches of a reused capture.
    float4 clip = mul(scope_lense_reproject, float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 1.0, 1.0));
    float2 captured_uv = clip.xy / max(clip.w, 0.0001) * float2(0.5, -0.5) + 0.5;
    float edge = min(min(captured_uv.x, captured_uv.y), min(1.0 - captured_uv.x, 1.0 - captured_uv.y));
    float valid = clip.w > 0.0001 ? smoothstep(0.0, 2.0 * max(screen_res.z, screen_res.w), edge) : 0.0;
    return float3(captured_uv, valid);
}

float3 pip_capture_color(float2 uv)
{
    // This SRV can be smaller than the main display. Border taps must
    // stay on capture texel centres even with a wrap-addressed sampler.
    uint captureWidth, captureHeight;
    s_second_vp.GetDimensions(captureWidth, captureHeight);
    float2 inset = 0.5 / max(float2(captureWidth, captureHeight), 1.0);
    return s_second_vp.SampleLevel(smp_base, clamp(uv, inset, 1.0 - inset), 0).rgb;
}


float3 pip_defocus(float2 uv)
{
    uint w, h;
    s_second_vp.GetDimensions(w,h);
    float2 radius = 0.021 * float2(float(h)/max(float(w),1.0),1.0);
    float3 accum = pip_capture_color(uv);
    accum += 0.94530278 * (pip_capture_color(uv + radius * float2(-0.1505148, 0.1378839)) + pip_capture_color(uv - radius * float2(-0.1505148, 0.1378839)));
    accum += 0.84472006 * (pip_capture_color(uv + radius * float2(0.0309097, -0.3521996)) + pip_capture_color(uv - radius * float2(0.0309097, -0.3521996)));
    accum += 0.75483960 * (pip_capture_color(uv + radius * float2(0.2777131, 0.3622275)) + pip_capture_color(uv - radius * float2(0.2777131, 0.3622275)));
    accum += 0.67452267 * (pip_capture_color(uv + radius * float2(-0.5318061, -0.0940690)) + pip_capture_color(uv - radius * float2(-0.5318061, -0.0940690)));
    accum += 0.60275166 * (pip_capture_color(uv + radius * float2(0.5166925, -0.3286775)) + pip_capture_color(uv - radius * float2(0.5166925, -0.3286775)));
    accum += 0.53861729 * (pip_capture_color(uv + radius * float2(-0.1757529, 0.6537922)) + pip_capture_color(uv - radius * float2(-0.1757529, 0.6537922)));
    accum += 0.48130698 * (pip_capture_color(uv + radius * float2(-0.3392184, -0.6531444)) + pip_capture_color(uv - radius * float2(-0.3392184, -0.6531444)));
    accum += 0.43009464 * (pip_capture_color(uv + radius * float2(0.7425987, 0.2711959)) + pip_capture_color(uv - radius * float2(0.7425987, 0.2711959)));
    accum += 0.38433143 * (pip_capture_color(uv + radius * float2(-0.7779527, 0.3211276)) + pip_capture_color(uv - radius * float2(-0.7779527, 0.3211276)));
    accum += 0.34343755 * (pip_capture_color(uv + radius * float2(0.3771197, -0.8058830)) + pip_capture_color(uv - radius * float2(0.3771197, -0.8058830)));
    accum += 0.30689488 * (pip_capture_color(uv + radius * float2(0.2799544, 0.8925388)) + pip_capture_color(uv - radius * float2(0.2799544, 0.8925388)));
    accum += 0.27424045 * (pip_capture_color(uv + radius * float2(-0.8469942, -0.4908505)) + pip_capture_color(uv - radius * float2(-0.8469942, -0.4908505)));
    return accum / 14.16211997;
}

float3 pip_capture_detail(float2 uv)
{
    float2 d = 0.65 / max(scope_lense_quality.yz, 1.0);
    float3 center = pip_capture_color(uv);
    float3 x = pip_capture_color(uv-float2(d.x,0)) + pip_capture_color(uv+float2(d.x,0));
    float3 y = pip_capture_color(uv-float2(0,d.y)) + pip_capture_color(uv+float2(0,d.y));
    return lerp((x+y)*0.25, center, lerp(0.35,1.0,saturate(scope_lense_detail.x*0.5)));
}

float4 pip_lens_sample(float2 uv, bool detail)
{
    float3 p = pip_project_capture(uv);
    [branch] if (scope_lense_imaging.w > 0.5)
        return float4(pip_defocus(p.xy),p.z);
    bool refresh = false;
    [branch] if (scope_lense_motion.x > 0.5)
    {
        float4 address = pip_sample_motion_map(uv);
        // Missing history and sky remain in the lens camera in all AA modes.
        if (address.z != 10001.0 && address.w >= 0.9999)
        {
            p = float3(address.xy,1.0);
            refresh = true;
        }
    }
    float3 color = detail ? pip_capture_detail(p.xy) : pip_capture_color(p.xy);
    if (refresh) color = pip_refresh_effects(color, uv, p.xy);
    return float4(color,p.z);
}
float4 sample_second_vp(float2 uv) { return pip_lens_sample(uv,false); }
float4 sample_second_vp_detail(float2 uv) { return pip_lens_sample(uv,true); }
#endif
