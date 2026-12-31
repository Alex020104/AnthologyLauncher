#ifndef SLOAD_H
#define SLOAD_H

// This file intentionally uses the stock SLOAD_H include guard.  Season
// wrapper shaders include it before the active deffer shader, so only flora
// receives the color transform while all other materials keep their shader.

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

// These are separate seasonal DDS resources, matching the SoC Update design.
// Missing season maps are bound to the stock base texture by the engine.
Texture2D s_base_green;
Texture2D s_base_autumn;
Texture2D s_base_dead;
Texture2D s_snow_tree;

uniform float4 anthology_flora_style;

#define ANTHOLOGY_SUMMER_COLOR_MOD_X float3(0.3f, 0.6075f, 0.25f)
#define ANTHOLOGY_SUMMER_COLOR_MOD_Y float3(0.3f, 0.6075f, 0.35f)
#define ANTHOLOGY_SUMMER_COLOR_MOD_Z float3(0.35f, 0.2275f, 0.25f)
#define ANTHOLOGY_AUTUMN_COLOR_MOD_X float3(0.25f, 0.4075f, 0.15f)
#define ANTHOLOGY_AUTUMN_COLOR_MOD_Y float3(0.5f, 0.2075f, 0.15f)
#define ANTHOLOGY_AUTUMN_COLOR_MOD_Z float3(0.3f, 0.2075f, 0.15f)
#define ANTHOLOGY_WINTER_COLOR_MOD float3(1.14f, 1.145f, 1.16f)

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
float4 tbase( float2 tc )
{
    float4 flora;
    const float style = anthology_flora_style.x;

    // Default mode uses the original material without a seasonal map or tint.
    if (style >= 5.5f)
        return s_base.Sample(smp_base, tc);

    if (style < 1.5f)
    {
        flora = s_base_green.Sample(smp_base, tc);
        float3 modified =
            flora.xxx * ANTHOLOGY_SUMMER_COLOR_MOD_X +
            flora.yyy * ANTHOLOGY_SUMMER_COLOR_MOD_Y +
            flora.zzz * ANTHOLOGY_SUMMER_COLOR_MOD_Z * 5.0f;
        flora.xyz = lerp(flora.xyz, modified, 0.35f);
    }
    else if (style < 2.5f)
    {
        flora = s_base_autumn.Sample(smp_base, tc);
        float3 modified =
            flora.xxx * ANTHOLOGY_AUTUMN_COLOR_MOD_X +
            flora.yyy * ANTHOLOGY_AUTUMN_COLOR_MOD_Y +
            flora.zzz * ANTHOLOGY_AUTUMN_COLOR_MOD_Z * 5.0f;
        flora.xyz = lerp(flora.xyz, modified, 0.5f);
    }
    // Dead Autumn and Late Autumn share the authored dead foliage exactly.
    // Only mode 4 applies the winter tint and snow mask; mode 5 deliberately
    // keeps trees, bushes and level detail grass unmodified.
    else if (style < 3.5f || style >= 4.5f)
    {
        flora = s_base_dead.Sample(smp_base, tc);
    }
    else
    {
        const float3 snow = s_snow_tree.Sample(smp_base, tc).xyz;
        flora = s_base_dead.Sample(smp_base, tc);
        const float3 modified =
            flora.xxx * ANTHOLOGY_WINTER_COLOR_MOD +
            flora.xxx * ANTHOLOGY_WINTER_COLOR_MOD +
            flora.xxx * ANTHOLOGY_WINTER_COLOR_MOD;
        flora.xyz = lerp(flora.xyz, modified, 0.5f);
        flora.xyz = lerp(flora.xyz, modified * 1.5f, snow.x);
    }

    return flora;
}
#undef Sample


#if defined(ALLOW_STEEPPARALLAX) && defined(USE_STEEPPARALLAX)

static const float fParallaxStartFade = 8.0f;
static const float fParallaxStopFade = 12.0f;

