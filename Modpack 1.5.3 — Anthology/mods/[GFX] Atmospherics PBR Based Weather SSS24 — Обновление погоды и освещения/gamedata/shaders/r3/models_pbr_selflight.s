function normal		(shader, t_base, t_second, t_detail)
	shader	: begin		("deffer_model_hud_flat", "atmos_null")
			: fog		(false)
			: zb		(true, false)
			: blend		(true, blend.zero, blend.one)
			: sorting	(1, true)
			: emissive	(true)
end

function l_special	(shader, t_base, t_second, t_detail)
	shader	: begin		("deffer_model_hud_flat", "atmos_emissive")
			: zb		(true, false)
			: fog		(false)
			: emissive	(true)
			: blend		(true, blend.one, blend.one)

	shader:dx10texture	("s_base",	t_base .. "_emissive")
	shader:dx10sampler	("smp_base")
end
