// The game's own darkness hangs on one trigger that has to load and fire on every player's PC. When it does not,
// that player sees daylight through the rock. The server therefore repeats how dark it is, and this makes it so.
modded class UndergroundHandlerClient
{
	protected bool m_DfbForced;

	//! eye: 0 is pitch black. Below zero: the player is somewhere else.
	void DfbDark(float eye)
	{
		if (eye < 0)
		{
			if (m_DfbForced)
			{
				m_DfbForced = false;
				// back to whatever the triggers say
				OnTriggerInsiderUpdate();
			}
			return;
		}
		bool full = m_Player.m_UndergroundPresence == EUndergroundPresence.FULL;
		if (full && m_LightingLerp > 0.99 && Math.AbsFloat(m_EyeAccoTarget - eye) < 0.01)
			return;

		if (m_InsideTriggers.Count() == 0)
			m_DfbForced = true;
		g_Game.GetWorld().LoadUserLightingCfg(UNDERGROUND_LIGHTING, "Underground");
		m_TransitionalTrigger = null;
		m_EyeAccoTarget = eye;
		if (!full)
		{
			OnUndergroundPresenceUpdate(EUndergroundPresence.FULL, m_Player.m_UndergroundPresence);
			m_Player.SetUnderground(EUndergroundPresence.FULL);
		}
		m_LightingLerp = 1;
	}
}
