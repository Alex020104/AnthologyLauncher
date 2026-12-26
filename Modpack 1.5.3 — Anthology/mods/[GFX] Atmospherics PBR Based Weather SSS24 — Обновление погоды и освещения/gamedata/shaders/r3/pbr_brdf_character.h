#include "atmos_shared.h"
#include "atmos_pbr_code.h"

#include "pbr_settings.h"
#include "atmos_features.h"
#define PI 3.14159265359

uniform float4 ssfx_lightsetup_1; // Spec intensity

#define MTL_MIN      0.086022
#define MTL_RANGE    1.032258

#define OREN_ROUGH_LO 0.95f
#define OREN_ROUGH_HI 0.5f
#define BLIN_ROUGH_LO 0.8f
#define BLIN_ROUGH_HI 0.225f
#define PHONG_ROUGH_LO 0.675f
#define PHONG_ROUGH_HI 0.2f
#define METAL_ROUGH_LO 0.725f
#define METAL_ROUGH_HI 0.18f

#define OREN_F0 0.02f
#define BLIN_F0 0.04f
#define PHONG_F0 0.04f

#define LIGHT_SOURCE_HALF_ANGLE 0.00465f

#define SPECAA_STRENGTH       0.32f
#define SPECAA_STRENGTH_FLORA 0.5f
#define SPECAA_STRENGTH_WATER 0.13f
#define SPECAA_MAX            0.18f
static float g_specaa_flora = 0.0f;
static float g_specaa_grass_k = -1.0f;
static float g_specaa_water = 0.0f;

float SpecAA_Variance(float3 N)
{
    float3 dnx = ddx(N);
    float3 dny = ddy(N);
    return dot(dnx, dnx) + dot(dny, dny);
}

float specaa_widen(float rough, float variance)
{
    float a = rough * rough;
    float k = (g_specaa_grass_k >= 0.0f) ? g_specaa_grass_k : (g_specaa_flora > 0.5f) ? SPECAA_STRENGTH_FLORA : lerp(SPECAA_STRENGTH, SPECAA_STRENGTH_WATER, g_specaa_water);
    return sqrt(sqrt(a * a + min(k * variance, SPECAA_MAX)));
}

#ifdef SPECAA_EXTERNAL_VARIANCE
static float g_specAA_var = 0.0f;
#endif

static float g_f90_kill_pow_d = -1.0f;
static float g_f90_kill_pow_a = -1.0f;

float f90_kill_at(float rough, float p)
{
	return pow(max(saturate(1.0f - rough), 1e-6f), p);
}

float f90_rough_kill(float rough)
{
	return f90_kill_at(rough, (g_f90_kill_pow_d < 0.0f) ? F90_ROUGH_KILL_POW : g_f90_kill_pow_d);
}

float f90_rough_kill_amb(float rough)
{
	return f90_kill_at(rough, (g_f90_kill_pow_a < 0.0f) ? F90_ROUGH_KILL_POW : g_f90_kill_pow_a);
}

float3 apply_metal_f0(float3 f0_metal, float gain)
{
	const float3 F0_LUMA = float3(0.2126f, 0.7152f, 0.0722f);

	float lum = max(dot(f0_metal, F0_LUMA), 1e-4f);

	float3 dev   = (f0_metal - lum) / lum;
	dev          = clamp(dev, -METAL_F0_CHROMA_MAX, METAL_F0_CHROMA_MAX);
	float3 tamed = lum * (1.0f + dev);

	float lum2   = max(dot(tamed, F0_LUMA), 1e-4f);
	float target = min(lum2 * gain, METAL_F0_LUMA_MAX);
	tamed *= target / lum2;

	float mx = max(tamed.r, max(tamed.g, tamed.b));
	tamed /= max(mx, 1.0f);

	return max(0.0f, tamed);
}

float mtl_t(float material_ID)
{
	return (material_ID - MTL_MIN) / MTL_RANGE * 4.0;
}

static float g_char_last_gm   = 0.0f;
static float g_char_last_lum  = 1.0f;
static float g_char_dual_gm   = -1.0f;
static float g_char_dual_lum  = 1.0f;

float mtl_id_from_t(float t)
{
	return MTL_MIN + t * 0.25f * MTL_RANGE;
}

