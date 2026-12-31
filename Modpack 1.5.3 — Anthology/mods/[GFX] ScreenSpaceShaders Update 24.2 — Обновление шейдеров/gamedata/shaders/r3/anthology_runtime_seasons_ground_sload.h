#ifndef SLOAD_H
#define SLOAD_H

// This file intentionally uses the stock SLOAD_H include guard.  Season
// ground wrappers include it before the active deffer shader, so only matched
// detail/grnd materials receive the runtime Dead Autumn texture selection.

#include "common.h"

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
#endif	//	MSAA_ALPHATEST_DX10_1

//////////////////////////////////////////////////////////////////////////////////////////
// Bumped surface loader                //
//////////////////////////////////////////////////////////////////////////////////////////
struct	surface_bumped
{
	float4	base;
	float3	normal;
	float	gloss;
	float	height;

};

// Ground materials use separate Dead Autumn and Winter diffuse resources.
// Winter keeps the stock support maps because XRay bump/detail channels must
// match the original material; foreign support maps can make roads black.
Texture2D s_base_dead;
Texture2D s_bump_dead;
Texture2D s_bumpX_dead;
Texture2D s_detail_dead;
Texture2D s_detailBump_dead;
Texture2D s_detailBumpX_dead;
Texture2D s_base_winter;
Texture2D s_bump_winter;
Texture2D s_bumpX_winter;
Texture2D s_detail_winter;
Texture2D s_detailBump_winter;
Texture2D s_detailBumpX_winter;

uniform float4 anthology_flora_style;
#ifndef ANTHOLOGY_WINTER_OBJECTS
#define ANTHOLOGY_SNOW_SINGLE_GROUND
#include "anthology_snow_ground.h"
#endif

bool anthology_ground_dead_enabled()
{
#ifdef ANTHOLOGY_WINTER_OBJECTS
    return false;
#else
    return anthology_flora_style.x >= 2.5f && anthology_flora_style.x < 3.5f;
#endif
}

bool anthology_ground_winter_enabled()
{
#ifdef ANTHOLOGY_WINTER_OBJECTS
    // Architecture and props switch only in Winter, not Late Autumn.
    return anthology_flora_style.x >= 3.5f && anthology_flora_style.x < 4.5f;
#else
    return anthology_flora_style.x >= 3.5f && anthology_flora_style.x < 5.5f;
#endif
}

float4 tbase( float2 tc )
{
    if (anthology_ground_winter_enabled())
        return s_base_winter.Sample(smp_base, tc);
#ifdef ANTHOLOGY_WINTER_OBJECTS
    return s_base.Sample(smp_base, tc);
#else
    return anthology_ground_dead_enabled() ?
        s_base_dead.Sample(smp_base, tc) : s_base.Sample(smp_base, tc);
#endif
}

float4 anthology_ground_bump(float2 tc)
{
    // Seasonal diffuse maps may come from a different material pack. Keep the
    // compiled map's own normal/gloss texture so its channel layout remains
    // valid and does not create dark Dead Autumn patches.
    return s_bump.Sample(smp_base, tc);
}

float4 anthology_ground_bump_x(float2 tc)
{
    return s_bumpX.Sample(smp_base, tc);
}

float4 anthology_ground_bump_x_level(float2 tc, float lod)
{
    return s_bumpX.SampleLevel(smp_base, tc, lod);
}

float4 anthology_ground_detail(float2 tc)
{
#ifdef ANTHOLOGY_WINTER_OBJECTS
    return s_detail.Sample(smp_base, tc);
#else
    if (anthology_ground_winter_enabled())
        return s_detail.Sample(smp_base, tc);
    return anthology_ground_dead_enabled() ?
        s_detail_dead.Sample(smp_base, tc) : s_detail.Sample(smp_base, tc);
#endif
}

float4 anthology_ground_detail_bump(float2 tc)
{
    return s_detailBump.Sample(smp_base, tc);
}

float4 anthology_ground_detail_bump_x(float2 tc)
{
    return s_detailBumpX.Sample(smp_base, tc);
}

float4 tbase(float2 tc,float2 gx,float2 gy)
{
    if (anthology_ground_winter_enabled())
        return s_base_winter.SampleGrad(smp_base,tc,gx,gy);
#ifdef ANTHOLOGY_WINTER_OBJECTS
    return s_base.SampleGrad(smp_base,tc,gx,gy);
#else
    return anthology_ground_dead_enabled() ?
        s_base_dead.SampleGrad(smp_base,tc,gx,gy) : s_base.SampleGrad(smp_base,tc,gx,gy);
#endif
}