void UpdateTC( inout p_bumped I)
{
	if (I.position.z < fParallaxStopFade)
	{
		const float maxSamples = 25;
		const float minSamples = 5;
		const float fParallaxOffset = -0.013;

		float3	 eye = mul (float3x3(I.M1.x, I.M2.x, I.M3.x,
									 I.M1.y, I.M2.y, I.M3.y,
									 I.M1.z, I.M2.z, I.M3.z), -I.position.xyz);

		eye = normalize(eye);
		
		//	Calculate number of steps
		float nNumSteps = lerp( maxSamples, minSamples, eye.z );

		float	fStepSize			= 1.0 / nNumSteps;
		float2	vDelta				= eye.xy * fParallaxOffset*1.2;
		float2	vTexOffsetPerStep	= fStepSize * vDelta;

		//	Prepare start data for cycle
		float2	vTexCurrentOffset	= I.tcdh;
		float	fCurrHeight			= 0.0;
		float	fCurrentBound		= 1.0;

		for( int i=0; i<nNumSteps; ++i )
		{
			if (fCurrHeight < fCurrentBound)
			{	
				vTexCurrentOffset += vTexOffsetPerStep;		
				fCurrHeight = s_bumpX.SampleLevel( smp_base, vTexCurrentOffset.xy, 0 ).a; 
				fCurrentBound -= fStepSize;
			}
		}

/*
		[unroll(25)]	//	Doesn't work with [loop]
		for( ;fCurrHeight < fCurrentBound; fCurrentBound -= fStepSize )
		{
			vTexCurrentOffset += vTexOffsetPerStep;		
			fCurrHeight = s_bumpX.SampleLevel( smp_base, vTexCurrentOffset.xy, 0 ).a; 
		}
*/
		//	Reconstruct previouse step's data
		vTexCurrentOffset -= vTexOffsetPerStep;
		float fPrevHeight = s_bumpX.Sample( smp_base, float3(vTexCurrentOffset.xy,0) ).a;

		//	Smooth tc position between current and previouse step
		float	fDelta2 = ((fCurrentBound + fStepSize) - fPrevHeight);
		float	fDelta1 = (fCurrentBound - fCurrHeight);
		float	fParallaxAmount = (fCurrentBound * fDelta2 - (fCurrentBound + fStepSize) * fDelta1 ) / ( fDelta2 - fDelta1 );
		float	fParallaxFade 	= smoothstep(fParallaxStopFade, fParallaxStartFade, I.position.z);
		float2	vParallaxOffset = vDelta * ((1- fParallaxAmount )*fParallaxFade);
		float2	vTexCoord = I.tcdh + vParallaxOffset;
	
		//	Output the result
		I.tcdh = vTexCoord;

#if defined(USE_TDETAIL) && defined(USE_STEEPPARALLAX)
		I.tcdbump = vTexCoord * dt_params;
#endif
	}

}

#elif	defined(USE_PARALLAX) || defined(USE_STEEPPARALLAX)

void UpdateTC( inout p_bumped I)
{
	float3	 eye = mul (float3x3(I.M1.x, I.M2.x, I.M3.x,
								 I.M1.y, I.M2.y, I.M3.y,
								 I.M1.z, I.M2.z, I.M3.z), -I.position.xyz);
								 
	float	height	= s_bumpX.Sample( smp_base, I.tcdh).w;	//
			//height  /= 2;
			//height  *= 0.8;
			height	= height*(parallax.x) + (parallax.y);	//
	float2	new_tc  = I.tcdh + height * normalize(eye);	//

	//	Output the result
	I.tcdh.xy	= new_tc;
}

#else	//	USE_PARALLAX

void UpdateTC( inout p_bumped I)
{
	;
}

#endif	//	USE_PARALLAX

