#ifndef ANT_RELIEF_CONTROLS
#define ANT_RELIEF_CONTROLS
uniform float4 bus_ant_relief_controls;
float ant_pom_scale() { return bus_ant_relief_controls.w>0.5f ? clamp(bus_ant_relief_controls.x,0.0f,2.0f) : 1.0f; }
float ant_tess_scale() { return bus_ant_relief_controls.w>0.5f ? clamp(bus_ant_relief_controls.y,0.0f,2.0f) : 1.0f; }
#endif
#ifndef ANT_WORLD_RELIEF
#define ANT_WORLD_RELIEF
uniform float4 bus_cvar_r2_steep_parallax;
uniform float4 bus_ant_lod_relief;
bool ant_steep_enabled()
{
    if (bus_ant_relief_controls.w>0.5f) return bus_ant_relief_controls.z>=0.5f;
#ifdef ALLOW_STEEPPARALLAX
    return true;
#else
    return bus_cvar_r2_steep_parallax.x>=0.5f;
#endif
}
float ant_height(float2 uv, float2 gx, float2 gy)
{
#ifdef ANT_GROUND
    return s_bumpX.SampleGrad(smp_base,uv,gx,gy).a;
#else
    return sload_height_lod(uv,gx,gy);
#endif
}
float ant_relief_height(float2 uv,float lod)
{
#ifndef ANT_GROUND
    if (sload_pbr()) return s_bump.SampleLevel(smp_base,uv,lod).b;
#endif
    return s_bumpX.SampleLevel(smp_base,uv,lod).a;
}
// Diagnostic view only. Set with bus_force relief, reset with bus_release relief.
uniform float4 bus_relief;
void ant_read_surface(inout float3 color, p_bumped I, float2 baseUV, float2 gx, float2 gy, float h, float weight)
{
#if defined(USE_STEEPPARALLAX) && (!defined(ANT_GROUND) || defined(ANTHOLOGY_WINTER_OBJECTS))
    // Compare the intersection to its surrounding surface. A fixed height
    // cut-off misses mortar on maps with an elevated or narrow height range.
    [branch] if (weight>0.0f && ssfx_pom.w>0.0f)
    {
        float vicinity=ant_relief_height(I.tcdh.xy,5.0f);
        float recess=vicinity-h;
        float contact=smoothstep(0.008f,0.135f,recess);
        float intensity=saturate(ssfx_pom.w*weight)*(0.55f+0.20f*ant_pom_scale());
        color*=1.0f-intensity*contact;
    }
#endif
    [branch] if (bus_relief.x>0.5f && bus_relief.x<1.5f)
    {
        // Green measures actual POM texture shift, blue the interpolated
        // normal displacement in metres supplied by the wall domain shader.
        float2 delta=I.tcdh.xy-baseUV;
        float area=abs(gx.x*gy.y-gx.y*gy.x);
        float2 px=float2(dot(delta,float2(gy.y,-gy.x)),dot(delta,float2(-gx.y,gx.x)));
        float p=weight>0.0f ? saturate(length(px)/max(3.0f*area,1e-10f)) : 0.0f;
        float m=0.0f;
#ifdef ANT_R2_WALL
        m=saturate(abs(I.sss_extra.w)*250.0f);
#endif
        float3 overlay=float3(0.5f*(1.0f-max(p,m)),p,m);
        color=0.14f*color+0.86f*overlay;
    }
}


