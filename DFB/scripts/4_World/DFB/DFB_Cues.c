// Sounds everybody hears wherever they are: the bunker's intercom, the helicopter, the horde.
class DFB_Cue
{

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
	static const int FALL = 17;		// the helicopter drops through the roof, seen only
	static const int PREPARE = 19;	// silent: load the helicopter, the rubble and the blast while there is time
	static const int BODY = 18;		// not a cue: how mutants hide the body underneath, where[0] = DFB_Mutant.s_Hide
	static const int LINE = 20;		// silent: where[] = origin of the bunker, right before TRAM
	static const int TRAM = 21;		// where[] = from, to, seconds
	static const int SHRIEK = 22;	// where[] = the Static that has been woken
	static const int FOUND = 23;	// where[] = the Static that stands next to its prey
	static const int AIM = 24;		// where[] = the muzzle of the colonel's rifle, also for the next three
	static const int SHOT = 25;
	static const int LEASHUP = 26;
	static const int LEASH = 27;
	static const int WHIZZ = 28;	// where[] = the listener, more or less
	static const int WOUND = 29;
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
			case SHRIEK: return "DFB_Shriek_SoundSet";
			case FOUND: return "DFB_Found_SoundSet";
			case ROAR: return "DFB_Roar_SoundSet";
			case AIM: return "DFB_Aim_SoundSet";
			case SHOT: return "DFB_Rifle_SoundSet";
			case LEASHUP: return "DFB_Leashup_SoundSet";
			case LEASH: return "DFB_Leash_SoundSet";
			case WHIZZ: return "DFB_Whizz_SoundSet";
			case WOUND: return "DFB_Hitbody_SoundSet";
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
		if (id == BODY)
		{
			DFB_Mutant.s_Hide = Math.Round(where[0]);
			return;
		}
		if (id == LINE)
		{
			DFB_TramShow.Line(where);
			return;
		}
		if (id == TRAM)
		{
			DFB_TramShow.Begin(player, where);
			return;
		}
		if (id == PREPARE)
		{
			DFB_Fall.Prepare(player, where);
			return;
		}
		if (id == FALL)
		{
			DFB_Fall.Begin(player, where);
			return;
		}
		string setName = SoundSet(id);
		if (setName == "")
			return;
		if (id == SHRIEK || id == FOUND)
			DFB_Shade.s_Woken = g_Game.GetTickTime();
		if (id == AIM)
			ScriptedLightBase.CreateLight(DFB_AimLight, where);
		if (id == SHOT)
		{
			Particle.PlayInWorld(ParticleList.GUN_SOLO_MUZZLE_FLASH, where);
			DFB_Body.Flash(player, where);
		}
		if (id == WOUND && player.GetCurrentCamera())
			player.GetCurrentCamera().SpawnCameraShake(0.6, 1, 0.4, 1);
		if (id >= AIM && id <= WOUND)
		{
			EffectSound crack = SEffectManager.PlaySound(setName, where);
			if (crack)
				crack.SetAutodestroy(true);
			return;
		}
		if (id == SCREAM || id == SHRIEK || id == FOUND || id == ROAR || id == PILOT)
		{
			EffectSound voice = SEffectManager.PlaySound(setName, where);
			if (voice)
				voice.SetAutodestroy(true);
			if (id == ROAR)
				DFB_Hulk.ShudderAt(where, player);
			return;
		}
		// the flight already ends with an impact, but behind the rotors it is far too quiet: this one goes on top
		EffectSound snd = SEffectManager.PlaySoundOnObject(setName, player);
		if (snd)
			snd.SetAutodestroy(true);
		if (id != CRASH)
			return;
		float d = vector.Distance(player.GetPosition(), where);
		if (d < 90)
		{
			// smoke is what costs frames: one blast above the hull, a small one where the hull does not hide it
			Particle.PlayInWorld(ParticleList.PLASTIC_EXPLOSION, where + "0 2 0");
			vector near = vector.Direction(where, player.GetPosition());
			near[1] = 0;
			near.Normalize();
			Particle.PlayInWorld(ParticleList.EXPLOSION_LANDMINE, where + near * 3.5);
			ScriptedLightBase.CreateLight(DFB_BlastLight, where + "0 4 0");
		}
		// the whole mountain shakes, more the closer you are
		if (player.GetCurrentCamera())
			player.GetCurrentCamera().SpawnCameraShake(Math.Clamp(3.5 - d / 60, 0.8, 3.5), 2, 5, 1.2);
	}
}

