//! what the eyes see under water: blurred, blue, dark at the edges
class PPERequester_DFBWater extends PPERequester_GameplayBase
{
	override protected void OnStart(Param par = null)
	{
		super.OnStart(par);
		SetTargetValueFloat(PostProcessEffectType.GaussFilter, PPEGaussFilter.PARAM_INTENSITY, true, 0.12, 350, PPOperators.ADD);
		SetTargetValueColor(PostProcessEffectType.Glow, PPEGlow.PARAM_COLORIZATIONCOLOR, {0.55, 0.9, 1.0, 0.0}, 350, PPOperators.MULTIPLICATIVE);
	}
}

modded class PPERequesterBank
{
	static const int REQ_DFBWATER = RegisterRequester(PPERequester_DFBWater);
}