float4 anthology_ground_bump(float2 tc,float2 gx,float2 gy)
{
    // Seasonal diffuse maps may come from a different material pack. Keep the
    // compiled map's own normal/gloss texture so its channel layout remains
    // valid and does not create dark Dead Autumn patches.
    return s_bump.SampleGrad(smp_base,tc,gx,gy);
}

float4 anthology_ground_bump_x(float2 tc,float2 gx,float2 gy)
{
    return s_bumpX.SampleGrad(smp_base,tc,gx,gy);
}

float4 anthology_ground_detail(float2 tc,float2 gx,float2 gy)
{
#ifdef ANTHOLOGY_WINTER_OBJECTS
    return s_detail.SampleGrad(smp_base,tc,gx,gy);
#else
    if (anthology_ground_winter_enabled())
        return s_detail.SampleGrad(smp_base,tc,gx,gy);
    return anthology_ground_dead_enabled() ?
        s_detail_dead.SampleGrad(smp_base,tc,gx,gy) : s_detail.SampleGrad(smp_base,tc,gx,gy);
#endif
}

float4 anthology_ground_detail_bump(float2 tc,float2 gx,float2 gy)
{
    return s_detailBump.SampleGrad(smp_base,tc,gx,gy);
}

float4 anthology_ground_detail_bump_x(float2 tc,float2 gx,float2 gy)
{
    return s_detailBumpX.SampleGrad(smp_base,tc,gx,gy);
}

#if defined(ANT_R2_WALL) && !defined(USE_STEEPPARALLAX)
#define USE_STEEPPARALLAX
#endif
#if defined(USE_PARALLAX) || defined(USE_STEEPPARALLAX)
uniform float4 ssfx_pom;
#define ANT_GROUND
#include "ant69_relief.h"
#undef ANT_GROUND
#endif
float UpdateTC(inout p_bumped I, out float hit)
{
#if defined(USE_PARALLAX) || defined(USE_STEEPPARALLAX)
    float relief;
    ant_world_uv(I,hit,relief);
    return relief;
#else
    hit=0.0f;
    return 0.0f;
#endif
}

surface_bumped sload_i( p_bumped I)
{
	surface_bumped	S;
   
	float2 gx=ddx(I.tcdh.xy),gy=ddy(I.tcdh.xy);
#ifdef USE_TDETAIL
    float2 dxDetail=ddx(I.tcdbump.xy),dyDetail=ddy(I.tcdbump.xy);
#endif
    float2 baseUV=I.tcdh.xy;
    float hit;
    float antWeight=UpdateTC(I,hit);	//	All kinds of parallax are applied here.

	float4 	Nu	= anthology_ground_bump(I.tcdh.xy,gx,gy);		// IN:	normal.gloss
	float4 	NuE	= anthology_ground_bump_x(I.tcdh.xy,gx,gy);	// IN:	normal_error.height

	S.base		= tbase(I.tcdh.xy,gx,gy);				//	IN:  rgb.a
	S.normal	= Nu.wzy + (NuE.xyz - 1.0h);	//	(Nu.wzyx - .5h) + (E-.5)
	S.gloss		= Nu.x*Nu.x;					//	S.gloss = Nu.x*Nu.x;
	S.height	= NuE.w;
	//S.height	= 0;

#ifdef        USE_TDETAIL
#ifdef        USE_TDETAIL_BUMP
	float4 NDetail		= anthology_ground_detail_bump(I.tcdbump.xy,dxDetail,dyDetail);
	float4 NDetailX		= anthology_ground_detail_bump_x(I.tcdbump.xy,dxDetail,dyDetail);
	S.gloss				= S.gloss * NDetail.x * 2;
	//S.normal			+= NDetail.wzy-.5;
	S.normal			+= NDetail.wzy + NDetailX.xyz - 1.0h; //	(Nu.wzyx - .5h) + (E-.5)

	float4 detail		= anthology_ground_detail(I.tcdbump.xy,dxDetail,dyDetail);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;

//	S.base.rgb			= float3(1,0,0);
#else        //	USE_TDETAIL_BUMP
	float4 detail		= anthology_ground_detail(I.tcdbump.xy,dxDetail,dyDetail);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;
	S.gloss				= S.gloss * detail.w * 2;

#endif        //	USE_TDETAIL_BUMP
#endif

	#if defined(USE_PARALLAX) || defined(USE_STEEPPARALLAX)
    S.base.rgb*=lerp(1.0f,saturate((S.height+0.15f)*2.0f),ssfx_pom.w*antWeight);
    ant_read_surface(S.base.rgb,I,baseUV,gx,gy,hit,antWeight);
    S.height=0.0f; // Already accounted for in the material, never bias scene depth.
#endif
    return S;
}

