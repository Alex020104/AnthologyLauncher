uniform float4 bus_ant_lod_grass;
// Anthology's instanced detail stream supplies the transform in slot 1.
#define SSFX_WIND_ISGRASS
#include "pance_grass.h"
#include "pance_ccon.h"
uniform float4 consts;
uniform float4 dt_fade_params;
uniform int grass_align;

#ifdef SSFX_WIND
    #include "screenspace_wind.h"
#else
    uniform float4 wave;
    uniform float4 dir2D;
#endif

#if defined(SSFX_INTER_GRASS) && SSFX_INT_GRASS > 0
uniform float4 benders_setup;
uniform float4 benders_pos[32];
uniform float4 benders_prevpos[32];

float3 pance_bend(float3 worldPos, float height, bool history)
{
    [loop] for (int i=0; i<min(16,SSFX_INT_GRASS+1); ++i)
    {
        float4 sphere = history ? benders_prevpos[i] : benders_pos[i];
        float4 push = history ? benders_prevpos[i+16] : benders_pos[i+16];
        float3 delta = worldPos - sphere.xyz;
        bool player = sphere.w <= 0.0;
        float range = player ? benders_setup.x : sphere.w;
        float planar = saturate(1.0 - length(delta.xz) / max(range, 0.001));
        float vertical = saturate(1.0 - abs(delta.y) / (player ? 2.0 : range));
        float3 radial = delta * rsqrt(max(dot(delta,delta), 1e-8));
        float3 direction = push.y < -1.0 ? radial : push.xyz;
        float limit = push.y < -1.0 ? 1.0 : saturate(5.0*dot(radial,direction));
        float2 strength = player ? benders_setup.yz : push.ww;
        float influence = planar * vertical * height;
        worldPos.xz += 2.0 * influence * strength.x * limit * direction.xz;
        worldPos.y -= 0.6 * influence * strength.y * limit;
    }
    return worldPos;
}
#endif

float pance_scale(float3 pivot)
{
    float3 d = pivot - eye_position.xyz;
    if (dt_fade_params.x > 1.5)
    {
        float2 light = pivot.xz - dt_fade_params.zw;
        return saturate(1.0 - 0.005 * dot(light,light));
    }
    if (dt_fade_params.x > 0.5)
        return saturate(1.0 - 0.005 * (dot(d,d)-dt_fade_params.y));
    return 1.0;
}

float4 pance_position(float3 worldPos, float height, float flex, bool history, bool grounded)
{
    // Skip stock wind, SSFX wind and interaction in both temporal samples.
    [branch] if (!grounded)
    {
#ifdef SSFX_WIND
        worldPos += ssfx_wind_grass(worldPos, height, ssfx_wind_setup(), history);
#else
        float t = calc_cyclic(dot(float4(worldPos,1.0),wave));
        worldPos.xz += calc_xz_wave(dir2D.xy*t,flex);
#endif
#if defined(SSFX_INTER_GRASS) && SSFX_INT_GRASS > 0
        worldPos = pance_bend(worldPos,height,history);
#endif
    }
    return float4(worldPos,1.0);
}

PanceVarying main(v_detail v, float4 rowX : TEXCOORD1, float4 rowY : TEXCOORD2,
                  float4 rowZ : TEXCOORD3, float4 terrain : TEXCOORD4, float4 light : TEXCOORD5)
{
    PanceVarying o;
    float3 pivot=float3(rowX.w,rowY.w,rowZ.w);
    float3 p=float3(dot(rowX,v.pos),dot(rowY,v.pos),dot(rowZ,v.pos));
    float fade=pance_scale(pivot);
    if (bus_ant_lod_grass.x>0)
        fade=min(fade,1.0f-smoothstep(bus_ant_lod_grass.x*(1.0f-bus_ant_lod_grass.y),bus_ant_lod_grass.x,length(pivot-eye_position.xyz)));
    p=lerp(pivot,p,fade);
    float h=p.y-pivot.y;
    p.xz-=terrain.xz*(0.5*h*grass_align);
    float flex=float(v.misc.z)*consts.x;
    bool grounded;
    o.uv=float2(v.misc.xy)*consts.xy;
    o.card=pr_atlas_uv(o.uv,grounded);
    float4 world=pance_position(p,h,flex,false,grounded);
    o.eyeHemi=float4(mul(m_V,world).xyz,clamp(light.y,0.05,1.0));
    o.normalAlpha=float4(mul((float3x3)m_WV,terrain.xyz),terrain.w);
    float2 seed=(p.xz+rowX.xx*2.0)*ssfx_floravariation.y;
    o.noiseHeight=float2(hash12(floor(seed)),h);
    o.screen=mul(m_VP,world);
#ifdef SSFX_MV_LOADED
    o.currentClip=o.screen;
    o.previousClip=mul(m_vp_prev,pance_position(p,h,flex,true,grounded));
    // The renderer sets x=0 for the camera, 1 for sun shadows and 2 for local shadows.
    if (dt_fade_params.x < 0.5f)
        o.screen.xy=ssfx_taa_jitter(o.screen);
#endif
    return o;
}
