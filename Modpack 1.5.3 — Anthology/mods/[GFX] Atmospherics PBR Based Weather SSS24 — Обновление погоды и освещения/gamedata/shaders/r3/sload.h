#ifndef SLOAD_H
#define SLOAD_H

#include "common.h"
#include "check_screenspace.h"
#include "atmos_shared.h"

uniform float4 ssfx_pom; // Samples, Range, Height, AO

#ifdef	MSAA_ALPHATEST_DX10_1
	#if MSAA_SAMPLES == 2
		static const float2 MSAAOffsets[2] = { float2(4,4), float2(-4,-4) };
	#endif
	#if MSAA_SAMPLES == 4
		static const float2 MSAAOffsets[4] = { float2(-2,-6), float2(6,-2), float2(-6,2), float2(2,6) };
	#endif
	#if MSAA_SAMPLES == 8
		static const float2 MSAAOffsets[8] = { float2(1,-3), float2(-1,3), float2(5,1), float2(-3,-5), 
											float2(-5,5), float2(-7,-1), float2(3,7), float2(7,-7) };
	#endif
#endif

// Bumped surface loader
struct	surface_bumped
{
	float4	base;
	float3	normal;
	float	gloss;
	float	height;
	float	ao;
	float	metal;
	float	sss;
	float	thick;
	float	cloth;
};

float3 NormalBlend(float3 A, float3 B)
{
	return normalize(float3(A.rg + B.rg, A.b * B.b));
}

float3 NormalBlend_Reoriented(float3 A, float3 B)
{
	float3 t = A.xyz + float3(0.0, 0.0, 1.0);
	float3 u = B.xyz * float3(-1.0, -1.0, 1.0);
	return (t / t.z) * dot(t, u) - u;
}

#ifdef ANT24_FLORA_SLOAD
#include "dlss_contract.h"
// Scope the correction to the seasonal foliage sampler only.
float ant_leaf_bias(float2 tc)
{
    uint w,h;
    s_base.GetDimensions(w,h);
    float2 texels = tc*float2(w,h);
    // Use the short axis so grazing leaves don't lose their silhouette.
    float2 u=ddx(texels),v=ddy(texels);
    float area=abs(u.x*v.y-u.y*v.x);
    float span=area*rsqrt(max(1e-6f,max(dot(u,u),dot(v,v))));
    float farLeaf=smoothstep(1.0f,5.0f,span);
    return dlss_params.x>0.5f ? lerp(0.25f,1.10f,farLeaf) : lerp(0.35f,0.82f,farLeaf);
}
#define Sample(samplerState,coord) SampleBias(samplerState,coord,ant_leaf_bias(coord))
#include "anthology_flora_color146.h"
#undef Sample
#endif
float4 tbase( float2 tc )
{
	
#ifdef ANT24_FLORA_SLOAD
    return anthology_flora_color(tc);
#else
    return s_base.Sample( smp_base, tc);
#endif
}

bool sload_pbr()
{
#ifdef ATMOS_FORCE_PBR
	return true;
#else
	float t = xmaterial * 4.0f - 0.5f;
	return ((t > 4.25f) && (t < 5.75f)) || ((xmaterial > 4.25f) && (xmaterial < 5.75f));
#endif
}

bool sload_skin()
{
	float t = xmaterial * 4.0f - 0.5f;
	return sload_pbr() && (((t > 4.75f) && (t < 5.75f)) || ((xmaterial > 4.75f) && (xmaterial < 5.75f)));
}

float sload_height_lod( float2 tc, float2 dx, float2 dy )
{
	if (sload_pbr())
		return s_bump.SampleGrad( smp_base, tc, dx, dy ).b;
	return s_bumpX.SampleGrad( smp_base, tc, dx, dy ).a;
}

#if defined(ANT_R2_WALL) && !defined(USE_STEEPPARALLAX)
#define USE_STEEPPARALLAX
#endif
#if (defined(USE_PARALLAX) || defined(USE_STEEPPARALLAX)) && !defined(ANT24_FLORA_SLOAD) && !defined(ANT_HUD_SURFACE)
#define ANT_WORLD_PARALLAX
#include "ant69_relief.h"
#endif