bool world_slot_dual(float material_ID, out float idA, out float idB, out float w)
{
	float t  = mtl_t(material_ID);
	int seg  = clamp((int)t, 0, 3);
	w   = saturate(t - (float)seg);
	idA = mtl_id_from_t((float)seg);
	idB = mtl_id_from_t((seg == 3) ? 0.0f : (float)(seg + 1));
	return (w > 0.01f) && (w < 0.99f);
}

float2 region_rough_range(int r)
{
	if (r == 0) return float2(OREN_ROUGH_LO,  OREN_ROUGH_HI);
	if (r == 1) return float2(BLIN_ROUGH_LO,  BLIN_ROUGH_HI);
	if (r == 2) return float2(PHONG_ROUGH_LO, PHONG_ROUGH_HI);
	           return float2(METAL_ROUGH_LO, METAL_ROUGH_HI);
}

float region_f0(int r)
{
	if (r == 0) return OREN_F0;
	if (r == 1) return BLIN_F0;
	           return PHONG_F0;
}

float region_rough_floor(int r)
{
	if (r == 0) return 0.475f;
	if (r == 1) return 0.25f;
	if (r == 2) return 0.225f;
	           return 0.205f;
}

float region_wet_rough_min(int r)
{
	if (r == 0) return 0.40f;
	if (r == 1) return 0.30f;
	if (r == 2) return 0.25f;
	            return 0.20f;
}

float region_wet_gloss_limit(int r, float gloss)
{
	float2 range = region_rough_range(r);
	float  dry   = max(lerp(range.x, range.y, gloss), region_rough_floor(r));
	float  rmin  = region_wet_rough_min(r);
	return (dry > rmin) ? min((range.x - rmin) / max(range.x - range.y, 1e-4f), 1.0f) : 2.0f;
}

float char_wet_gloss_limit(float material_ID, float gloss)
{
	float t  = mtl_t(material_ID);
	int   rA = clamp((int)t, 0, 3);
	int   rB = (rA + 1) & 3;
	float w  = saturate(t - (float)rA);
	float gA = (w < 0.99f) ? region_wet_gloss_limit(rA, gloss) : 2.0f;
	float gB = (w > 0.01f) ? region_wet_gloss_limit(rB, gloss) : 2.0f;
	float g  = min(gA, gB);
	return (g > 1.5f) ? 0.0f : g;
}

void calc_char_params(float4 alb_gloss, float material_ID,
                      out float rough, out float f0_base, out float metalness,
                      out float rough_floor)
{
	float t     = mtl_t(material_ID);
	float gloss = saturate(alb_gloss.a);

	int   rA    = clamp((int)t, 0, 3);
	int   rB    = (rA + 1) & 3;
	float blend = t - (float)rA;

	float s_metal = min(dot(alb_gloss.rgb, LUMINANCE_VECTOR) * METAL_F0_GAIN, METAL_F0_LUMA_MAX);
	float sA      = (rA == 3) ? s_metal : region_f0(rA);
	float sB      = (rB == 3) ? s_metal : region_f0(rB);
	float rblend  = blend * sB / max((1.0f - blend) * sA + blend * sB, 1e-5f);

	float2 rangeA  = region_rough_range(rA);
	float2 rangeB  = region_rough_range(rB);
	float rough_lo = lerp(rangeA.x, rangeB.x, rblend);
	float rough_hi = lerp(rangeA.y, rangeB.y, rblend);

	rough_floor = lerp(region_rough_floor(rA), region_rough_floor(rB), rblend);
	rough       = clamp(lerp(rough_lo, rough_hi, gloss), 0.004, 1.0);
	float ww_rmin   = lerp(region_wet_rough_min(rA), region_wet_rough_min(rB), rblend);
	float wet_keep  = min(max(rough, rough_floor), ww_rmin);

	float wet_gloss = saturate(rain_params.y) * smoothstep(0.315f, 0.6f, gloss);
	rough_floor = max(lerp(rough_floor, min(rough_floor, ww_rmin), wet_gloss), wet_keep);
	rough       = lerp(rough, min(rough, ww_rmin), wet_gloss);
	rough       = clamp(rough, max(rough_floor, 0.004f), 1.0f);

	f0_base = lerp(region_f0(rA), region_f0(rB), blend);

	float oren_ramp = saturate(4.0 - t);
	metalness = saturate(min(t - 2.0, 4.0 - t));

	float slot_raw    = (material_ID / 1.333333f) * 31.0f;
	float region_gate = (slot_raw >= (METAL_REGION_SLOT - 0.5f)) ? 1.0f : 0.0f;

	float stable_pseudo_id = 1.200 + (t - 2.0) * 0.0645;
	float mg_in = gloss_curve_split(alb_gloss.a, 2.2f, 0.40f);

	float metalsgloss = pow(max(1e-6, saturate(mg_in)), METALGLOSS_POW) * stable_pseudo_id * METALGLOSS_SCALE;
	metalsgloss = saturate((metalsgloss - METALGLOSS_THRESHOLD) / max(METALNESS_SOFTNESS, 1e-4));
	metalsgloss *= region_gate;
	metalsgloss *= (t > 3.0) ? oren_ramp : 1.0;

	float lum      = dot(alb_gloss.rgb, LUMINANCE_VECTOR);
	float lum_gate = saturate((lum - ALB_METAL_LO) / max(ALB_METAL_HI - ALB_METAL_LO, 1e-5));
	float lum_fac  = lerp(1.0, lum_gate, region_gate);

	g_char_last_gm  = metalsgloss;
	g_char_last_lum = lum_fac;
	if (g_char_dual_gm >= 0.0f)
	{
		metalsgloss = g_char_dual_gm;
		lum_fac     = g_char_dual_lum;
	}
	metalness = max(metalness, metalsgloss) * lum_fac;
}

