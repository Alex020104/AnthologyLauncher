#include "common.h"
#include "dlss_contract.h"
#include "screenspace_mvectors.h"

uniform float4 heatvision_params1;
uniform float4 shader_param_8;

struct vv
{
    float4 P : POSITION;
    float2 tc : TEXCOORD0;
    float4 c : COLOR0;
    float4 previous : TEXCOORD1;
};
struct v2p
{
    float2 tc : TEXCOORD0;
    float4 c : COLOR0;
#ifdef USE_SOFT_PARTICLES
    float4 tctexgen : TEXCOORD1;
#endif
    float4 current_clip : TEXCOORD2;
    float4 previous_clip : TEXCOORD3;
    float motion_enabled : TEXCOORD4;
    float fog : FOG;
    float4 hpos : SV_Position;
};
uniform float4x4 mVPTexgen;

uniform float4 bus_ant_lod_fx;
v2p main(vv v)
{
    v2p o;
    o.hpos = mul(m_WVP, v.P);
    o.current_clip = o.hpos;
    o.previous_clip = mul(m_vp_prev, float4(v.previous.xyz, 1));
    o.motion_enabled = v.previous.w * dlss_params.x;
    o.tc = v.tc;
    o.c = unpack_D3DCOLOR(v.c);
#ifdef USE_SOFT_PARTICLES
    o.tctexgen = mul(mVPTexgen, v.P);
    o.tctexgen.z = o.hpos.z;
    o.tctexgen.xy += dlss_raster_uv(float2(0, 0)) * o.tctexgen.w;
#endif
    o.fog = saturate(calc_fogging(v.P));
    // Only the four emitters routed to the separate impact target are
    // displayed from this frame alone. Keep depth UVs on the scene grid.
    bool impact = o.motion_enabled > 1.5f && dlss_params.x > 0.5f &&
                  heatvision_params1.x < 0.5f && shader_param_8.x < 1.0f;
    if (!impact) o.hpos.xy = dlss_raster_clip(o.hpos);
    // Camera-space depth. Leave near HUD sprites and separated water impacts alone.
    if (bus_ant_lod_fx.x > 0.0f && v.previous.w < 1.5f && o.current_clip.w > 1.0f)
    {
        float fade = 1.0f - smoothstep(bus_ant_lod_fx.x*(1.0f-bus_ant_lod_fx.y),bus_ant_lod_fx.x,o.current_clip.w);
        o.c.a *= fade;
        if (fade <= 0.0f) o.hpos = float4(0,0,-1,1);
    }
    return o;
}
