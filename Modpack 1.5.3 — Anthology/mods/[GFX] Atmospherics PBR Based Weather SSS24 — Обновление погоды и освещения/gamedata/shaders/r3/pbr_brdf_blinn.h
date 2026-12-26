//BLOPS 2 blinn phong PBR
//credit to Treyarch

float RoughToGlossExp(float rough)
{
	return (2 / pow(rough, 4.0)) - 2; //roughness is UE4 (sqrt true roughness)
}

float CalcGlossmap(float rough)
{
	//return saturate(1-rough);
	//return log2(max(0.001,RoughToGlossExp(rough)))/13; //UE4 to BLOPS rough=82192^g
	return log2(max(0.001,RoughToGlossExp(rough)+1))/13; //corrected to prevent neg values
}

float D_Blinn(float a, float nDotH)
{
	return pow(nDotH, a) * ((a+2)/(8)); //BLOPS2
}

float G_Smith(float rough, float nDotl, float nDotv)
{
	float k = rough * 0.797884560802865; //remapping for blinn
	float A = nDotl * (1 - k) + k;
	float B = nDotv * (1 - k) + k;

	return 1 / (A*B);
}

float G_SmithBLOPS1(float p, float nDotl, float nDotv)
{
	float k = 2 / sqrt(0.78539816339744830961566084581988 * p + 1.5707963267948966192313216916398); //remapping for BLOPS1
	float A = nDotl * (1 - k) + k;
	float B = nDotv * (1 - k) + k;

	return 1 / (A*B);
}

float G_SmithBLOPS2(float p, float nDotl, float nDotv)
{
	float k = 2 / sqrt(PI * (p + 2)); //remapping for BLOPS2
	float A = nDotl * (1 - k) + k;
	float B = nDotv * (1 - k) + k;

	return 1 / (A*B);
}

float3 Lit_Blinn(float nDotL, float nDotH, float nDotV, float vDotH, float3 f0, float rough)
{
	float p = RoughToGlossExp(rough);

	float d = D_Blinn(p, nDotH);

	//float v = G_Smith(rough, nDotL, nDotV) ;
	//float v = G_SmithBLOPS1(p, nDotL, nDotV);
	float v = G_SmithBLOPS2(p, nDotL, nDotV);

	float3 f90Atten = saturate(50*f0); //UE4 specular shadowing
	float3 f = F_Shlick(f0, f90Atten, vDotH);

	//float denom = 4.0 * nDotL * nDotV;

	return max(0.0, d * f * v);
}

float3 EnvBlops2(float3 f0, float rough, float NoV )
{
	float g = CalcGlossmap(rough);
	float3 f90Atten = saturate(50*f0); //UE4 specular shadowing

	float4 t = float4(1/0.96, 0.475, (0.0275-0.25*0.04)/0.96, 0.25);
	t *= float4(g, g, g, g);
	t += float4(0, 0, (0.015-0.75*0.04)/0.96, 0.75);

	float a0 = t.x * min(t.y, exp2(-9.28*NoV)) + t.z;
	float a1 = t.w;

	return saturate(f90Atten * a0 + f0 * (a1 - a0));
}