float calc_metalness(float4 alb_gloss, float material_ID)
{
	float rough, f0_base, metalness, rough_floor;
	calc_char_params(alb_gloss, material_ID, rough, f0_base, metalness, rough_floor);
	return metalness;
}

float3 Soft_Light (float3 base, float3 blend)
{
	return (blend <= 0.5) ? base - (1-2*blend)*base*(1-base) : base + (2*blend-1)*(sqrt(base)-base);
}

float3 calc_albedo_boost(float3 albedo, float metalness, float boost_base, float metal_scale)
{
	float  boost = boost_base * lerp(1.0f, metal_scale, saturate(metalness));
	float3 blend = lerp(0.5, 1-dot(albedo, LUMINANCE_VECTOR), boost);
	return Soft_Light(albedo, blend);
}

float3 calc_albedo_boost(float3 albedo, float metalness)
{
	return calc_albedo_boost(albedo, metalness, ALBEDO_BOOST, METAL_ALBEDO_BOOST_SCALE);
}

struct MatParams
{
	float3 albedo;
	float3 specular;
	float  rough;
	float  metalness;
};

bool atmos_world_pbr(float material_ID)
{
	return abs(material_ID / 1.333333f * 31.0f - 29.0f) < 0.25f;
}

MatParams calc_char_all(float4 alb_gloss, float material_ID)
{
	MatParams P;
	g_f90_kill_pow_d = 0.0f;
	g_f90_kill_pow_a = 0.0f;

	if (atmos_world_pbr(material_ID))
	{
		float  metal = atmos_pbr_metal(alb_gloss);
		float3 base  = SRGBToLinear(saturate(alb_gloss.rgb));
		P.albedo    = saturate(base);
		P.specular  = saturate(lerp(0.04f.xxx, base, metal));
		P.rough     = clamp(1.0f - saturate(alb_gloss.a), 0.03f, 1.0f);
		P.metalness = metal;
		return P;
	}

	float rough, f0_base, metalness, rough_floor;
	calc_char_params(alb_gloss, material_ID, rough, f0_base, metalness, rough_floor);

	float3 albedo_boosted = calc_albedo_boost(alb_gloss.rgb, metalness);
	float3 albedo_lin = SRGBToLinear(max(0.0f, albedo_boosted));
	P.albedo = saturate(albedo_lin);

	P.specular = f0_base.xxx;
	[branch]
	if (metalness > 0.0f)
		P.specular = saturate(lerp(P.specular, apply_metal_f0(albedo_lin, METAL_F0_GAIN), metalness));

	P.rough     = clamp(rough, max(rough_floor, 0.004), 1.0);
	P.metalness = metalness;

	float glass = smoothstep(0.95f, 1.0f, alb_gloss.a);
	P.rough     = lerp(P.rough, 0.03f, glass);
	P.specular  = lerp(P.specular, 0.04f.xxx, glass);
	P.metalness = lerp(P.metalness, 0.0f, glass);

	return P;
}

float F_Shlick(float f0, float f90, float vDotH)
{
	float t  = 1.0 - vDotH;
	float t2 = t * t;
	return lerp(f0, f90, t2 * t2 * t);
}

float3 F_Shlick(float3 f0, float3 f90, float vDotH)
{
	float t  = 1.0 - vDotH;
	float t2 = t * t;
	return lerp(f0, f90, t2 * t2 * t);
}

