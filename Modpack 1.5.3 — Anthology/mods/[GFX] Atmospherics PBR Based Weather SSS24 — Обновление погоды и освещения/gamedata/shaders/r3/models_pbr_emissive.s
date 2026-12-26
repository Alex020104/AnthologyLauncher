function normal		(shader, t_base, t_second, t_detail)
	shader	: begin		("deffer_model_bump", "deffer_base_bump_pbr")
			: fog		(false)
			: emissive	(true)

	shader:dx10texture	("s_base",	t_base)
	shader:dx10texture	("s_bump",	t_base .. "_bump")
	shader:dx10texture	("s_bumpX",	t_base .. "_bump#")
	shader:dx10sampler	("smp_base")
	shader:dx10stencil	(true, cmp_func.always, 255, 127, stencil_op.keep, stencil_op.replace, stencil_op.keep)
	shader:dx10stencil_ref	(1)
end

function l_special	(shader, t_base, t_second, t_detail)
	shader	: begin		("deffer_model_flat", "atmos_emissive")
			: zb		(true, false)
			: fog		(false)
			: emissive	(true)
			: blend		(true, blend.one, blend.one)

	shader:dx10texture	("s_base",	t_base .. "_emissive")
	shader:dx10sampler	("smp_base")
end
