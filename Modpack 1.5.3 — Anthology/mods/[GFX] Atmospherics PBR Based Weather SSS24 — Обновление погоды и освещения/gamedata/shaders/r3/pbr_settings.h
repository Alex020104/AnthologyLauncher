/**
 * @ Description: Enhanced Shaders and Color Grading 1.10
 * @ Author: https://www.moddb.com/members/kennshade
 * @ Mod: https://www.moddb.com/mods/stalker-anomaly/addons/enhanced-shaders-and-color-grading-for-151
 */

#ifndef PBR_SETTINGS_H
#define PBR_SETTINGS_H

//=================================================================================================
//Settings for PBR conversion
//=================================================================================================
#define ALBEDO_BOOST 0.25f
#define METAL_ALBEDO_BOOST_SCALE 0.5f
#define HUD_ALBEDO_BOOST 0.15f
#define HUD_METAL_ALBEDO_BOOST_SCALE 0.5f
#define HUD_BLIN_ALBEDO_BOOST_SCALE 0.25f

#define METALNESS_SOFTNESS 0.2

#define F90_ROUGH_KILL_POW 0.5f
#define FLORA_F90_KILL_POW_D 0.5f
#define FLORA_F90_KILL_POW_A 0.5f

#define ALB_METAL_LO 0.125f
#define ALB_METAL_HI 0.325f

#define METAL_F0_GAIN 2.5f
#define HUD_METAL_F0_GAIN 2.5f
#define METAL_F0_LUMA_MAX     0.95f
#define METAL_F0_CHROMA_MAX   0.85f

#define HUD_WET_GLOSS 0.4f
#define WET_SIDE_FLOOR 0.6f
#define WET_WORLD_ROUGH_MIN 0.375f

float gloss_curve_split(float gloss, float g, float p)
{
    gloss = saturate(gloss);

    bool  lo   = (gloss < p);

    float u_lo = gloss / max(p, 1e-4f);
    float u_hi = (gloss - p) / max(1.0f - p, 1e-4f);

    float base = lo ? max(u_lo, 1e-6f) : max(1.0f - u_hi, 1e-6f);
    float t    = pow(base, g);

    return lo ? (p * t)
              : (p + (1.0f - p) * (1.0f - t));
}

#define METALGLOSS_POW 0.3f
#define METALGLOSS_SCALE 0.4f
#define METALGLOSS_THRESHOLD 0.4f
#define METAL_REGION_SLOT    14.0f

#define HUD_METALGLOSS_POW 0.3f
#define HUD_METALGLOSS_SCALE 0.535f
#define HUD_METALGLOSS_THRESHOLD 0.55f
#define HUD_FORCE_METAL 1.0f
#define HUD_MAT_SCALE			 0.05f

#endif