float3 getSpecularDominantDir(float3 N, float3 R, float roughness)
{
	float smoothness = saturate(1 - roughness);
	float lerpFactor = smoothness * (sqrt(smoothness) + roughness);
	return lerp(N, R, lerpFactor);
}

#include "pbr_brdf_blinn.h"
#include "pbr_brdf_ggx.h"

float diffuse_ss_lobe(float nDotL, float nDotV, float tDotLV, float a, float4 ka, float4 kb)
{
    float p  = nDotL * nDotV;
    float s  = nDotL + nDotV;
    float x  = (1.0f + ka.x) * p + ka.y * tDotLV + ka.z * s + kb.y + kb.w * tDotLV * s;
    float e  = ka.w + kb.x * s + kb.z * tDotLV;
    float i  = 0.5f * (x + sqrt(x * x + e * e));
    float a2 = a * a;
    float d  = nDotL * sqrt(a2 + (1.0f - a2) * nDotV * nDotV) + nDotV * sqrt(a2 + (1.0f - a2) * nDotL * nDotL);
    return 0.6366198f * i / max(d, 1e-6f);
}

float Lit_Diffuse_SS(float nDotL, float nDotV, float tDotLV, float rough)
{
    float  a  = rough * rough;
    float4 ka = a * ((float4(-0.35247f, -1.03888f, 0.65281f, 0.16433f) * a + float4(0.74562f, 0.77175f, -0.95769f, 0.32531f)) * a + float4(-0.39844f, -0.01827f, 0.15057f, 0.10115f));
    float4 kb = a * ((float4(-0.15630f, -0.50211f, -0.02936f, 0.52199f) * a + float4(-0.27364f, -0.10222f, 0.61895f, -0.20738f)) * a + float4(0.80698f, -0.08461f, 0.07521f, 0.12541f));
    return diffuse_ss_lobe(nDotL, nDotV, tDotLV, a, ka, kb);
}

float Lit_Diffuse_SS_Coat(float nDotL, float nDotV, float tDotLV, float rough)
{
    float  a  = rough * rough;
    float4 ka = a * ((float4(0.00546f, -0.84207f, 0.62534f, 0.26846f) * a + float4(0.27392f, 0.54259f, -0.88291f, 0.27811f)) * a + float4(-0.07810f, 0.26840f, -0.02271f, 0.00164f));
    float4 kb = a * ((float4(-0.22513f, -0.60778f, -0.24940f, 0.32224f) * a + float4(-0.26699f, -0.04029f, 1.01666f, 0.06064f)) * a + float4(0.90495f, 0.00981f, -0.10872f, -0.01095f));
    return diffuse_ss_lobe(nDotL, nDotV, tDotLV, a, ka, kb);
}

float diffuse_ms_avg(float rough)
{
    return (rough * rough * rough) * (((1.40624f * rough - 3.32809f) * rough + 1.75980f) * rough + 0.58932f);
}

float2 diffuse_ms_shape(float2 nDotX, float rough)
{
    float2 x  = sqrt(saturate(nDotX));
    float  b1 = ((26.3162f * rough - 58.1674f) * rough + 40.1479f) * rough - 7.7338f;
    float  b2 = ((16.5808f * rough - 69.0498f) * rough + 84.9232f) * rough - 31.1530f;
    float  b3 = ((-94.2770f * rough + 263.0966f) * rough - 242.0126f) * rough + 70.3714f;
    float  b4 = ((59.4916f * rough - 156.8105f) * rough + 135.4957f) * rough - 36.8916f;
    return (((b4 * x + b3) * x + b2) * x + b1) * x + (1.0f - (0.8f * b1 + 0.6666667f * b2 + 0.5714286f * b3 + 0.5f * b4));
}

float diffuse_ms_escape(float rough)
{
    return 1.0f - rough * ((-0.4111f * rough + 0.8307f) * rough + 0.1151f);
}

float diffuse_ms_escape_coat(float rough)
{
    return saturate(1.0f - rough * ((-0.2320f * rough + 0.7998f) * rough - 0.2061f));
}

float3 diffuse_ms_lobe(float nDotL, float nDotV, float tDotLV, float rough, float3 albedo, float p, float c, float q)
{
    float2 s = diffuse_ms_shape(float2(nDotL, nDotV), rough);
    float3 k = albedo * (1.0f - p);
    return (diffuse_ms_avg(rough) * s.x * s.y / PI) * (albedo * p) * (1.0f / max(1.0f - k, 1e-4f) - (c * tDotLV) / (1.0f + q * k));
}

