#ifndef ANT_RELIEF_CONTROLS
#define ANT_RELIEF_CONTROLS
uniform float4 bus_ant_relief_controls;
float ant_pom_scale() { return bus_ant_relief_controls.w>0.5f ? clamp(bus_ant_relief_controls.x,0.0f,2.0f) : 1.0f; }
float ant_tess_scale() { return bus_ant_relief_controls.w>0.5f ? clamp(bus_ant_relief_controls.y,0.0f,2.0f) : 1.0f; }
#endif
#ifndef TESS_H_INCLUDED
#define TESS_H_INCLUDED

// Output patch constant data.
struct PNPatch
{
    // Geometry cubic control points (excluding corners)
	float3 f3B210	: POSITION3;
	float3 f3B120	: POSITION4;
	float3 f3B021	: POSITION5;
	float3 f3B012	: POSITION6;
	float3 f3B102	: POSITION7;
	float3 f3B201	: POSITION8;
	float3 f3B111	: CENTER;
		
	// Normal quadratic control points (excluding corners)
	float3 f3N110	: NORMAL3;  	
	float3 f3N011	: NORMAL4;
	float3 f3N101	: NORMAL5;
};

struct HS_CONSTANT_DATA_OUTPUT
{
    float	Edges[3]	: SV_TessFactor;
    float	Inside		: SV_InsideTessFactor;
	//float3	www			: DUBBIES;
#ifdef TESS_PN	
	PNPatch	patch;
#endif
};

float triLOD;

void ComputeTessFactor(out float Edges[3] : SV_TessFactor, out float Inside : SV_InsideTessFactor)
{
	//float factor = clamp(triLOD, 1, 1);//factor = (Output.N.z>0)?-1:10;//max(factor*10, 1);
	
    Edges[0] = Edges[1] = Edges[2] = clamp(triLOD,1.0f,8.0f);//factor;
    Inside = clamp(triLOD,1.0f,8.0f);//factor;
}

float3 ant_edge_normal(float3 n)
{
    return n * rsqrt(max(dot(n,n),1e-12f));
}
void ComputePNPatch(float3 P[3], float3 N[3], out PNPatch patch)
{
    // Compute the cubic geometry control points
    // Edge control points
    patch.f3B210 = (2.0f*P[0].xyz + P[1].xyz - dot(P[1].xyz-P[0].xyz, N[0])*N[0]) / 3.0f;
    patch.f3B120 = (2.0f*P[1].xyz + P[0].xyz - dot(P[0].xyz-P[1].xyz, N[1])*N[1]) / 3.0f;
    patch.f3B021 = (2.0f*P[1].xyz + P[2].xyz - dot(P[2].xyz-P[1].xyz, N[1])*N[1]) / 3.0f;
    patch.f3B012 = (2.0f*P[2].xyz + P[1].xyz - dot(P[1].xyz-P[2].xyz, N[2])*N[2]) / 3.0f;
    patch.f3B102 = (2.0f*P[2].xyz + P[0].xyz - dot(P[0].xyz-P[2].xyz, N[2])*N[2]) / 3.0f;
    patch.f3B201 = (2.0f*P[0].xyz + P[2].xyz - dot(P[2].xyz-P[0].xyz, N[0])*N[0]) / 3.0f;
    
	// Center control point
    float3 f3E = ( patch.f3B210 + patch.f3B120 + patch.f3B021 + patch.f3B012 + patch.f3B102 + patch.f3B201 ) / 6.0f;
    float3 f3V = ( P[0].xyz + P[1].xyz + P[2].xyz ) / 3.0f;
    patch.f3B111 = f3E + ( ( f3E - f3V ) / 2.0f );
    
    // Compute the quadratic normal control points, and rotate into world space
    float fV12 = 2.0f * dot( P[1].xyz - P[0].xyz, N[0] + N[1] ) / max(1e-12f, dot( P[1].xyz - P[0].xyz, P[1].xyz - P[0].xyz ));
    patch.f3N110 = ant_edge_normal( N[0] + N[1] - fV12 * ( P[1].xyz - P[0].xyz ));
    float fV23 = 2.0f * dot( P[2].xyz - P[1].xyz, N[1] + N[2] ) / max(1e-12f, dot( P[2].xyz - P[1].xyz, P[2].xyz - P[1].xyz ));
    patch.f3N011 = ant_edge_normal( N[1] + N[2] - fV23 * ( P[2].xyz - P[1].xyz ));
    float fV31 = 2.0f * dot( P[0].xyz - P[2].xyz, N[2] + N[0] ) / max(1e-12f, dot( P[0].xyz - P[2].xyz, P[0].xyz - P[2].xyz ));
    patch.f3N101 = ant_edge_normal( N[2] + N[0] - fV31 * ( P[0].xyz - P[2].xyz ));	
}