void ant_world_uv(inout p_bumped I, out float height, out float relief)
{
    height=0.0f;
    relief=0.0f;
    float2 uv=I.tcdh.xy;
    float2 gx=ddx(uv), gy=ddy(uv);
    float3 pos=I.position.xyz;
    float dist=length(pos);
    float3 eye=mul(-pos/max(dist,1e-4f), float3x3(I.M1,I.M2,I.M3));
    uint w,h;
#ifndef ANT_GROUND
    if (sload_pbr()) s_bump.GetDimensions(w,h);
    else
#endif
    s_bumpX.GetDimensions(w,h);
    // Comparison mode only suppresses POM. Keep the geometry identical.
    if (bus_relief.x>=1.5f && pos.x<0.0f && ant_steep_enabled()) return;
    // Flat fallback maps are not relief data. Do not fetch them in a loop.
    [branch] if (min(w,h)<=8u) return;
#ifdef USE_STEEPPARALLAX
    [branch] if (ant_steep_enabled())
    {
        bool custom=bus_ant_lod_relief.x>0;
        float range=custom ? bus_ant_lod_relief.x : ssfx_pom.y;
        float strength=ant_pom_scale()*ssfx_pom.z*(custom ? bus_ant_lod_relief.z : 1.0f);
        [branch] if (range<=0.01f || dist>=range || strength<=0) return;
        float fade=custom ? clamp(bus_ant_lod_relief.w,0.01f,1.0f) : 0.20f;
        relief=1.0f-smoothstep(range*(1.0f-fade),range,dist);
        // Static DX11 vertices use unpack_bx4. Remove the scale of that
        // basis before computing the ray, without depending on the LOD pass.
        eye*=rsqrt(max(dot(eye,eye),1e-8f));
        float angle=saturate(abs(eye.z));
        // Keep the full material-space relief at close range. The old
        // fixed 16px cap flattened the close-up most as one approached it.
        float2 ray=eye.xy*(strength*relief/(angle+0.35f));
        float determinant=gx.x*gy.y-gx.y*gy.x;
        float2 proj=float2(dot(ray,float2(gy.y,-gy.x)),dot(ray,float2(-gx.y,gx.x)));
        float span=length(proj)/max(abs(determinant),1e-12f);
        float maxSpan=32.0f+24.0f*ant_pom_scale();
        float limit=min(1.0f,maxSpan/max(span,1e-6f));
        ray*=limit;
        span*=limit;
        float2 origin=uv+0.5f*ray;
        // A one-sample approximation is sufficient below one projected pixel.
        [branch] if (span<=1.0f)
        {
            height=ant_height(uv,gx,gy);
            uv+=ray*(height-0.5f);
        }
        else
        {
        // The strength slider controls parallax independently of the
        // geometric displacement. Increase quality only for longer rays.
        float cap=clamp(custom ? bus_ant_lod_relief.y : ssfx_pom.x,3.0f,12.0f);
        float count=min(cap,max(3.0f,2.0f+span*0.32f));
        float dt=rcp(count);
        // Trace filtered height at the larger of the pixel and step footprints.
        // Leave the diffuse and normal map gradients at the original resolution.
        float2 dim=float2(w,h);
        float2 stepTex=ray*dt*dim;
        float px2=max(dot(gx*dim,gx*dim),dot(gy*dim,gy*dim));
        float lod=0.5f*log2(max(1.0f,max(px2,dot(stepTex,stepTex)*1.44f)));
        float a=0, b=0;
        float fa=1.0f-ant_relief_height(origin,lod), fb=fa;
        [loop] for (int i=1;i<=int(ceil(count));++i)
        {
            a=b; fa=fb; b=min(i*dt,1.0f);
            fb=1.0f-ant_relief_height(origin-b*ray,lod)-b;
            if (fb<=0.0f) break;
        }
#if defined(SSFX_POM_REFINE) && SSFX_POM_REFINE
        float mid=0.5f*(a+b);
        float err=1.0f-ant_relief_height(origin-mid*ray,lod)-mid;
        if (err>0) { a=mid; fa=err; } else { b=mid; fb=err; }
#endif
        float t=lerp(a,b,saturate(fa/max(fa-fb,1e-6f)));
        uv=origin-ray*t;
        height=1.0f-t;
        }
        relief*=saturate(ant_pom_scale());
    }
    else
#endif
    {
        height=ant_height(uv,gx,gy);
        float offset=height*parallax.x+parallax.y;
#ifndef USE_STEEPPARALLAX
        // Single tap for ordinary HQ materials. Do not opt foliage into a POM loop.
        if (ant_steep_enabled())
        {
            float range=bus_ant_lod_relief.x>0 ? bus_ant_lod_relief.x : ssfx_pom.y;
            float amount=ssfx_pom.z*(bus_ant_lod_relief.x>0 ? bus_ant_lod_relief.z : 1.0f);
            float detail=1.0f-smoothstep(0.0f,max(range,0.01f),dist);
            offset=lerp(offset,(height-0.5f)*min(amount,0.020f)/(abs(eye.z)+0.4f),detail);
            // No iterative height feedback on materials without steep relief.
        }
#endif
        float2 move=eye.xy*offset;
        // Ordinary height maps have no ray intersection. Bound the offset
        // to prevent a second copy of high-contrast mortar at shallow angles.
        float width=max(1e-6f,max(length(gx),length(gy)));
        [branch] if (ant_steep_enabled())
            {
                float px=width*lerp(3.0f,10.0f,0.5f*ant_pom_scale());
                move*=ant_pom_scale()*rsqrt(1.0f+dot(move,move)/(px*px));
            }
        uv+=move;
    }
    I.tcdh.xy=uv;
#ifdef USE_TDETAIL
    I.tcdbump=uv*dt_params;
#endif
}
#endif