surface_bumped sload_i( p_bumped I )
{
	surface_bumped	S;

	float H = 0;
    float relief = 0;
    float2 origUV=I.tcdh.xy;
    float2 uvDx=ddx(I.tcdh.xy),uvDy=ddy(I.tcdh.xy);
#ifdef USE_TDETAIL
    float2 detailDx=ddx(I.tcdbump.xy), detailDy=ddy(I.tcdbump.xy);
#endif
#ifdef ANT_WORLD_PARALLAX
    if (!sload_skin()) ant_world_uv(I,H,relief);
#endif
#ifdef ANT_WORLD_PARALLAX
    float4 Nu=s_bump.SampleGrad(smp_base,I.tcdh.xy,uvDx,uvDy);
    S.base=s_base.SampleGrad(smp_base,I.tcdh.xy,uvDx,uvDy);
#else
    float4 Nu = s_bump.Sample(smp_base,I.tcdh);
    S.base = tbase(I.tcdh);
#endif
	S.normal	= unpack_normal( Nu.wzy );
	S.height	= H;
	S.ao		= 1.0f;
	S.metal		= 0.0f;
	S.sss		= 1.0f;
	S.thick		= 1.0f;
	S.cloth		= 1.0f;

	float2 pbr_dx = uvDx;
	float2 pbr_dy = uvDy;

#ifdef SSFX_ENHANCED_SHADERS
	S.gloss		= Nu.x; // ES Style
#else
	S.gloss		= Nu.x * Nu.x; // Vanilla Style
#endif

#ifdef ANT_WORLD_PARALLAX
    S.base.rgb *= lerp(1.0f, saturate((S.height + 0.15f) * 2.0f), ssfx_pom.w*relief);
    ant_read_surface(S.base.rgb,I,origUV,uvDx,uvDy,S.height,relief);
    // The displaced surface already owns depth and motion. Height modulates
    // shading only. Do not shift the G-buffer a second time along the normal.
    S.height=0.0f;
#endif

#ifdef USE_TDETAIL
	#ifdef USE_TDETAIL_BUMP

		[branch]
		if (!sload_pbr())
		{
			float4 NDetail		= s_detailBump.SampleGrad(smp_base, I.tcdbump, detailDx, detailDy);
			float4 NDetailX		= s_detailBumpX.SampleGrad(smp_base, I.tcdbump, detailDx, detailDy);

			float3 DetailNormal = unpack_normal(NDetail.wzy) + unpack_normal(NDetailX.xyz);
			S.normal			= NormalBlend (S.normal, DetailNormal);
			S.gloss				= S.gloss * NDetail.x * 2;
		}

		float4 detail		= s_detail.SampleGrad(smp_base, I.tcdbump, detailDx, detailDy);
		S.base.rgb			= S.base.rgb * detail.rgb * 2;

	#else

		float4 detail		= s_detail.SampleGrad(smp_base, I.tcdbump, detailDx, detailDy);
		S.base.rgb			= S.base.rgb * detail.rgb * 2;
		S.gloss				= S.gloss * detail.w * 2;

	#endif
#endif

	[branch]
	if (sload_pbr())
	{
		float4 NuX = s_bumpX.SampleGrad( smp_base, I.tcdh, pbr_dx, pbr_dy );
		float2 nxy = Nu.xy * 2.0f - 1.0f;
		S.normal	= float3(nxy, sqrt(saturate(1.0f - dot(nxy, nxy))));
		S.ao		= NuX.r;
		S.gloss		= 1.0f - NuX.g;
		S.metal		= NuX.b;
		S.sss		= NuX.a;
		S.cloth		= Nu.a;
#if !defined(USE_PARALLAX) && !defined(USE_STEEPPARALLAX)
		S.thick		= Nu.b;
#else
		S.thick		= sload_skin() ? Nu.b : 1.0f;
#endif
	}

	return S;
}

surface_bumped sload_aref( p_bumped I, float aref )
{
	float2 tc_dx = ddx(I.tcdh);
	float2 tc_dy = ddy(I.tcdh);
#ifdef USE_TDETAIL
	float2 td_dx = ddx(I.tcdbump);
	float2 td_dy = ddy(I.tcdbump);
#endif
	surface_bumped S;
	
#ifdef ANT24_FLORA_SLOAD
    S.base = anthology_flora_color(I.tcdh);
#else
    S.base = s_base.SampleGrad( smp_base, I.tcdh, tc_dx, tc_dy );
#endif
	clip( S.base.w - aref );

	float4 Nu = s_bump.SampleGrad( smp_base, I.tcdh, tc_dx, tc_dy );
	S.normal = unpack_normal( Nu.wzy );
	S.height = 0.0f;
	S.ao     = 1.0f;
	S.metal  = 0.0f;
	S.sss    = 1.0f;
	S.thick  = 1.0f;
	S.cloth  = 1.0f;
#ifdef SSFX_ENHANCED_SHADERS
	S.gloss  = Nu.x;
#else
	S.gloss  = Nu.x * Nu.x;
#endif
#ifdef USE_TDETAIL
	#ifdef USE_TDETAIL_BUMP
	[branch]
	if (!sload_pbr())
	{
		float4 NDetail  = s_detailBump.SampleGrad( smp_base, I.tcdbump, td_dx, td_dy );
		float4 NDetailX = s_detailBumpX.SampleGrad( smp_base, I.tcdbump, td_dx, td_dy );
		float3 DetailNormal = unpack_normal(NDetail.wzy) + unpack_normal(NDetailX.xyz);
		S.normal = NormalBlend(S.normal, DetailNormal);
		S.gloss  = S.gloss * NDetail.x * 2;
	}
	float4 detail = s_detail.SampleGrad( smp_base, I.tcdbump, td_dx, td_dy );
	S.base.rgb = S.base.rgb * detail.rgb * 2;
	#else
	float4 detail = s_detail.SampleGrad( smp_base, I.tcdbump, td_dx, td_dy );
	S.base.rgb = S.base.rgb * detail.rgb * 2;
	S.gloss    = S.gloss * detail.w * 2;
	#endif
#endif
	[branch]
	if (sload_pbr())
	{
		float4 NuX = s_bumpX.SampleGrad( smp_base, I.tcdh, tc_dx, tc_dy );
		float2 nxy = Nu.xy * 2.0f - 1.0f;
		S.normal = float3(nxy, sqrt(saturate(1.0f - dot(nxy, nxy))));
		S.ao     = NuX.r;
		S.gloss  = 1.0f - NuX.g;
		S.metal  = NuX.b;
		S.sss    = NuX.a;
		S.cloth  = Nu.a;
		S.thick  = Nu.b;
	}
	return S;
}

surface_bumped sload ( p_bumped I )
{
	return sload_i(I);
}

surface_bumped sload ( p_bumped I, float2 pixeloffset )
{
	
// Apply MSAA offset
#ifdef	MSAA_ALPHATEST_DX10_1
	I.tcdh.xy += pixeloffset.x * ddx(I.tcdh.xy) + pixeloffset.y * ddy(I.tcdh.xy);
	#ifdef USE_TDETAIL
		I.tcdbump.xy += pixeloffset.x * ddx(I.tcdbump.xy) + pixeloffset.y * ddy(I.tcdbump.xy);
	#endif
#endif

	return sload_i(I);
}

#endif
