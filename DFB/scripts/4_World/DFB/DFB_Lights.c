class DFB_LampLight extends PointLightBase
{
	void DFB_LampLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(15);
		SetBrightnessTo(4.5);
		SetAmbientColor(0.85, 0.95, 0.88);
		SetDiffuseColor(0.85, 0.95, 0.88);
		SetFlareVisible(false);
		SetCastShadow(false);
		FadeIn(0.4);
		SetFadeOutTime(0.3);
	}
}

class DFB_BeaconLight extends PointLightBase
{
	void DFB_BeaconLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(11);
		SetBrightnessTo(6);
		SetAmbientColor(1.0, 0.06, 0.03);
		SetDiffuseColor(1.0, 0.06, 0.03);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetBlinkingSpeed(1.1);
	}
}

//! small coloured glow on machines, so they can be found in the dark once they run
class DFB_PanelLight extends PointLightBase
{
	void DFB_PanelLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(2.2);
		SetBrightnessTo(0.9);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetFadeOutTime(0.2);
	}
}

//! burning wreck
class DFB_FireLight extends PointLightBase
{
	void DFB_FireLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(16);
		SetBrightnessTo(3.5);
		SetAmbientColor(1, 0.5, 0.18);
		SetDiffuseColor(1, 0.5, 0.18);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetFlickerAmplitude(0.45);
		SetFlickerSpeed(1.1);
		SetFadeOutTime(0.5);
	}
}

//! the moment the helicopter hits: the whole pad is lit for a blink
class DFB_BlastLight extends PointLightBase
{
	void DFB_BlastLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(26);
		SetBrightnessTo(24);
		SetAmbientColor(1, 0.72, 0.42);
		SetDiffuseColor(1, 0.72, 0.42);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetLifetime(0.25);
		SetFadeOutTime(0.7);
	}
}

//! what a crawler throws on the wall around it
class DFB_CrawlLight extends PointLightBase
{
	void DFB_CrawlLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(5);
		SetBrightnessTo(0.9);
		SetAmbientColor(0.2, 1, 0.5);
		SetDiffuseColor(0.2, 1, 0.5);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetFadeOutTime(1.2);
	}
}

//! the Growth from inside, driven by DFB_Hulk.OnShudder
class DFB_HeatLight extends PointLightBase
{
	void DFB_HeatLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(14);
		SetBrightnessTo(0.1);
		SetAmbientColor(1, 0.16, 0.05);
		SetDiffuseColor(1, 0.16, 0.05);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetFadeOutTime(0.4);
	}
}

class DFB_SkyLight extends PointLightBase
{
	void DFB_SkyLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(32);
		SetBrightnessTo(6);
		SetAmbientColor(0.45, 0.6, 0.8);
		SetDiffuseColor(0.45, 0.6, 0.8);
		SetFlareVisible(false);
		SetCastShadow(true);
	}
}
