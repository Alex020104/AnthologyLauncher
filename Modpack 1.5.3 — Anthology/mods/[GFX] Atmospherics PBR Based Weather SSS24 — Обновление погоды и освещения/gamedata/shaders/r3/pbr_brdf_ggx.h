float D_GGX(float NdotH, float a2)
{
    float denominator = (NdotH * a2 - NdotH) * NdotH + 1.0;
    return a2 / (PI * denominator * denominator);
}

float Lambda_Smith(float NdotX, float a)
{
    float a2 = a * a;
    float NdotX_2 = NdotX * NdotX;
    return (-1.0 + sqrt(a2 * (1.0 - NdotX_2) / NdotX_2 + 1.0)) * 0.5;
}

float G2_Smith_Correlated(float NdotL, float NdotV, float a)
{
	float lambdaV = Lambda_Smith(NdotV, a);
	float lambdaL = Lambda_Smith(NdotL, a);

	return 1.0 / (1.0 + lambdaV + lambdaL);
}

float3 Lit_GGX(float NdotL, float NdotH, float NdotV, float VdotH, float3 F0, float rough)
{
    float a  = rough * rough;
    float a2 = a * a;

    // Normal distribution function
    float D = D_GGX(NdotH, a2);
    float3 F = F_Shlick(F0, f90_rough_kill(rough).xxx, VdotH);
    float vL = NdotL * sqrt(a2 + (1.0f - a2) * NdotV * NdotV);
    float vV = NdotV * sqrt(a2 + (1.0f - a2) * NdotL * NdotL);
    return D * F * (0.5f / max(vL + vV, 1e-5f));
}

//UE4 mobile approx
float2 EnvBRDFApprox(float Roughness, float NoV )
{
	const float4 c0 = { -1, -0.0275, -0.572, 0.022 };
	const float4 c1 = { 1, 0.0425, 1.04, -0.04 };
	float4 r = Roughness * c0 + c1;
	float a004 = min(r.x * r.x, exp2(-9.28 * NoV ) ) * r.x + r.y;
	float2 AB = float2(-1.04, 1.04 ) * a004 + r.zw;
	return AB;
}

float2 GGXEnvironmentBRDFScaleBias(float NdotV, float roughness)
{
    roughness = clamp(roughness, 0.04f, 1.0f);
    float s = 1.0f - sqrt(clamp(NdotV, 0.01f, 1.0f));
    float x = roughness * 2.0833333f - 1.0833333f;
    float y = s * 2.2222222f - 1.0f;

    float a0 = +0.7714967f + y * (-0.1303145f + y * (+0.1175363f + y * (+0.1707389f + y * (-0.0059346f + y * (-0.0823521f + y * (-0.0275449f))))));
    float a1 = -0.1017911f + y * (+0.8218423f + y * (+0.3409377f + y * (-0.7929262f + y * (-0.6214074f + y * (+0.3039700f + y * (+0.3243436f))))));
    float a2 = -0.0661303f + y * (-0.1855882f + y * (-1.0197851f + y * (+0.0051057f + y * (+0.8151856f + y * (+0.1556887f + y * (-0.1648074f))))));
    float a3 = -0.0911871f + y * (-0.6318139f + y * (+0.1867595f + y * (+1.6955851f + y * (+0.9114657f + y * (-0.8687610f + y * (-0.7703566f))))));
    float a4 = -0.0138498f + y * (+0.1991863f + y * (+0.6690449f + y * (-0.1977267f + y * (-0.7103951f + y * (-0.0282888f + y * (+0.1988767f))))));
    float a5 = +0.0512065f + y * (+0.2628645f + y * (-0.1890943f + y * (-0.9217278f + y * (-0.4649941f + y * (+0.5201142f + y * (+0.4648027f))))));
    float a = a0 + x * (a1 + x * (a2 + x * (a3 + x * (a4 + x * (a5)))));

    float b0 = +0.0601221f + y * (+0.1296397f + y * (+0.0328778f + y * (-0.0624573f + y * (-0.0023774f + y * (+0.0197059f + y * (-0.0038225f))))));
    float b1 = -0.1220767f + y * (-0.3255001f + y * (-0.1050846f + y * (+0.2962889f + y * (+0.1376753f + y * (-0.1349120f + y * (-0.0744444f))))));
    float b2 = +0.0912660f + y * (+0.4548595f + y * (+0.4129676f + y * (-0.5333545f + y * (-0.6571733f + y * (+0.2569553f + y * (+0.3322275f))))));
    float b3 = +0.0202662f + y * (-0.1691531f + y * (-0.4371679f + y * (+0.0882574f + y * (+0.5473305f + y * (-0.0031146f + y * (-0.2155316f))))));
    float b4 = -0.0680322f + y * (-0.2878133f + y * (-0.1121227f + y * (+0.6357154f + y * (+0.4951043f + y * (-0.3753722f + y * (-0.3431728f))))));
    float b5 = +0.0266820f + y * (+0.2199186f + y * (+0.2283982f + y * (-0.4230025f + y * (-0.5285218f + y * (+0.2349899f + y * (+0.3063004f))))));
    float b = b0 + x * (b1 + x * (b2 + x * (b3 + x * (b4 + x * (b5)))));

    float2 ab = saturate(float2(a, b));
    return ab / max(ab.x + ab.y, 1.0f);
}

//LVutner ambient BRDF
float2 integrate_brdf(float roughness, float NV)
{
    //Schlick's approximation
    float F_partial = pow(1.0 - NV, 5.0);

    //GGX
    const float4 c0 = float4(-1.0, -0.0275, -0.26, 0.0109);
    const float4 c1 = float4(1.0, 0.0455, 1.0417, -0.0417);

    float4 r = roughness * c0 + c1;
    float a004 = min(0.9 - 0.75 * roughness, F_partial) * r.x + r.y;
    float2 AB = float2(-1.0417, 1.0417) * a004 + r.zw;

    //Output (Scale, Bias, Burley)
    return float2(AB.x, AB.y);
}
