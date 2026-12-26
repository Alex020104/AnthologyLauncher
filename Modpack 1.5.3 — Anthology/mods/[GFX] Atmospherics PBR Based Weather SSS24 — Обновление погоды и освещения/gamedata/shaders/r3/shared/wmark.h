#ifndef  WMARK_H
#define  WMARK_H
#include "common.h"

#define	NORMAL_SHIFT	0.007
#define	MIN_SHIFT		0.004
#define	MAX_SHIFT		0.04
#define RANGE			100.0

uniform float3		eye_direction;

float4 	wmark_shift 	(float3 pos, float3 norm)
{
	float3	P 	= 	pos;
	float3 	N 	= 	norm;
	float3	sd 	= 	eye_position-P;
	float 	d 	= 	length(sd);
	float 	w 	= 	min(d/RANGE,1.0);
	float 	s 	= 	lerp(MIN_SHIFT,MAX_SHIFT,w);
		P	+=	N.xyz*NORMAL_SHIFT;
		P	+=	(sd / max(d, 1e-4f)) * s;
	return	float4	(P,1.0);
}
#endif