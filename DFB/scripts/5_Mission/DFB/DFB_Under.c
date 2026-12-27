// The head under water, on the diver's own PC: muffled ears, the sound of the regulator, bubbles, and silt in the beam of the lamp.
class DFB_Under
{
	static const float WORLD = 0.3;		// what is left of every sound that is not in the diver's own head
	static const float TILE = 4;		// the silt repeats after this many metres, see silt() in tools/creatures.py
	static const float LAYER = 2;
	static const float CYCLE = 4.4;		// seconds for one breath

	protected ref EffectSound m_Bed;
	protected Object m_Silt;
	protected float m_Time;
	protected float m_Ears;
	protected float m_Breath;
	protected float m_Heart;
	protected bool m_Out;				// this breath has gone out already
	protected bool m_On;

	bool IsOn()
	{
		return m_On;
	}

	//! a sound in the diver's own head: of the one kind that does not get quieter with the world
	protected EffectSound Own(PlayerBase player, string soundSet, bool loop = false)
	{
		EffectSound snd = SEffectManager.CreateSound(soundSet, player.GetPosition(), 0, 0.4, loop);
		if (!snd)
			return null;
		snd.SetParent(player, -1);
		snd.SetLocalPosition("0 1.5 0");
		snd.SetSoundWaveKind(WaveKind.WAVEMUSIC);
		snd.SetAutodestroy(true);
		snd.SoundPlay();
		return snd;
	}

	protected void View(bool on)
	{
		PPERequesterBase view = PPERequesterBank.GetRequester(PPERequesterBank.REQ_DFBWATER);
		if (!view)
			return;
		if (on)
			view.Start();
		else
			view.Stop();
	}

	protected void Muffle(PlayerBase player, float time)
	{
		AbstractSoundScene scene = g_Game.GetSoundScene();
		scene.SetSoundVolume(g_Game.m_volume_sound * WORLD, time);
		scene.SetSpeechExVolume(g_Game.m_volume_speechEX * WORLD, time);
		scene.SetVOIPVolume(g_Game.m_volume_VOIP * WORLD, time);
		scene.SetRadioVolume(g_Game.m_volume_radio * WORLD, time);
		scene.SetMusicVolume(g_Game.m_volume_sound, time);
		// the game's filter for a head in a sack takes the high tones away
		if (player.GetMasterAttenuation() == "")
			player.SetMasterAttenuation("BurlapSackAttenuation");
	}

	void Start(PlayerBase player)
	{
		if (m_On)
			return;
		m_On = true;
		m_Ears = 1;
		m_Breath = 0;
		m_Heart = 0;
		m_Out = false;
		View(true);
		Muffle(player, 0.15);
		Own(player, "DFB_CueSplash_SoundSet");
		m_Bed = Own(player, "DFB_CueUnder_SoundSet", true);
		m_Silt = g_Game.CreateObjectEx("DFB_Silt", player.GetPosition() + "0 -20 0", ECE_LOCAL);
	}

	//! `player` can be gone or dead: then the game itself decides how loud everything is
	void Stop(PlayerBase player)
	{
		if (!m_On)
			return;
		m_On = false;
		View(false);
		if (m_Bed)
			m_Bed.SoundStop();
		m_Bed = null;
		if (m_Silt)
			g_Game.ObjectDelete(m_Silt);
		m_Silt = null;
		if (player && player.GetMasterAttenuation() == "BurlapSackAttenuation")
			player.SetMasterAttenuation("");
		if (player && !player.IsAlive())
			return;
		AbstractSoundScene scene = g_Game.GetSoundScene();
		if (!player || !player.IsUnconscious())
			scene.SetSoundVolume(g_Game.m_volume_sound, 0.25);
		scene.SetSpeechExVolume(g_Game.m_volume_speechEX, 0.25);
		scene.SetVOIPVolume(g_Game.m_volume_VOIP, 0.25);
		scene.SetRadioVolume(g_Game.m_volume_radio, 0.25);
		scene.SetMusicVolume(g_Game.m_volume_music, 1);
		if (player)
			Own(player, "DFB_CueSplash_SoundSet");
	}

	void Update(PlayerBase player, float dt)
	{
		if (!m_On || !player)
			return;
		m_Time += dt;
		m_Ears -= dt;
		if (m_Ears <= 0)
		{
			// the options menu and waking up both set the volume back
			m_Ears = 1;
			if (!player.IsUnconscious())
				Muffle(player, 0.3);
		}
		Silt();
		Lungs(player, dt);
	}

	//! the cloud follows in whole steps of its own pattern, so nobody sees it move along
	protected void Silt()
	{
		if (!m_Silt)
			return;
		vector eye = g_Game.GetCurrentCameraPosition();
		vector at;
		at[0] = (Math.Floor(eye[0] / TILE) + 0.5) * TILE + 0.22 * Math.Sin(m_Time * 0.21);
		at[1] = (Math.Floor(eye[1] / LAYER) + 0.5) * LAYER + 0.1 * Math.Sin(m_Time * 0.34);
		at[2] = (Math.Floor(eye[2] / TILE) + 0.5) * TILE + 0.22 * Math.Sin(m_Time * 0.17 + 1);
		m_Silt.SetPosition(at);
	}

	protected void Lungs(PlayerBase player, float dt)
	{
		bool holding = (DFB_Body.s_Flags & DFB_Body.HOLDING) != 0;
		if (holding || DFB_Body.s_Air <= 0)
		{
			// silence, and then the heart
			m_Breath = 0;
			m_Out = false;
			if (DFB_Body.s_Lung > 0.7)
				return;
			m_Heart -= dt;
			if (m_Heart > 0)
				return;
			m_Heart = 0.55 + DFB_Body.s_Lung * 0.7;
			Own(player, "DFB_CueHeart_SoundSet");
			return;
		}
		if (m_Breath <= 0)
			Own(player, "DFB_CueRegin_SoundSet");
		m_Breath += dt;
		if (!m_Out && m_Breath > 1.9)
		{
			m_Out = true;
			Own(player, "DFB_CueRegout_SoundSet");
			for (int i = 0; i < 3; i++)
				g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Under.Bubbles, 150 + i * 450, false);
		}
		if (m_Breath > CYCLE)
		{
			m_Breath = 0;
			m_Out = false;
		}
	}

	static void Bubbles()
	{
		if ((DFB_Body.s_Flags & DFB_Body.DEEP) == 0)
			return;
		vector eye = g_Game.GetCurrentCameraPosition();
		vector look = g_Game.GetCurrentCameraDirection();
		Particle.PlayInWorld(ParticleList.DROWNING_BUBBLES, eye + look * 0.35 + "0 -0.2 0");
	}
}
