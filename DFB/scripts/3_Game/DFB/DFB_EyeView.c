// While the Night Eye is open the picture of the game itself only closes in at the edges. What the eye sees is drawn by DFB_Scratch.c.
class DFB_EyeView extends PPERequester_GameplayBase
{
	override protected void OnStart(Param par = null)
	{
		super.OnStart(par);
		SetTargetValueFloat(PostProcessEffectType.Glow, PPEGlow.PARAM_VIGNETTE, false, 1.0, PPEGlow.L_25_TUNNEL, PPOperators.HIGHEST);
		SetTargetValueColor(PostProcessEffectType.Glow, PPEGlow.PARAM_VIGNETTECOLOR, {0.0, 0.0, 0.0, 0.0}, PPEGlow.L_26_TUNNEL, PPOperators.SET);
	}
}

modded class PPERequesterRegistrations
{
	override protected void RegisterAdditionalRequesters()
	{
		super.RegisterAdditionalRequesters();
		PPERequesterBank.RegisterRequester(DFB_EyeView);
	}
}