//! Client: the helicopter on its last metres, burning and spinning, until it lies where the real wreck is.
class DFB_Fall
{
	static const float TIME = 1.7;		// seconds, the server starts it that long before the impact
	static const float HEIGHT = 20;

	protected static ref DFB_Fall s_Fall;

	protected Object m_Body;
	protected Object m_Spare;			// rubble, only there to be loaded
	protected Particle m_Fire;
	protected ScriptedLightBase m_Light;
	protected vector m_End;
	protected float m_Time;

	static void Begin(PlayerBase player, vector floor)
	{
		if (vector.Distance(player.GetPosition(), floor) > 120)
			return;
		if (!s_Fall || !s_Fall.m_Body || s_Fall.m_Time > 0)
		{
			if (s_Fall)
				s_Fall.Clear();
			s_Fall = new DFB_Fall();
		}
		s_Fall.Start(floor);
	}

	//! The game stops for a moment whenever it sees something for the first time. Everything the crash needs is put deep
	//! below the bunker while the helicopter is still far away, so that it stops then and not at the impact.
	static void Prepare(PlayerBase player, vector floor)
	{
		if (vector.Distance(player.GetPosition(), floor) > 120)
			return;
		if (s_Fall)
			s_Fall.Clear();
		s_Fall = new DFB_Fall();
		s_Fall.Load(floor + "0 -60 0");
	}

	protected void Load(vector deep)
	{
		m_Body = g_Game.CreateObjectEx("Wreck_UH1Y", deep, ECE_LOCAL);
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.LoadRubble, 3000, false, deep);
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.LoadBlast, 6000, false, deep);
		// the flight was called off
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.Clear, 45000, false);
	}

	protected void LoadRubble(vector deep)
	{
		m_Spare = g_Game.CreateObjectEx("DFB_Padrubble", deep, ECE_LOCAL);
	}

	protected void LoadBlast(vector deep)
	{
		Particle.PlayInWorld(ParticleList.PLASTIC_EXPLOSION, deep);
		Particle.PlayInWorld(ParticleList.EXPLOSION_LANDMINE, deep);
	}

	protected void Start(vector floor)
	{
		if (!m_Body)
			m_Body = g_Game.CreateObjectEx("Wreck_UH1Y", floor + "0 20 0", ECE_LOCAL);
		if (!m_Body)
			return;
		vector box[2];
		m_Body.ClippingInfo(box);
		m_End = floor;
		m_End[1] = floor[1] - box[0][1] - 0.1;
		m_Fire = Particle.PlayOnObject(ParticleList.BONFIRE_FIRE, m_Body, "0 1 0");
		m_Light = ScriptedLightBase.CreateLight(DFB_FireLight, floor + "0 18 0");
		FallStep(0);
		g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(this.FallStep);
	}

	protected void FallStep(float dt)
	{
		if (!m_Body)
			return;
		m_Time += dt;
		float part = Math.Clamp(m_Time / TIME, 0, 1);
		float left = 1 - part * part;
		vector at = m_End;
		at[1] = at[1] + HEIGHT * left;
		m_Body.SetPosition(at);
		// the tail rotor is gone: it turns round itself, nose down, and lies flat at the end
		m_Body.SetOrientation(Vector(90 + 200 * left, -35 * left, 20 * left));
		m_Body.Update();
		if (m_Light)
			m_Light.SetPosition(at + "0 1.5 0");
		// the wreck of the server lies in the same place by now
		if (m_Time > TIME + 0.5)
			Clear();
	}

	void Clear()
	{
		if (!g_Game)
			return;
		g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.FallStep);
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.LoadRubble);
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.LoadBlast);
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.Clear);
		if (m_Spare)
			g_Game.ObjectDelete(m_Spare);
		m_Spare = null;
		if (m_Fire)
			m_Fire.Stop();
		if (m_Light)
			m_Light.Destroy();
		if (m_Body)
			g_Game.ObjectDelete(m_Body);
		m_Fire = null;
		m_Light = null;
		m_Body = null;
	}
}
