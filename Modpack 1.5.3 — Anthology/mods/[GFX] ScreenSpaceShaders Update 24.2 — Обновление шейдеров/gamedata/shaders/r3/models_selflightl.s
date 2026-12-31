function normal(shader, t_base, t_second, t_detail)
	shader	: begin		("deffer_model_flat", "deffer_base_flat")
			: fog		(false)
			: emissive 	(true)

	shader:dx10texture("s_base",	t_base)
	shader:dx10sampler("smp_base")
	shader:dx10stencil(true, cmp_func.always, 255, 127, stencil_op.keep, stencil_op.replace, stencil_op.keep)
	shader:dx10stencil_ref(1)
end

function l_special(shader, t_base, t_second, t_detail)
	if t_base == "item\\item_gilka" or t_base == "item\\item_detector_4" or t_base == "item\\item_detector_5" or t_base == "item\\item_detector_7" then
        shader:begin("deffer_model_flat", "ant64_detector_emission")
            :zb(true,false):fog(false):emissive(true)
        shader:dx10texture("s_base", t_base)
        shader:dx10sampler("smp_base")
        return
    end
    shader	: begin		("deffer_model_flat", "accum_emissivel")
			: zb 		(true,false)
			: fog		(false)
			: emissive 	(true)
			
	shader:dx10texture	("s_base", t_base)
	shader:dx10sampler	("smp_base")
end