surface_bumped sload_i( p_bumped I)
{
	surface_bumped	S;
   
	UpdateTC(I);	//	All kinds of parallax are applied here.

	float4 	Nu	= s_bump.Sample( smp_base, I.tcdh );		// IN:	normal.gloss
	float4 	NuE	= s_bumpX.Sample( smp_base, I.tcdh);	// IN:	normal_error.height

	S.base		= tbase(I.tcdh);				//	IN:  rgb.a
	S.normal	= Nu.wzy + (NuE.xyz - 1.0h);	//	(Nu.wzyx - .5h) + (E-.5)
	S.gloss		= Nu.x*Nu.x;					//	S.gloss = Nu.x*Nu.x;
	S.height	= NuE.w;
	//S.height	= 0;

#ifdef        USE_TDETAIL
#ifdef        USE_TDETAIL_BUMP
	float4 NDetail		= s_detailBump.Sample( smp_base, I.tcdbump);
	float4 NDetailX		= s_detailBumpX.Sample( smp_base, I.tcdbump);
	S.gloss				= S.gloss * NDetail.x * 2;
	//S.normal			+= NDetail.wzy-.5;
	S.normal			+= NDetail.wzy + NDetailX.xyz - 1.0h; //	(Nu.wzyx - .5h) + (E-.5)

	float4 detail		= s_detail.Sample( smp_base, I.tcdbump);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;

//	S.base.rgb			= float3(1,0,0);
#else        //	USE_TDETAIL_BUMP
	float4 detail		= s_detail.Sample( smp_base, I.tcdbump);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;
	S.gloss				= S.gloss * detail.w * 2;

#endif        //	USE_TDETAIL_BUMP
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

	UpdateTC(I);	//	All kinds of parallax are applied here.

	float4 	Nu	= s_bump.Sample( smp_base, I.tcdh );		// IN:	normal.gloss
	float4 	NuE	= s_bumpX.Sample( smp_base, I.tcdh);	// IN:	normal_error.height

	S.base		= tbase(I.tcdh);				//	IN:  rgb.a
	S.normal	= Nu.wzyx + (NuE.xyz - 1.0h);	//	(Nu.wzyx - .5h) + (E-.5)
	S.gloss		= Nu.x*Nu.x;					//	S.gloss = Nu.x*Nu.x;
	S.height	= NuE.w;
	//S.height	= 0;

#ifdef        USE_TDETAIL
#ifdef        USE_TDETAIL_BUMP
#ifdef MSAA_ALPHATEST_DX10_1
#if ( (!defined(ALLOW_STEEPPARALLAX) ) && defined(USE_STEEPPARALLAX) )
   I.tcdbump.xy += pixeloffset.x * ddx(I.tcdbump.xy) + pixeloffset.y * ddy(I.tcdbump.xy);
#endif
#endif

	float4 NDetail		= s_detailBump.Sample( smp_base, I.tcdbump);
	float4 NDetailX		= s_detailBumpX.Sample( smp_base, I.tcdbump);
	S.gloss				= S.gloss * NDetail.x * 2;
	//S.normal			+= NDetail.wzy-.5;
	S.normal			+= NDetail.wzy + NDetailX.xyz - 1.0h; //	(Nu.wzyx - .5h) + (E-.5)

	float4 detail		= s_detail.Sample( smp_base, I.tcdbump);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;

//	S.base.rgb			= float3(1,0,0);
#else        //	USE_TDETAIL_BUMP
#ifdef MSAA_ALPHATEST_DX10_1
   I.tcdbump.xy += pixeloffset.x * ddx(I.tcdbump.xy) + pixeloffset.y * ddy(I.tcdbump.xy);
#endif
	float4 detail		= s_detail.Sample( smp_base, I.tcdbump);
	S.base.rgb			= S.base.rgb * detail.rgb * 2;
	S.gloss				= S.gloss * detail.w * 2;
#endif        //	USE_TDETAIL_BUMP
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