float3 Lit_Diffuse_MS(float nDotL, float nDotV, float tDotLV, float rough, float3 albedo)
{
    return diffuse_ms_lobe(nDotL, nDotV, tDotLV, rough, albedo, diffuse_ms_escape(rough), max(0.942f * rough - 0.198f, 0.0f), 0.483f);
}

float3 Lit_Diffuse_MS_Coat(float nDotL, float nDotV, float tDotLV, float rough, float3 albedo)
{
    return diffuse_ms_lobe(nDotL, nDotV, tDotLV, rough, albedo, diffuse_ms_escape_coat(rough), max(0.892f * rough - 0.313f, 0.0f), 0.491f);
}

float3 diffuse_ms_amb(float nDotV, float rough, float3 albedo, float p)
{
    return (diffuse_ms_avg(rough) * diffuse_ms_shape(nDotV.xx, rough).x) * (albedo * p / max(1.0f - albedo * (1.0f - p), 1e-4f));
}

float3 Amb_Diffuse_MS(float nDotV, float rough, float3 albedo)
{
    return diffuse_ms_amb(nDotV, rough, albedo, diffuse_ms_escape(rough));
}

float3 Amb_Diffuse_MS_Coat(float nDotV, float rough, float3 albedo)
{
    return diffuse_ms_amb(nDotV, rough, albedo, diffuse_ms_escape_coat(rough));
}

float Amb_Diffuse_Uncoated(float rough, float nDotV)
{
    return 1.0f - diffuse_ms_avg(rough) * diffuse_ms_shape(nDotV.xx, rough).x;
}

float4 _ls()
{
    float4 ls = ssfx_lightsetup_1;
    if (abs(ls.x) + abs(ls.y) < 1e-5) { ls.x = 1.0; ls.y = 1.0; }
    return float4(ls.x, saturate(ls.y), 0, 0);
}

float3 _ls_spec_tint(float4 ls)
{
    float3 light_linear = SRGBToLinear(Ldynamic_color.rgb);
    float3 lnorm = light_linear / max(1e-3f, max(light_linear.r, max(light_linear.g, light_linear.b)));
    float3 lnorm_preserved = lnorm / max(1e-3f, dot(lnorm, LUMINANCE_VECTOR));
    return max(ls.x, 0.0f) * lerp(1.0f, lnorm_preserved, ls.y);
}

float3 coat_transmission(float3 f0, float NdotX, float rough)
{
    float2 ab = GGXEnvironmentBRDFScaleBias(NdotX, rough);
    return saturate(1.0f - (f0 * ab.x + ab.y));
}

float ggx_env_avg_a(float r) { return (((1.49568f * r - 2.69141f) * r + 0.68759f) * r - 0.03294f) * r + 0.95022f; }
float ggx_env_avg_b(float r) { return (((-0.23873f * r + 0.58655f) * r - 0.44049f) * r + 0.04872f) * r + 0.04623f; }

float coat_diffuse_boost(float f0, float rough)
{
    float r   = clamp(rough, 0.04f, 1.0f);
    float avg = saturate(1.0f - (clamp(f0, 0.005f, 0.2f) * ggx_env_avg_a(r) + ggx_env_avg_b(r)));
    return 1.0f / max(avg, 0.5f);
}

static float g_spec_fade = 1.0f;
static float g_spec_scale = 1.0f;

