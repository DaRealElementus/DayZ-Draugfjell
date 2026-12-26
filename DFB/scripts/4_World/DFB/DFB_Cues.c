// Sounds everybody hears wherever they are: the bunker's intercom, the helicopter, the horde.
class DFB_Cue
{
	protected static float s_HeliUntil;		// client: the helicopter sound has the crash in it

	static const int CHIME = 0;
	static const int POWERUP = 1;
	static const int POWERDOWN = 2;
	static const int ALARM = 3;
	static const int RADIO = 4;
	static const int HELI = 5;
	static const int CRASH = 6;
	static const int HOWL = 7;
	static const int HORDE = 8;
	static const int FINALE = 9;
	static const int GEIGER1 = 10;
	static const int GEIGER2 = 11;
	// SCREAM, ROAR and PILOT come from a place, not from everywhere
	static const int SCREAM = 12;
	static const int ROAR = 13;
	static const int PILOT = 14;
	static const int ANSWER = 15;
	static const int GAS = 16;		// a silent cloud, only for the one who gets it

	static string SoundSet(int id)
	{
		switch (id)
		{
			case CHIME: return "DFB_CueChime_SoundSet";
			case POWERUP: return "DFB_CuePowerup_SoundSet";
			case POWERDOWN: return "DFB_CuePowerdown_SoundSet";
			case ALARM: return "DFB_CueAlarm_SoundSet";
			case RADIO: return "DFB_CueRadio_SoundSet";
			case HELI: return "DFB_CueHeli_SoundSet";
			case CRASH: return "DFB_CueCrash_SoundSet";
			case HOWL: return "DFB_CueHowl_SoundSet";
			case HORDE: return "DFB_CueHorde_SoundSet";
			case FINALE: return "DFB_CueFinale_SoundSet";
			case GEIGER1: return "DFB_CueGeiger1_SoundSet";
			case GEIGER2: return "DFB_CueGeiger2_SoundSet";
			case SCREAM: return "DFB_Scream_SoundSet";
			case ROAR: return "DFB_Roar_SoundSet";
			case PILOT: return "DFB_Pilot_SoundSet";
			case ANSWER: return "DFB_CueAnswer_SoundSet";
		}
		return "";
	}

	//! server: `where` is only used by cues that also show something
	static void Send(PlayerBase player, int id, vector where = "0 0 0")
	{
		if (!player || !player.GetIdentity())
			return;
		Param2<int, vector> data = new Param2<int, vector>(id, where);
		g_Game.RPCSingleParam(player, DFB_Const.RPC_CUE, data, true, player.GetIdentity());
	}

	static void StopCloud(Particle cloud)
	{
		if (cloud)
			cloud.Stop();
	}

	//! client
	static void Play(PlayerBase player, int id, vector where)
	{
		if (id == GAS)
		{
			Particle cloud = Particle.PlayInWorld(ParticleList.CONTAMINATED_AREA_GAS_TINY, where);
			if (cloud)
				g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Cue.StopCloud, 60000, false, cloud);
			return;
		}
		string setName = SoundSet(id);
		if (setName == "")
			return;
		if (id == SCREAM || id == ROAR || id == PILOT)
		{
			EffectSound voice = SEffectManager.PlaySound(setName, where);
			if (voice)
				voice.SetAutodestroy(true);
			return;
		}
		float now = g_Game.GetTickTime();
		if (id == HELI)
			s_HeliUntil = now + 34;
		// whoever came in after the call has not heard the flight and gets the impact alone
		if (id != CRASH || now > s_HeliUntil)
		{
			EffectSound snd = SEffectManager.PlaySoundOnObject(setName, player);
			if (snd)
				snd.SetAutodestroy(true);
		}
		if (id != CRASH)
			return;
		float d = vector.Distance(player.GetPosition(), where);
		if (d < 90)
			Particle.PlayInWorld(ParticleList.EXPLOSION_LANDMINE, where);
		// the whole mountain shakes, more the closer you are
		if (player.GetCurrentCamera())
			player.GetCurrentCamera().SpawnCameraShake(Math.Clamp(3.5 - d / 60, 0.8, 3.5), 2, 5, 1.2);
	}
}
