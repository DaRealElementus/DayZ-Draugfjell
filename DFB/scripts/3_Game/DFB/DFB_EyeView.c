// The picture of the Night Eye. The same means as the game's own goggles, but pale and cold, and dark towards the edges.
class DFB_EyeView extends PPERequester_GameplayBase
{
	override protected void OnStart(Param par = null)
	{
		super.OnStart(par);
		SetTargetValueFloat(PPEExceptions.EYEACCOM, PPEEyeAccomodationNative.PARAM_INTENSITY, false, 1.0, PPEEyeAccomodationNative.L_0_NVG_GENERIC, PPOperators.SET);
		SetTargetValueFloat(PPEExceptions.EXPOSURE, PPEExposureNative.PARAM_INTENSITY, false, 6.5, PPEExposureNative.L_0_NVG_GOGGLES, PPOperators.ADD);
		SetTargetValueFloat(PPEExceptions.NVLIGHTPARAMS, PPELightIntensityParamsNative.PARAM_LIGHT_MULT, false, 2.0, PPELightIntensityParamsNative.L_0_NVG, PPOperators.HIGHEST);
		SetTargetValueFloat(PPEExceptions.NVLIGHTPARAMS, PPELightIntensityParamsNative.PARAM_NOISE_MULT, false, 1.0, PPELightIntensityParamsNative.L_1_NVG, PPOperators.HIGHEST);
		SetTargetValueColor(PostProcessEffectType.Glow, PPEGlow.PARAM_COLORIZATIONCOLOR, {0.62, 0.86, 1.0, 0.0}, PPEGlow.L_23_NVG, PPOperators.MULTIPLICATIVE);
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
