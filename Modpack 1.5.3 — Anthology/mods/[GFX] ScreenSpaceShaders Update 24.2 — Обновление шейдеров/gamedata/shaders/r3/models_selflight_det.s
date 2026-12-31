-- ANT57: draw the detector face once over its housing, as in SSS 23.5.
function normal(shader, t_base, t_second, t_detail)
	shader:begin	("deffer_model_hud_flat","models_selflight_det_dar")
		: fog		(false)
		: zb		(true,false)
      	: blend   	(true,blend.one,blend.invsrcalpha)
        : dx10color_write_enable(true,true,true,false)
      	: sorting	(1, true)

	shader:dx10texture	("s_base",	t_base)
	shader:dx10texture	("s_hud_rain","fx\\hud_rain")
	shader:dx10sampler	("smp_base")
end