surface_bumped sload_i( p_bumped I, float2 pixeloffset )
{
	surface_bumped	S;
   
   // apply offset
#ifdef	MSAA_ALPHATEST_DX10_1
   I.tcdh.xy += pixeloffset.x * ddx(I.tcdh.xy) + pixeloffset.y * ddy(I.tcdh.xy);
#endif

	float2 gx=ddx(I.tcdh.xy),gy=ddy(I.tcdh.xy);
#ifdef USE_TDETAIL
    float2 dxDetail=ddx(I.tcdbump.xy),dyDetail=ddy(I.tcdbump.xy);
#endif
    float2 baseUV=I.tcdh.xy;
    float hit;
    float antWeight=UpdateTC(I,hit);	//	All kinds of parallax are applied here.

	float4 	Nu	= anthology_ground_bump(I.tcdh.xy,gx,gy);		// IN:	normal.gloss
	float4 	NuE	= anthology_ground_bump_x(I.tcdh.xy,gx,gy);	// IN:	normal_error.height

	S.base		= tbase(I.tcdh.xy,gx,gy);				//	IN:  rgb.a
	S.normal	= Nu.wzyx + (NuE.xyz - 1.0h);	//	(Nu.wzyx - .5h) + (E-.5)
	S.gloss		= Nu.x*Nu.x;					//	S.gloss = Nu.x*Nu.x;
	S.height	= NuE.w;
	//S.height	= 0;

#ifdef        USE_TDETAIL
#ifdef        USE_TDETAIL_BUMP
#ifdef MSAA_ALPHATEST_DX10_1
#if ( (!defined(ALLOW_STEEPPARALLAX) ) && defined(USE_STEEPPARALLAX) )
   I.tcdbump.xy += pixeloffset.x * dxDetail + pixeloffset.y * dyDetail;
#endif
#endif

	float4 NDetail		= anthology_ground_detail_bump(I.tcdbump.xy,dxDetail,dyDetail);
	float4 NDetailX		= anthology_ground_detail_bump_x(I.tcdbump.xy,dxDetail,dyDetail);
	S.gloss				= S.gloss * NDetail.x * 2;
	//S.normal			+= NDetail.wzy-.5;
	S.normal			+= NDetail.wzy + NDetailX.xyz - 1.0h; //	(Nu.wzyx - .5h) + (E-.5)

	float4 detail		= anthology_ground_detail(I.tcdbump.xy,dxDetail,dyDetail);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;

//	S.base.rgb			= float3(1,0,0);
#else        //	USE_TDETAIL_BUMP
#ifdef MSAA_ALPHATEST_DX10_1
   I.tcdbump.xy += pixeloffset.x * dxDetail + pixeloffset.y * dyDetail;
#endif
	float4 detail		= anthology_ground_detail(I.tcdbump.xy,dxDetail,dyDetail);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;
	S.gloss				= S.gloss * detail.w * 2;
#endif        //	USE_TDETAIL_BUMP
#endif

	#if defined(USE_PARALLAX) || defined(USE_STEEPPARALLAX)
    S.base.rgb*=lerp(1.0f,saturate((S.height+0.15f)*2.0f),ssfx_pom.w*antWeight);
    ant_read_surface(S.base.rgb,I,baseUV,gx,gy,hit,antWeight);
    S.height=0.0f; // Already accounted for in the material, never bias scene depth.
#endif
    return S;
}

surface_bumped sload ( p_bumped I)
{
      surface_bumped      S   = sload_i	(I);
	//	S.normal.z			*=	0.5;		//. make bump twice as contrast (fake, remove me if possible)
      return              S;
}

surface_bumped sload ( p_bumped I, float2 pixeloffset )
{
      surface_bumped      S   = sload_i	(I, pixeloffset );
	//	S.normal.z			*=	0.5;		//. make bump twice as contrast (fake, remove me if possible)
      return              S;
}

#endif
