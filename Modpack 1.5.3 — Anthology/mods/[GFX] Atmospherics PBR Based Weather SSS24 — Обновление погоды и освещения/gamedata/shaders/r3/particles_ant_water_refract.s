function l_special(shader, t_base, t_second, t_detail)
    shader:begin("particle", "ant_water_refract")
        : sorting(3, false)
        : blend(true, blend.srcalpha, blend.invsrcalpha)
        : zb(true, false)
        : fog(false)
        : distort(true)
end
