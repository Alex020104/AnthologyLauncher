#include "common.h"
#include "DX11\tess.h"

// Single per-draw cap. Do not subdivide a distant triangle more than requested by the native LOD.
uniform float4 bus_ant_lod_patch;
HS_CONSTANT_DATA_OUTPUT PatchConstantsHS( 
    InputPatch<p_bumped, 3> ip,
    uint PatchID : SV_PrimitiveID )
{	
    HS_CONSTANT_DATA_OUTPUT Output;

	#if defined(ANT_R2_HUD)
    Output.Edges[0]=Output.Edges[1]=Output.Edges[2]=Output.Inside=2.0f;
#elif defined(ANT_R2_WALL)
    float3 a=ip[0].sss_extra.xyz,b=ip[1].sss_extra.xyz,c=ip[2].sss_extra.xyz;
    float3 nearBox=max(max(min(a,min(b,c)),-max(a,max(b,c))),0.0f);
    // Keep every original edge intact, even when adjacent patches choose different factors.
    // The D3D11 triangle tessellator uses the inside factor for interior vertices.
    Output.Edges[0]=Output.Edges[1]=Output.Edges[2]=1.0f;
    // Only interior vertices move. Leave shared edges at one for
    // neighbours with different LODs, even at high displacement strength.
    // Use surface area for the static subdivision rate. No camera-driven
    // rate transitions within the active band. Edges remain undisplaced.
    float3 twiceArea=cross(b-a,c-a);
    float area2=dot(twiceArea,twiceArea);
    float inside=area2>64.0f ? 16.0f : (area2>2.25f ? 8.0f : (area2>0.04f ? 4.0f : 2.0f));
    if (ant_tess_scale()>1.0f) inside=min(32.0f,2.0f*inside);
    Output.Inside=dot(nearBox,nearBox)<64.0f ? inside : 1.0f;
#else
    ComputeTessFactor(Output.Edges, Output.Inside);
    if (bus_ant_lod_patch.x<=0)
    {
        Output.Inside=min(Output.Inside,4.0f);
        [unroll] for (int j=0;j<3;j++) Output.Edges[j]=min(Output.Edges[j],4.0f);
    }
#endif
    if (bus_ant_lod_patch.x>0)
    {
        float cap=clamp(bus_ant_lod_patch.x,1.0f,8.0f);
        Output.Inside=min(Output.Inside,cap);
        [unroll] for (int i=0;i<3;i++) Output.Edges[i]=min(Output.Edges[i],cap);
    }
	
if (ant_tess_scale()<=0.0f)
    {
        Output.Edges[0]=Output.Edges[1]=Output.Edges[2]=Output.Inside=1.0f;
    }
#ifdef TESS_PN
	float3 N[3] =
	{
		normalize(float3(ip[0].M1.z, ip[0].M2.z, ip[0].M3.z)),
		normalize(float3(ip[1].M1.z, ip[1].M2.z, ip[1].M3.z)),
		normalize(float3(ip[2].M1.z, ip[2].M2.z, ip[2].M3.z))
	};
	
	float3 P[3] = 
	{
		ip[0].position.xyz,
		ip[1].position.xyz,
		ip[2].position.xyz
	};
	
	ComputePNPatch(P, N, Output.patch);
	
//Discard back facing patches
#	ifndef TESS_HM
	bool doDiscard = (N[0].z>0.1) && (N[1].z>0.1) && (N[2].z>0.1) 
			&& (Output.patch.f3N110.z>0.1) && (Output.patch.f3N011.z>0.1) && (Output.patch.f3N101.z>0.1)
			&& (P[0].z>5) && (P[1].z>5) && (P[2].z>5);
			
	if (doDiscard)
		Output.Edges[0]= Output.Edges[1]=Output.Edges[2]=Output.Inside=-1;
#	endif
	
#endif

//	Data for interpolation in screen space
//	float w0 = mul(m_P, float4(ip[2].position.xyz, 1)).w;
//	float w1 = mul(m_P, float4(ip[1].position.xyz, 1)).w;
//	float w2 = mul(m_P, float4(ip[0].position.xyz, 1)).w;
	
//	Output.www = float3(w0, w1, w2);
	
    return Output;
}

[domain("tri")]
[partitioning("pow2")]
[outputtopology("triangle_ccw")]
[outputcontrolpoints(3)]
[patchconstantfunc("PatchConstantsHS")]
p_bumped main( InputPatch<p_bumped, 3> ip, 
                           uint i : SV_OutputControlPointID,
                           uint PatchID : SV_PrimitiveID )
{
    p_bumped ouput;

	ouput.tcdh	= ip[i].tcdh;
	ouput.position	= ip[i].position;
	ouput.M1		= ip[i].M1;
	ouput.M2		= ip[i].M2;
	ouput.M3		= ip[i].M3;

	ouput.vel_curr = ip[i].vel_curr;
	ouput.vel_prev = ip[i].vel_prev;

#ifdef USE_TDETAIL
	ouput.tcdbump	= ip[i].tcdbump;
#endif
#ifdef USE_LM_HEMI
	ouput.lmh		= ip[i].lmh;
#endif
	
#ifdef ANT_R2_HUD
    ouput.RDrops=ip[i].RDrops;
#endif
#ifdef ANT_R2_WALL
    ouput.sss_extra=ip[i].sss_extra;
#endif
    return ouput;
}


