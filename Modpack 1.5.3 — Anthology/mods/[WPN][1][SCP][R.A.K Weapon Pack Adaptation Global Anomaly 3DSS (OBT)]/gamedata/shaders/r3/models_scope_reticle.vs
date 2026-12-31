#include "common.h"
#include "skin.h"

uniform float4 m_hud_params;
uniform float4 bus_ant_glass;
uniform float4 s3ds_param_3;
uniform float4 s3ds_param_4;
struct vf
{
    float4 hpos : SV_Position;
    float2 tc0 : TEXCOORD0;	
	float3 w_P : POSITION0;
	float3 w_T : TANGENT0;
	float3 w_B : BINORMAL0;
	float3 w_N : NORMAL0;
	float3 v_P : POSITION1;
	float3 v_T : TANGENT1;
	float3 v_B : BINORMAL1;
	float3 v_N : NORMAL1;
};

vf     _main (v_model v)
{
    vf o;

    o.hpos = mul(m_WVP, v.P);
    // A convex cover can sit in front of the reticle plane (M82A2: 2.01 mm).
    // Offset depth for the convex cover. Seal only the closed perimeter in XY.
    int kind = (int)round(s3ds_param_3.y);
    bool through = bus_ant_glass.z>0.5f && bus_ant_glass.w>0.5f ?
                   (bus_ant_glass.y>0.5f) : (((int)round(s3ds_param_4.w) & 4)!=0);
    if (!through && kind!=6 && kind!=8 && o.hpos.w>0.01f)
    {
        float closed=1.0f-smoothstep(0.58f,0.96f,saturate(m_hud_params.x));
        float shift=0.003f*closed;
        // Project the radial direction in the lens tangent plane. The physical
        // housing still wins the depth test, and fully aimed glass is unchanged.
        float2 uv=v.tc.xy-0.5f;
        float4 radial=mul(m_WVP,float4(v.T*uv.x+v.B*uv.y,0.0f));
        float2 dp=(radial.xy*o.hpos.w-o.hpos.xy*radial.w)*screen_res.xy;
        float2 dir=dp*rsqrt(max(dot(dp,dp),1e-10f));
        float border=1.25f*closed*smoothstep(0.40f,0.49f,length(uv));
        o.hpos.xy+=dir*(2.0f*border*o.hpos.w)*screen_res.zw;
        float4 p = mul(m_P,float4(0,0,o.hpos.w-shift,1));
        o.hpos.z = lerp(o.hpos.z, min(o.hpos.z,max(0.0f,p.z*o.hpos.w/max(1e-5f,p.w))), step(1e-7f,shift));
    }
    o.tc0 = v.tc.xy;

	o.w_P = mul(m_W, v.P).xyz;
	o.w_T = mul(m_W, v.T).xyz;
	o.w_B = mul(m_W, v.B).xyz;
	o.w_N = mul(m_W, v.N).xyz;

	o.v_P = mul(m_WV, v.P).xyz;
	o.v_T = mul(m_WV, v.T).xyz;
	o.v_B = mul(m_WV, v.B).xyz;
	o.v_N = mul(m_WV, v.N).xyz;
	
    return o;
}

#ifdef SKIN_NONE
vf main(v_model v) { return _main(v); }
#endif

#ifdef SKIN_0
vf main(v_model_skinned_0 v) { return _main(skinning_0(v)); }
#endif

#ifdef SKIN_1
vf main(v_model_skinned_1 v) { return _main(skinning_1(v)); }
#endif

#ifdef SKIN_2
vf main(v_model_skinned_2 v) { return _main(skinning_2(v)); }
#endif

#ifdef SKIN_3
vf main(v_model_skinned_3 v) { return _main(skinning_3(v)); }
#endif

#ifdef SKIN_4
vf main(v_model_skinned_4 v) { return _main(skinning_4(v)); }
#endif
