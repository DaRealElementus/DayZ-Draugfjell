//! what the eyes see under water: blurred, blue-green, dark at the edges, and never quite still
class PPERequester_DFBWater extends PPERequester_GameplayBase
{
	protected float m_Swell;

	override protected void OnStart(Param par = null)
	{
		super.OnStart(par);
		m_Swell = 0;
		SetTargetValueColor(PostProcessEffectType.Glow, PPEGlow.PARAM_COLORIZATIONCOLOR, {0.4, 0.85, 0.95, 0.0}, 350, PPOperators.MULTIPLICATIVE);
		SetTargetValueColor(PostProcessEffectType.Glow, PPEGlow.PARAM_VIGNETTECOLOR, {0.0, 0.03, 0.045, 0.0}, 350, PPOperators.ADD);
		SetTargetValueFloat(PostProcessEffectType.Glow, PPEGlow.PARAM_VIGNETTE, true, 0.75, 350, PPOperators.ADD);
		SetTargetValueFloat(PostProcessEffectType.Glow, PPEGlow.PARAM_MAXCHROMABBERATION, true, 0.1, 350, PPOperators.ADD);
	}

	override protected void OnUpdate(float delta)
	{
		super.OnUpdate(delta);
		if (!m_IsRunning)
			return;
		// two slow waves that never meet at the same point
		m_Swell += delta;
		float wave = 0.6 * Math.Sin(m_Swell * 0.9) + 0.4 * Math.Sin(m_Swell * 1.43 + 1);
		SetTargetValueFloat(PostProcessEffectType.Glow, PPEGlow.PARAM_LENSDISTORT, false, 0.14 * wave, 350, PPOperators.ADD);
		SetTargetValueFloat(PostProcessEffectType.GaussFilter, PPEGaussFilter.PARAM_INTENSITY, true, 0.14 + 0.04 * wave, 350, PPOperators.ADD);
	}
}

modded class PPERequesterBank
{
	static const int REQ_DFBWATER = RegisterRequester(PPERequester_DFBWater);
}