float3 Lit_BRDF_Ex(float rough_in, float3 albedo, float3 f0, float3 V, float3 N, float3 L, float metalness, out float3 spec_out)
{
#ifdef SPECAA_EXTERNAL_VARIANCE
    float rough = specaa_widen(rough_in, g_specAA_var);
#else
    float rough = specaa_widen(rough_in, SpecAA_Variance(N));
#endif

    float3 H      = normalize(V + L);
    float nDotL   = saturate(dot(N, L));
    float nDotH   = saturate(dot(N, H));
    float nDotV   = max(1e-5f, saturate(abs(dot(N, V))));
    float vDotH   = saturate(dot(V, H));
    float lDotV   = dot(L, V);

    float alpha_l   = rough * rough;
    float rough_sun = sqrt(sqrt(alpha_l * alpha_l + 0.25f * LIGHT_SOURCE_HALF_ANGLE * LIGHT_SOURCE_HALF_ANGLE));

    float3 specular_term = Lit_GGX(nDotL, nDotH, nDotV, vDotH, f0, rough_sun);
    float2 abOut         = GGXEnvironmentBRDFScaleBias(nDotV, rough);
    float  g             = saturate(min(nDotV, nDotL));
    specular_term *= lerp(1.0f, lerp(0.74f, 1.0f, smoothstep(0.15f, 0.5f, g)), g_spec_fade);
    float msE = abOut.x + abOut.y;
    specular_term *= min(1.0f + f0 * ((1.0f - msE) / max(msE, 0.05f)), 3.0f);
    specular_term *= g_spec_scale;
    specular_term *= _ls_spec_tint(_ls());

    float3 diffuse_term = 0.0f;
    [branch]
    if (any(albedo > 0.0f) && metalness < 0.9999f)
    {
        float  max_f0   = max(f0.r, max(f0.g, f0.b));
        float3 transIn  = coat_transmission(f0, nDotL, rough);
        float3 transOut = saturate(1.0f - (f0 * abOut.x + abOut.y));
        float  tDotLV   = lDotV - nDotL * dot(N, V);
        diffuse_term = Lit_Diffuse_SS_Coat(nDotL, nDotV, tDotLV, rough).rrr + Lit_Diffuse_MS_Coat(nDotL, nDotV, tDotLV, rough, saturate(albedo));
        diffuse_term *= coat_diffuse_boost(max_f0, rough);
        diffuse_term *= albedo * (transIn * transOut);
        diffuse_term *= 1.0f - saturate(metalness);
    }

    float pi_ndl = PI * nDotL;
    spec_out = specular_term * pi_ndl;
    return diffuse_term * pi_ndl + spec_out;
}

float3 Lit_BRDF(float rough_in, float3 albedo, float3 f0, float3 V, float3 N, float3 L, float metalness)
{
    float3 dummy;
    return Lit_BRDF_Ex(rough_in, albedo, f0, V, N, L, metalness, dummy);
}

float EnvDirectMatchedComp(float r, float NV)
{
    float x  = sqrt(saturate(NV));
    float p0 = (((-0.95839f * x + 2.03338f) * x - 1.38804f) * x + 0.33162f) * x + 0.89010f;
    float p1 = (((6.70742f * x - 11.47779f) * x + 4.42650f) * x + 0.56862f) * x - 0.21148f;
    float p2 = (((-9.21207f * x + 5.75201f) * x + 11.22523f) * x - 7.97650f) * x + 0.58870f;
    float p3 = (((-1.94115f * x + 23.48024f) * x - 34.95502f) * x + 12.93686f) * x - 1.18479f;
    float p4 = (((4.95141f * x - 18.77864f) * x + 20.23978f) * x - 6.09376f) * x + 0.62069f;
    return (((p4 * r + p3) * r + p2) * r + p1) * r + p0;
}

void Amb_Response(float rough, float3 albedo, float3 f0, float3 V, float3 N, float metalness,
                  out float3 Rd, out float3 Rs)
{
    float DotNV = dot(N, V);
    float nDotV = max(1e-5f, saturate(abs(DotNV)));

    float2 AB   = GGXEnvironmentBRDFScaleBias(nDotV, rough);
    float  kill = f90_rough_kill_amb(rough);
    float3 specular_term = f0 * AB.x + AB.y * kill;

    float  Ems  = 1.0f - (AB.x + AB.y * kill);
    float3 Favg = f0 + (1.0f - f0) / 21.0f;
    float3 ms_irr = specular_term * Favg / max(1.0f - Ems * Favg, 1e-4f) * Ems;

    Rd  = (EnvDirectMatchedComp(rough, nDotV) + Amb_Diffuse_MS_Coat(nDotV, rough, saturate(albedo)) * coat_transmission(f0, 0.56f, rough))
        * albedo * saturate(1.0f - (specular_term + ms_irr));
    Rd *= coat_diffuse_boost(max(f0.r, max(f0.g, f0.b)), rough);
    Rd *= 1.0f - saturate(metalness);
    Rd += ms_irr;

#if ATMOS_HORIZON
    Rs = specular_term;
#else
    float horizon = saturate(DotNV * 1.3 + 0.3);
    horizon *= horizon;
    horizon = lerp(0.7, 1.0, horizon);
    horizon = lerp(1.0, horizon, 1.0 - rough);

    Rs = specular_term * horizon;
#endif
}