void ComputePatchVertex(float3 P[3], float3 N[3], float3 uvw, in PNPatch patch, out float3 Pos, out float3 Norm)
{
	float u = uvw.y;
	float v = uvw.x;
	float w = uvw.z;

	Pos =	P[0] * w * w * w +
			P[1] * u * u * u +
			P[2] * v * v * v +
			patch.f3B210 * 3.0f * w * w * u +
			patch.f3B120 * 3.0f * w * u * u +
			patch.f3B201 * 3.0f * w * w * v +
			patch.f3B021 * 3.0f * u * u * v +
			patch.f3B102 * 3.0f * w * v * v +
			patch.f3B012 * 3.0f * u * v * v +
			patch.f3B111 * 6.0f * w * u * v;
		

	// Compute normal from quadratic control points and barycentric coords
	Norm =	N[0] * w * w +
			N[1] * u * u +
			N[2] * v * v +
			2.0f * patch.f3N110 * w * u +
			2.0f * patch.f3N011 * u * v +
			2.0f * patch.f3N101 * w * v;
    // Quadratic Bernstein weights sum to one on the edges as well.
    // With pow2=2 the only new vertices are the edge midpoints.
    if (dot(Norm,Norm)<1e-8f) Norm=N[0]*w+N[1]*u+N[2]*v;
    Norm*=rsqrt(max(dot(Norm,Norm),1e-8f));
    // The main and shadow passes both call this function. Preserve the
    // original surface at zero and the authored PN patch at 100 percent.
    float3 linearPos=P[0]*w+P[1]*u+P[2]*v;
    float3 linearN=ant_edge_normal(N[0]*w+N[1]*u+N[2]*v);
    Pos=lerp(linearPos,Pos,ant_tess_scale());
    Norm=ant_edge_normal(lerp(linearN,Norm,saturate(ant_tess_scale())));
}

sampler 	smp_bump_ds;		//	Use D3DTADDRESS_WRAP,	D3DTEXF_ANISOTROPIC, 	D3DTEXF_LINEAR,	D3DTEXF_ANISOTROPIC
Texture2D 	s_tbump;             	//
Texture2D 	s_tbumpX;                //
Texture2D 	s_tdetailBumpX;          //	Error for bump detail

void ComputeDisplacedVertex(inout float3 P, float3 N, float2 tc, float2 tcd, float3 bary, float cameraDist)
{
#ifdef TESS_HM
#ifdef ANT_R2_WALL
    float edge=min(bary.x,min(bary.y,bary.z));
    [branch] if (edge<=0.001f || cameraDist>=8.0f) return;
    uint tw,th;
#ifdef ANT_TESS_SHADOW
    s_bumpX.GetDimensions(tw,th);
#else
    s_tbumpX.GetDimensions(tw,th);
#endif
    if (min(tw,th)<=8u) return;
#endif
	#ifdef ANT_TESS_SHADOW
    float height = s_bumpX.SampleLevel(smp_bump_ds,tc,0).w;
# ifdef USE_TDETAIL_BUMP
    height += (s_detailBumpX.SampleLevel(smp_bump_ds,tcd,0).w-0.5f)*0.2f;
# endif
#else
    float height = s_tbumpX.SampleLevel(smp_bump_ds,tc,0).w;
# ifdef USE_TDETAIL_BUMP
    height += (s_tdetailBumpX.SampleLevel(smp_bump_ds,tcd,0).w-0.5f)*0.2f;
# endif
#endif
#ifdef ANT_R2_WALL
    float fade=smoothstep(0.0f,0.15f,edge)*(1.0f-smoothstep(4.0f,8.0f,cameraDist));
    float move=clamp((saturate(height)-0.5f)*0.052f,-0.016f,0.016f);
    P += N * (move*fade*ant_tess_scale());
#else
    P += N * clamp(height,0.0f,1.0f) * (0.07f*ant_tess_scale());
#endif
#endif
}

#endif