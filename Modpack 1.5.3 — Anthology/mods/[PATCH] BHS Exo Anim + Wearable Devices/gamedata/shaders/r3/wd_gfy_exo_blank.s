function normal(shader, t_base, t_second, t_detail)
    shader:begin("model_def_lplanes", "wd_gfy_exo_blank")
        :fog(false)
        :zb(true, false)
        :blend(false, blend.one, blend.zero)
        :sorting(2, true)
end
