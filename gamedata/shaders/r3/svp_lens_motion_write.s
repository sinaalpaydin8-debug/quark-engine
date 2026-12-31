-- writes Jacobian-mapped SVP world motion vectors into NativeUpscaleMV over True PIP scope lenses
function normal(shader, t_base, t_second, t_detail)
	shader:begin("svp_scope_vertex", "svp_lens_motion_write")
	: zb(true, false)
	: blend(false, blend.one, blend.zero)
	: scopelense(2)
	shader:dx10texture("s_svp_mv", "$user$ssfx_motion_vectors$svp")
	shader:dx10texture("s_svp_pos", "$user$svp_lens_pos")
	shader:dx10texture("s_reticle", "$user$reticle")
	shader:dx10texture("s_tonemap", "$user$tonemap")
	shader:dx10texture("s_inside", "wpn\\scope_utility\\inside")
	shader:dx10sampler("smp_base")
	shader:dx10sampler("smp_nofilter")
end
