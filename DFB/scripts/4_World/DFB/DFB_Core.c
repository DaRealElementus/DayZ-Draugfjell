enum DFB_Stage
{
	POWER,		// build the rotor, start the turbine
	OVERRIDE,	// security console
	SAMPLE,		// tissue sample through the centrifuge
	SIGNAL,		// somebody answers: repair the radio
	ROOF,		// open the helipad for them
	BREACH,		// it goes wrong: ruptures, canister, ventilation
	KEYCARD,	// bond and encode the keycard
	ORDERS,		// the colonel's key, and the command post
	READER,		// open the lab airlock
	DIVE,		// through the flooded cave, open the flood door from inside
	PURGE,		// three valves
	BOSS,		// kill it, burn the core
	ESCAPE		// NBC suits and the way up
}

//! what the colonel's key can be turned for. One turn, one order.
class DFB_Order
{
	static const int NONE = 0;
	static const int RESERVE = 1;	// a line of power more
	static const int LOCKDOWN = 2;	// half as many infected in the halls
	static const int ARMS = 3;		// the arms locker
}

// Server-side heart of the mod: power, quest, tram, players.
class DFB_Core
{
	protected static ref DFB_Core s_Core;

	ref DFB_SiteData m_Site;
	ref DFB_StateData m_State;
	ref DFB_PlayersData m_People;
	ref DFB_Instance m_Bunker;
	ref DFB_Director m_Director;
	ref DFB_LootSpawner m_Loot;
	ref DFB_Surface m_Surface;
	ref DFB_Disaster m_Disaster;
	ref DFB_Senses m_Senses;
	ref DFB_Film m_Film;
	ref DFB_Gear m_Gear = new DFB_Gear();
	ref array<ref DFB_Intro> m_Intros = new array<ref DFB_Intro>;
	DFB_Hatch m_Hatch;

	ref array<PlayerBase> m_All = new array<PlayerBase>;
	protected ref array<PlayerBase> m_Inside = new array<PlayerBase>;
	protected ref array<PlayerBase> m_Outside = new array<PlayerBase>;
	protected ref map<string, float> m_IntroAsked = new map<string, float>;
	protected ref map<string, int> m_Missing = new map<string, int>;
	protected ref map<ZombieBase, float> m_Corpses = new map<ZombieBase, float>;
	protected ZombieBase m_Hulk;
	protected ZombieBase m_Officer;		// the colonel in the body of an infected
	protected ref DFB_Colonel m_Colonel;
	protected Object m_CellDoor;
	protected int m_CellTimer;			// seconds until the chamber is open
	protected float m_ColonelGone;		// when his body is cleared away
	protected int m_HulkFor;		// players the Growth has health for
	protected float m_HintTimer;
	protected float m_Fast;
	protected float m_Slow;
	protected float m_ItemTimer;
	protected float m_SaveTimer;
	protected int m_SurgeStep;
	protected int m_DarkTick;
	protected ref map<PlayerBase, float> m_HordeCue = new map<PlayerBase, float>;
	protected float m_NextScream;
	protected float m_NextRoar;

	ref DFB_Tram m_Tram;
	ref DFB_Team m_Team;
	protected ref array<string> m_Tablets = new array<string>;	// who had a pack from a suit locker
	protected ref map<string, float> m_MaskTaken = new map<string, float>;

	static DFB_Core Get()
	{
		return s_Core;
	}

	static void Start()
	{
		s_Core = new DFB_Core();
		s_Core.Init();
	}

	static void Stop()
	{
		if (s_Core)
			s_Core.Save();
		s_Core = null;
	}

	// ------------------------------------------------------------------ start-up
	protected void Init()
	{
		string err;
		string world;
		g_Game.GetWorldName(world);
		DFB_Config.Get();

		m_Site = new DFB_SiteData();
		if (FileExist(DFB_Const.FILE_SITE))
			JsonFileLoader<DFB_SiteData>.LoadFile(DFB_Const.FILE_SITE, m_Site, err);
		string size = DFB_LayoutData.MAX_X.ToString() + " " + DFB_LayoutData.MAX_Z.ToString() + " " + DFB_LayoutData.MIN_Y.ToString();
		// a bunker that has grown needs a new place
		if (m_Site.found == 0 || m_Site.size != size || m_Site.world != world || !m_Site.bunker || !m_Site.intro || !m_Site.surfaceExit)
		{
			m_Site = new DFB_SiteData();
			DFB_SiteFinder.Find(m_Site);
			m_Site.size = size;
			JsonFileLoader<DFB_SiteData>.SaveFile(DFB_Const.FILE_SITE, m_Site, err);
		}

		m_State = new DFB_StateData();
		if (FileExist(DFB_Const.FILE_STATE))
			JsonFileLoader<DFB_StateData>.LoadFile(DFB_Const.FILE_STATE, m_State, err);
		m_State.EnsureArrays();
		// it was a circuit of its own once
		m_State.poweredRooms.RemoveItem(DFB_Room.TRAM);

		m_People = new DFB_PlayersData();
		if (FileExist(DFB_Const.FILE_PLAYERS))
			JsonFileLoader<DFB_PlayersData>.LoadFile(DFB_Const.FILE_PLAYERS, m_People, err);
		if (!m_People.introSeen)
			m_People.introSeen = new array<string>;

		m_Bunker = new DFB_Instance(DFB_LayoutData.Main(), DFB_SiteData.ToVector(m_Site.bunker));
		m_Bunker.m_Nav = new DFB_Nav();
		DFB_LayoutData.Nav(m_Bunker.m_Nav);
		m_Bunker.Build();
		m_Director = new DFB_Director(m_Bunker, true);
		m_Senses = new DFB_Senses(m_Bunker, m_Director);
		m_Film = new DFB_Film(this);
		m_Loot = new DFB_LootSpawner(m_Bunker);
		m_Surface = new DFB_Surface();
		m_Disaster = new DFB_Disaster(this, m_Bunker);
		m_Tram = new DFB_Tram(this, m_Bunker);
		m_Team = new DFB_Team(this);

		if (DFB_Config.Get().introEnabled)
		{
			for (int i = 0; i < DFB_LayoutData.INTRO_SLOTS; i++)
			{
				vector origin = DFB_SiteData.ToVector(m_Site.intro) + Vector(0, 0, i * DFB_LayoutData.INTRO_PITCH);
				DFB_Instance stage = new DFB_Instance(DFB_LayoutData.Intro(), origin);
				stage.Build();
				m_Intros.Insert(new DFB_Intro(stage));
			}
		}

		vector exitPos = DFB_SiteData.ToVector(m_Site.surfaceExit);
		m_Hatch = DFB_Hatch.Cast(g_Game.CreateObjectEx("DFB_Hatch", exitPos, DFB_Util.FLAGS_STATIC, RF_IGNORE));
		if (m_Hatch)
		{
			m_Hatch.SetPosition(exitPos);
			m_Hatch.SetOrientation(Vector(m_Site.surfaceExitYaw, 0, 0));
			vector shift = exitPos - m_Hatch.ModelToWorld(vector.Zero);
			m_Hatch.SetPosition(m_Hatch.GetPosition() + shift);
			m_Hatch.Update();
			m_Hatch.SetGlow(DFB_Glow.GREEN);
		}

		AddDarkness();
		ApplyStage();
		Print("[DFB] bunker ready, stage " + m_State.stage.ToString());
	}

	//! vanilla underground triggers switch off sky light and the eyes' night adaptation
	protected void AddDarkness()
	{
		float lx = DFB_LayoutData.MAX_X - DFB_LayoutData.MIN_X;
		float lz = DFB_LayoutData.MAX_Z - DFB_LayoutData.MIN_Z;
		vector mid = m_Bunker.m_Origin + Vector(DFB_LayoutData.MIN_X + lx * 0.5, (DFB_LayoutData.MIN_Y + DFB_LayoutData.MAX_Y) * 0.5, DFB_LayoutData.MIN_Z + lz * 0.5);
		AddTrigger(mid, Vector(lx + 6, DFB_LayoutData.MAX_Y - DFB_LayoutData.MIN_Y + 4, lz + 6), DFB_Config.Get().bunkerEyeAccommodation);
		if (m_Intros.Count() == 0)
			return;
		vector im = DFB_SiteData.ToVector(m_Site.intro) + Vector(23, 2, 5 + DFB_LayoutData.INTRO_PITCH * (DFB_LayoutData.INTRO_SLOTS - 1) * 0.5);
		AddTrigger(im, Vector(70, 12, DFB_LayoutData.INTRO_PITCH * DFB_LayoutData.INTRO_SLOTS), DFB_Config.Get().introEyeAccommodation);
	}

	protected void AddTrigger(vector pos, vector size, float eye)
	{
		if (!UndergroundAreaLoader.m_JsonData)
			UndergroundAreaLoader.m_JsonData = new JsonUndergroundTriggers();
		if (!UndergroundAreaLoader.m_JsonData.Triggers)
			UndergroundAreaLoader.m_JsonData.Triggers = new array<ref JsonUndergroundAreaTriggerData>;
		JsonUndergroundAreaTriggerData d = new JsonUndergroundAreaTriggerData();
		d.Position = DFB_SiteData.ToArray(pos);
		d.Orientation = DFB_SiteData.ToArray(vector.Zero);
		d.Size = DFB_SiteData.ToArray(size);
		d.EyeAccommodation = eye;
		d.InterpolationSpeed = 1;
		d.AmbientSoundSet = "";
		d.Breadcrumbs = new array<ref JsonUndergroundAreaBreadcrumb>;
		int idx = UndergroundAreaLoader.m_JsonData.Triggers.Insert(d);
		UndergroundAreaLoader.SpawnTriggerCarrierEx(idx, d);
	}

	// ------------------------------------------------------------------ update
	void Update(float dt)
	{
		m_Fast += dt;
		if (m_Fast < 0.1)
			return;
		float step = m_Fast;
		m_Fast = 0;

		m_Senses.Tick(step, m_Inside);
		m_Director.Tick(step, m_Inside);
		foreach (DFB_Intro intro : m_Intros)
			intro.Tick(step);
		TickStations(step);
		m_Tram.Tick(step);
		m_Team.Tick(step);
		m_Disaster.TickFlight(step);
		if (m_Colonel)
			m_Colonel.Tick(step);
		m_Film.Tick(step);

		m_Slow += step;
		if (m_Slow < 1)
			return;
		float sec = m_Slow;
		m_Slow = 0;

		TickPlayers();
		SendDark();
		TickBadAir(sec);
		TickHordeCue();
		TickVoices();
		m_Disaster.Tick(sec, m_Inside);
		foreach (int idx, DFB_Door door : m_Bunker.m_Doors)
			door.TickServer(sec);
		m_Loot.Tick(m_Inside);
		m_Surface.Tick(sec, m_Outside);
		TickCorpses();
		if (!DFB_Film.IsOn())
		{
			TickBoss();
			TickGarrison();
			TickReset(sec);
			TickHint(sec);
		}

		m_ItemTimer += sec;
		if (m_ItemTimer > 20 && !DFB_Film.IsOn())
		{
			m_ItemTimer = 0;
			CheckItems();
		}
		m_SaveTimer += sec;
		if (m_SaveTimer > 120)
			Save();
	}

	void Save()
	{
		m_SaveTimer = 0;
		// a film scene is not the players' progress
		if (DFB_Film.IsOn())
			return;
		string err;
		JsonFileLoader<DFB_StateData>.SaveFile(DFB_Const.FILE_STATE, m_State, err);
	}

	bool AnyoneNear(vector pos, float range)
	{
		foreach (PlayerBase p : m_All)
		{
			if (p && vector.Distance(p.GetPosition(), pos) < range)
				return true;
		}
		foreach (DFB_Brain b : m_Director.m_Brains)
		{
			if (b && b.m_Z && vector.Distance(b.m_Z.GetPosition(), pos) < range)
				return true;
		}
		return false;
	}

	void TellAll(string text)
	{
		if (DFB_Film.IsOn())
			return;
		foreach (PlayerBase p : m_Inside)
			DFB_Util.Tell(p, text);
	}

	void CueAll(int id)
	{
		foreach (PlayerBase p : m_Inside)
			DFB_Cue.Send(p, id);
	}

	void PlayersInside(array<PlayerBase> list)
	{
		foreach (PlayerBase p : m_Inside)
		{
			if (p && p.IsAlive())
				list.Insert(p);
		}
	}

	//! sound that comes from one spot, for everybody close enough to hear it
	void VoiceAt(int id, vector where, float range)
	{
		foreach (PlayerBase p : m_Inside)
		{
			if (p && vector.Distance(p.GetPosition(), where) < range)
				DFB_Cue.Send(p, id, where);
		}
	}

	//! now and then one of the hunters screams, and the Growth keeps roaring while it lives
	protected void TickVoices()
	{
		float now = g_Game.GetTickTime();
		if (m_Hulk && m_Hulk.IsAlive() && now > m_NextRoar && !m_Film.IsWaiting())
		{
			m_NextRoar = now + Math.RandomFloat(11, 19);
			VoiceAt(DFB_Cue.ROAR, m_Hulk.GetPosition() + "0 1.8 0", 110);
		}
		if (now < m_NextScream || m_Inside.Count() == 0 || m_Film.IsWaiting())
			return;
		PlayerBase prey = m_Inside.GetRandomElement();
		if (!prey)
			return;
		ZombieBase z = m_Director.AnyHunter(prey, 45);
		if (!z)
			return;
		m_NextScream = now + Math.RandomFloat(5, 14);
		VoiceAt(DFB_Cue.SCREAM, z.GetPosition() + "0 1.6 0", 90);
	}

	//! feet and voices swell up when a pack is really coming for you
	protected void TickHordeCue()
	{
		float now = g_Game.GetTickTime();
		foreach (PlayerBase p : m_Inside)
		{
			float next = 0;
			m_HordeCue.Find(p, next);
			if (now < next || m_Director.HuntersNear(p, 32) < 7)
				continue;
			DFB_Cue.Send(p, DFB_Cue.HORDE);
			m_HordeCue.Set(p, now + 9);
		}
	}

	protected void TickBadAir(float dt)
	{
		foreach (PlayerBase p : m_Inside)
		{
			bool gas = m_Disaster.GasAt(m_Bunker.AreaAt(p.GetPosition()));
			m_Surface.SetHaze(p, gas);
			if (!gas || WearsMask(p))
				continue;
			DFB_Team.Hurt(p, "Health", DFB_Config.Get().gasDamagePerSecond * dt);
			if (Math.RandomFloat01() < 0.2 && p.GetSymptomManager())
				p.GetSymptomManager().QueueUpPrimarySymptom(SymptomIDs.SYMPTOM_COUGH);
		}
	}

	// ------------------------------------------------------------------ players
	DFB_Intro IntroOf(string uid)
	{
		foreach (DFB_Intro intro : m_Intros)
		{
			if (intro.m_Uid == uid)
				return intro;
		}
		return null;
	}

	protected DFB_Intro FreeIntro()
	{
		foreach (DFB_Intro intro : m_Intros)
		{
			if (intro.IsFree())
				return intro;
		}
		return null;
	}

	vector StartPosition()
	{
		return m_Bunker.ToWorld(m_Bunker.m_Layout.m_Starts.GetRandomElement());
	}

	//! where a brand new character appears
	vector SpawnPosition(PlayerIdentity identity)
	{
		if (!identity)
			return StartPosition();
		string uid = identity.GetId();
		if (m_People.introSeen.Find(uid) < 0)
		{
			DFB_Intro intro = FreeIntro();
			if (intro)
			{
				intro.Reserve(uid);
				return intro.StartPosition();
			}
		}
		return StartPosition();
	}

	void OnNewCharacter(PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		DFB_Intro intro = IntroOf(uid);
		if (intro && !intro.m_Player)
		{
			MarkSeen(uid);
			intro.Begin(player);
			return;
		}
		MarkSeen(uid);
		if (DFB_Config.Get().keepGear > 0 && m_Gear.HasBody(uid))
		{
			m_Gear.MakeRoom(player);
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.ReturnGear, 800, false, player);
			return;
		}
		GiveStarterKit(player);
	}

	protected void ReturnGear(PlayerBase player)
	{
		// left or dead again already: the body keeps it all
		if (!player || !player.IsAlive())
			return;
		if (!m_Gear.Restore(player))
		{
			GiveStarterKit(player);
			return;
		}
		DFB_Util.GiveOrDrop(player, "BandageDressing");
		DFB_Util.GiveOrDrop(player, "WaterBottle");
	}

	void OnPlayerDied(PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		// what the intro hands out ends with it
		DFB_Intro intro = IntroOf(uid);
		if (player.m_DfbLost || (intro && intro.m_Player == player))
			m_Gear.Forget(uid);
		else
			m_Gear.OnDied(player);
	}

	//! a character loaded from the database
	void OnReturning(PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		vector pos = player.GetPosition();
		// characters from before there was an implant
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(m_Team.Supply, 3000, false, player);
		if (m_Bunker.AreaAt(pos) >= 0)
			return;
		bool known = m_People.introSeen.Find(uid) >= 0;
		// people from before the mod was installed, and people who logged out in the middle of the intro
		if (!known || InIntroSpace(pos))
		{
			MarkSeen(uid);
			if (InIntroSpace(pos))
			{
				player.RemoveAllItems();
				// the old things keep their slots for a moment
				g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.GiveStarterKit, 800, false, player);
			}
			DFB_Util.Teleport(player, StartPosition());
		}
	}

	protected bool InIntroSpace(vector pos)
	{
		if (m_Intros.Count() == 0)
			return false;
		vector d = pos - DFB_SiteData.ToVector(m_Site.intro);
		return d[0] > -20 && d[0] < 70 && d[2] > -15 && d[2] < DFB_LayoutData.INTRO_PITCH * DFB_LayoutData.INTRO_SLOTS && Math.AbsFloat(d[1]) < 12;
	}

	protected void MarkSeen(string uid)
	{
		if (uid == "" || m_People.introSeen.Find(uid) >= 0)
			return;
		m_People.introSeen.Insert(uid);
		SavePeople();
	}

	void SavePeople()
	{
		string err;
		JsonFileLoader<DFB_PlayersData>.SaveFile(DFB_Const.FILE_PLAYERS, m_People, err);
	}

	//! not in the middle of a film scene
	protected void Tip(PlayerBase player, string text)
	{
		if (!DFB_Film.IsOn())
			DFB_Util.Tell(player, text);
	}

	protected void GiveStarterKit(PlayerBase player)
	{
		if (!player || !player.IsAlive())
			return;
		// a light that leaves both hands free, or nobody could see and shoot at the same time
		EntityAI lamp = DFB_Util.Wear(player, "Headtorch_Grey");
		if (!lamp)
			lamp = DFB_Util.SpawnItem("Headtorch_Grey", player.GetPosition() + "0 0.1 0");
		if (lamp)
		{
			lamp.GetInventory().CreateAttachment("Battery9V");
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Util.LightOn, 1000, false, lamp);
		}

		EntityAI item = player.GetHumanInventory().CreateInHands("FNX45");
		if (!item)
			item = DFB_Util.SpawnItem("FNX45", player.GetPosition() + "0 0.1 0");
		Weapon_Base gun = Weapon_Base.Cast(item);
		if (gun)
		{
			gun.SpawnAttachedMagazine("Mag_FNX45_15Rnd");
			EntityAI beam = gun.GetInventory().CreateAttachment("TLRLight");
			if (beam)
				beam.GetInventory().CreateAttachment("Battery9V");
		}
		DFB_Util.GiveOrDrop(player, "Mag_FNX45_15Rnd");
		DFB_Util.GiveOrDrop(player, "Mag_FNX45_15Rnd");
		DFB_Util.GiveOrDrop(player, "AmmoBox_45ACP_25rnd");
		DFB_Util.GiveOrDrop(player, "BandageDressing");
		DFB_Util.GiveOrDrop(player, "Chemlight_White");
		DFB_Util.GiveOrDrop(player, "WaterBottle");
		// quiet, for the ones that stand alone
		DFB_Util.GiveOrDrop(player, "PipeWrench");
		m_Team.Supply(player);
		// last, so that it is the radio that lands on the floor when the pockets are full
		DFB_Util.GiveOrDrop(player, "PersonalRadio");
		DFB_Util.GiveOrDrop(player, "Battery9V");
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.Tip, 12000, false, player, "In the dark they are as blind as you are. Lights off, walk, and hold your breath (B) when one is close.");
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.Tip, 20000, false, player, "They hear you talk. Whisper, and mind that a radio speaks out loud on the other end.");
		if (!m_Team.HasImplant(player))
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.Tip, 28000, false, player, "There is an injector in your pockets. Take it in your hands and use it: it shows you your team, a map, and what moves in the dark.");
	}

	protected void TickPlayers()
	{
		foreach (DFB_QuestItem dropped : DFB_QuestItem.s_All)
		{
			if (dropped && !dropped.GetHierarchyParent())
				m_Bunker.OutOfPit(dropped);
		}
		array<Man> men = new array<Man>;
		g_Game.GetPlayers(men);
		m_All.Clear();
		m_Inside.Clear();
		m_Outside.Clear();
		foreach (Man man : men)
		{
			PlayerBase p = PlayerBase.Cast(man);
			if (!p || p.m_DfbBoss)
				continue;
			m_All.Insert(p);
			if (!p.IsAlive())
				continue;
			m_Gear.Remember(p);
			m_Bunker.OutOfPit(p);
			vector pos = p.GetPosition();
			if (m_Bunker.AreaAt(pos) >= 0)
			{
				m_Inside.Insert(p);
				m_Surface.SetGas(p, false);
				continue;
			}
			DFB_Senses.Release(p);
			DFB_Intro intro = IntroOf(DFB_Util.Uid(p));
			if (intro && intro.m_Player == p)
			{
				m_Surface.SetGas(p, false);
				m_Surface.SetHaze(p, intro.InGas());
				continue;
			}
			m_Surface.SetHaze(p, false);
			// below ground but in no room: fell out of the bunker, or stranded in the intro set
			if (pos[1] < g_Game.SurfaceY(pos[0], pos[2]) - 6)
			{
				if (!p.IsUnconscious())
					DFB_Util.Teleport(p, StartPosition());
				continue;
			}
			m_Outside.Insert(p);
			m_Surface.SetGas(p, DFB_Config.Get().gasOutside == 1);
		}
	}

	//! a new character or a lost packet gets the next one
	protected void SendDark()
	{
		m_DarkTick++;
		if (m_DarkTick < 3)
			return;
		m_DarkTick = 0;
		foreach (PlayerBase p : m_All)
		{
			if (!p || !p.IsAlive() || !p.GetIdentity())
				continue;
			float eye = -1;
			DFB_Intro intro = IntroOf(DFB_Util.Uid(p));
			if (m_Bunker.AreaAt(p.GetPosition()) >= 0)
				eye = DFB_Config.Get().bunkerEyeAccommodation;
			else if (intro && intro.m_Player == p)
				eye = DFB_Config.Get().introEyeAccommodation;
			// 1 is the setting for normal light
			if (eye >= 1)
				eye = -1;
			g_Game.RPCSingleParam(p, DFB_Const.RPC_DARK, new Param1<float>(eye), true, p.GetIdentity());
		}
	}

	void OnShot(PlayerBase shooter, bool suppressed)
	{
		float range = DFB_Config.Get().gunshotRange;
		if (suppressed)
			range = DFB_Config.Get().suppressedRange;
		else if (m_State.stage == DFB_Stage.POWER)
			range *= 0.4;		// everybody is still on pistols
		m_Director.Noise(shooter, range);
	}

	// ------------------------------------------------------------------ power
	int Capacity()
	{
		int n = 0;
		foreach (int g : m_State.generators)
		{
			if (g == 1)
				n++;
		}
		n = Math.Min(n, DFB_Config.Get().maxPoweredRooms);
		// the garrison's batteries carry one more, but they do not turn a dead turbine
		if (n > 0 && m_State.order == DFB_Order.RESERVE)
			n++;
		return n;
	}

	bool IsPowered(int room)
	{
		// tram and stops have batteries of their own: they are the only way into the mine and to the labs
		if (room == DFB_Room.TRAM)
			return true;
		return m_State.poweredRooms.Find(room) >= 0;
	}

	//! a platform has light, but its doors are as good as anywhere
	protected bool IsGuarded(int area)
	{
		int room = m_Bunker.Area(area).m_Room;
		return room != DFB_Room.TRAM && IsPowered(room);
	}

	protected void PowerChanged()
	{
		if (m_State.poweredRooms.Count() > Capacity())
			CueAll(DFB_Cue.POWERDOWN);
		// too much load for what is left: the room switched on last goes dark
		while (m_State.poweredRooms.Count() > Capacity())
		{
			int last = m_State.poweredRooms.Count() - 1;
			int lost = m_State.poweredRooms.Get(last);
			m_State.poweredRooms.RemoveOrdered(last);
			TellAll("Power failure: " + DFB_Room.Name(lost) + " has gone dark.");
		}
		Refresh();
		Save();
	}

	protected void ToggleBreaker(DFB_Station st, PlayerBase player)
	{
		DFB_Breaker field = DFB_Breaker.Cast(st);
		if (!field || !field.IsSwitch())
			return;
		int room = st.GetIndex();
		int at = m_State.poweredRooms.Find(room);
		if (at >= 0)
		{
			m_State.poweredRooms.RemoveOrdered(at);
			st.PlaySfx(DFB_Sfx.CLICK);
			PowerChanged();
			return;
		}
		if (m_State.poweredRooms.Count() >= Capacity())
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			if (Capacity() == 0)
				DFB_Util.Tell(player, "The board is dead. Something has to turn that turbine.");
			else
				DFB_Util.Tell(player, "Overload. " + Capacity().ToString() + " circuit(s) at most, cut another room first.");
			return;
		}
		m_State.poweredRooms.Insert(room);
		st.PlaySfx(DFB_Sfx.CLICK);
		PowerChanged();
	}

	void OnGeneratorHit(DFB_GeneratorBase gen, float damage)
	{
		if (!gen.IsRunning())
			return;
		gen.m_HP -= damage;
		gen.SetPercent(100 * gen.m_HP / DFB_Config.Get().generatorHealth);
		gen.PlaySfx(DFB_Sfx.BANG);
		if (gen.m_HP > 0)
			return;
		gen.PlaySfx(DFB_Sfx.SMASH);
		m_State.generators.Set(gen.GetIndex(), 2);
		PowerChanged();
	}

	void OnRepaired(Object obj)
	{
		DFB_Breach hole = DFB_Breach.Cast(obj);
		if (hole)
		{
			m_Disaster.Bolt(hole);
			Refresh();
			Save();
			return;
		}
		DFB_Door door = DFB_Door.Cast(obj);
		if (door)
		{
			door.Restore();
			door.PlaySfx(DFB_Sfx.CLICK);
			return;
		}
		DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(obj);
		if (!gen)
			return;
		gen.m_HP = DFB_Config.Get().generatorHealth;
		gen.SetPercent(100);
		if (m_State.generators.Get(gen.GetIndex()) == 2)
			m_State.generators.Set(gen.GetIndex(), 1);
		gen.PlaySfx(DFB_Sfx.OK);
		PowerChanged();
	}

	//! brings every lamp, door and machine in line with power and quest state
	void Refresh()
	{
		foreach (DFB_Lamp lamp : m_Bunker.m_Lamps)
		{
			int room = m_Bunker.Area(lamp.m_AreaIdx).m_Room;
			int glow = DFB_Glow.OFF;
			if (IsPowered(room))
				glow = DFB_Glow.LAMP;
			else if (room == DFB_Room.POWER)
			{
				glow = DFB_Glow.RED;
				if (Capacity() > 0)
					glow = DFB_Glow.LAMP;
			}
			lamp.SetGlow(glow);
		}

		foreach (int idx, DFB_Door door : m_Bunker.m_Doors)
		{
			DFB_PortalDef p = m_Bunker.m_Layout.m_Portals.Get(idx);
			door.SetProtected(p.m_Kind == DFB_PortalKind.TRAM || IsGuarded(p.m_A) || IsGuarded(p.m_B));
		}

		foreach (DFB_Station st : m_Bunker.m_Stations)
			RefreshStation(st);
	}

	protected void Set(DFB_Station st, int state, int glow)
	{
		st.SetState(state);
		st.SetGlow(glow);
	}

	protected void RefreshStation(DFB_Station st)
	{
		int i = st.GetIndex();
		int stage = m_State.stage;
		bool lab = IsPowered(DFB_Room.LAB);
		switch (st.Kind())
		{
			case DFB_StationKind.GENERATOR:
			{
				int g = m_State.generators.Get(i);
				if (g == 0)
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				else if (g == 1)
					Set(st, DFB_StationState.BUSY, DFB_Glow.GREEN);
				else
					Set(st, DFB_StationState.BROKEN, DFB_Glow.RED);
				break;
			}
			case DFB_StationKind.BREAKER:
			{
				int used = m_State.poweredRooms.Count();
				st.SetPercent(used * 10 + Capacity());
				bool on = IsPowered(i);
				if (i == DFB_Room.POWER)
					on = Capacity() > 0;
				else if (i >= DFB_Breaker.LAMPS)
				{
					// green: in use, amber: free, dark: no generator for it
					on = i - DFB_Breaker.LAMPS < used;
					if (i - DFB_Breaker.LAMPS >= Capacity())
					{
						Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
						break;
					}
				}
				if (on)
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				else if (Capacity() > 0)
					Set(st, DFB_StationState.IDLE, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.CONSOLE:
			{
				if (!IsPowered(DFB_Room.SECURITY))
				{
					// the override starts over when the power goes
					st.m_Timer = 0;
					st.SetPercent(0);
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				}
				else if (stage != DFB_Stage.OVERRIDE)
					Set(st, DFB_StationState.IDLE, DFB_Glow.SCREEN);
				else if (st.m_Timer > 0)
					Set(st, DFB_StationState.BUSY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.READY, DFB_Glow.SCREEN);
				break;
			}
			case DFB_StationKind.CENTRIFUGE:
			{
				RefreshMachine(st, IsPowered(DFB_Room.MEDICAL), stage == DFB_Stage.SAMPLE);
				break;
			}
			case DFB_StationKind.ENCODER:
			{
				RefreshMachine(st, IsPowered(DFB_Room.WORKSHOP), stage == DFB_Stage.KEYCARD);
				break;
			}
			case DFB_StationKind.READER:
			{
				if (stage > DFB_Stage.READER)
					Set(st, DFB_StationState.BUSY, DFB_Glow.GREEN);
				else if (lab && IsPowered(DFB_Room.SECURITY))
					Set(st, DFB_StationState.READY, DFB_Glow.SCREEN);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.RED);
				break;
			}
			case DFB_StationKind.VALVE:
			{
				if (m_State.valves.Get(i) == 1)
					Set(st, DFB_StationState.IDLE, DFB_Glow.GREEN);
				else if (stage == DFB_Stage.PURGE && lab)
					Set(st, DFB_StationState.READY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.INCINERATOR:
			{
				RefreshMachine(st, lab, stage == DFB_Stage.BOSS);
				break;
			}
			case DFB_StationKind.LOCKER:
			case DFB_StationKind.EXIT:
			{
				if (st.Kind() == DFB_StationKind.LOCKER && i >= DFB_Locker.RADIATION)
				{
					if (stage == DFB_Stage.ROOF || stage == DFB_Stage.BREACH)
						Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
					else
						Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
					break;
				}
				if (stage >= DFB_Stage.ESCAPE)
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.RADIO:
			{
				if (!IsPowered(DFB_Room.COMMON))
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				else if (stage == DFB_Stage.SIGNAL)
					Set(st, DFB_StationState.READY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.GREEN);
				break;
			}
			case DFB_StationKind.ROOF:
			{
				if (stage > DFB_Stage.ROOF)
					Set(st, DFB_StationState.BUSY, DFB_Glow.OFF);
				else if (m_Disaster.IsInbound())
					Set(st, DFB_StationState.BUSY, DFB_Glow.RED);
				else if (stage == DFB_Stage.ROOF && IsPowered(DFB_Room.COMMON) && IsPowered(DFB_Room.SECURITY))
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.BREACH:
			{
				int patch = m_State.patches.Get(i);
				if (patch == DFB_Disaster.OPEN)
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				else if (patch == DFB_Disaster.PLATED)
					Set(st, DFB_StationState.BUSY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.READY, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.MASKS:
			{
				if (stage >= DFB_Stage.ROOF)
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.VENT:
			{
				if (!IsPowered(DFB_Room.COMMON) || !IsPowered(DFB_Room.WORKSHOP))
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				else if (st.m_Timer > 0)
					Set(st, DFB_StationState.BUSY, DFB_Glow.RED);
				else if (VentReady())
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.RED);
				break;
			}
			case DFB_StationKind.CASK:
			{
				if (m_State.canister == 1)
					Set(st, DFB_StationState.IDLE, DFB_Glow.GREEN);
				else if (IsPowered(DFB_Room.TURBINE))
					Set(st, DFB_StationState.READY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.COMMAND:
			{
				if (stage > DFB_Stage.ORDERS && m_State.order == i + 1)
					Set(st, DFB_StationState.BUSY, DFB_Glow.GREEN);
				else if (stage > DFB_Stage.ORDERS)
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				else if (!IsPowered(DFB_Room.ARMORY))
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				else if (stage == DFB_Stage.ORDERS)
					Set(st, DFB_StationState.READY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.SCREEN);
				break;
			}
			case DFB_StationKind.NVG:
			{
				if (IsPowered(DFB_Room.ARMORY))
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.CELL:
			{
				if (m_State.colonel != 0)
					Set(st, DFB_StationState.IDLE, DFB_Glow.GREEN);
				else if (m_CellTimer > 0)
					Set(st, DFB_StationState.BUSY, DFB_Glow.RED);
				else if (stage >= DFB_Stage.ORDERS && IsPowered(DFB_Room.ARMORY))
					Set(st, DFB_StationState.READY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.DOSSIER:
			{
				Set(st, DFB_StationState.READY, DFB_Glow.SCREEN);
				break;
			}
			case DFB_StationKind.DIVELOCKER:
			{
				Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				break;
			}
			case DFB_StationKind.COMPRESSOR:
			{
				if (lab)
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				break;
			}
			case DFB_StationKind.FLOODGATE:
			{
				if (stage == DFB_Stage.DIVE)
					Set(st, DFB_StationState.READY, DFB_Glow.RED);
				else
					Set(st, DFB_StationState.IDLE, DFB_Glow.GREEN);
				break;
			}
			case DFB_StationKind.TRAM:
			{
				if (!m_Tram || m_Tram.IsMoving())
					Set(st, DFB_StationState.BUSY, DFB_Glow.RED);
				else if (i % DFB_Rail.CALL == m_Tram.Stop())
					Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
				else
					Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
				break;
			}
		}
	}

	protected void RefreshMachine(DFB_Station st, bool powered, bool wanted)
	{
		if (!powered)
			Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
		else if (st.m_Timer > 0)
			Set(st, DFB_StationState.BUSY, DFB_Glow.RED);
		else if (wanted)
			Set(st, DFB_StationState.READY, DFB_Glow.GREEN);
		else
			Set(st, DFB_StationState.IDLE, DFB_Glow.OFF);
	}

	// ------------------------------------------------------------------ quest
	protected void SetStage(int stage)
	{
		m_State.stage = stage;
		m_HintTimer = 0;
		ApplyStage();
		Save();
		Announce(stage);
	}

	//! what everybody hears and reads when the quest moves on
	protected void Announce(int stage)
	{
		switch (stage)
		{
			case DFB_Stage.SIGNAL:
				CueAll(DFB_Cue.RADIO);
				TellAll("Static on every speaker: \"Any station, this is Raven Two-One...\" Answer them. The radio is in the map room.");
				break;
			case DFB_Stage.ROOF:
				CueAll(DFB_Cue.ANSWER);
				TellAll("Raven Two-One: \"You're alive down there? Get that roof open, and we'll come get you.\" The helipad roof needs Commons and Security powered.");
				break;
			case DFB_Stage.KEYCARD:
				CueAll(DFB_Cue.CHIME);
				TellAll("The air clears. Nobody else is coming. The way out is through the labs.");
				break;
			case DFB_Stage.ORDERS:
				CueAll(DFB_Cue.ALARM);
				TellAll("The card works, but the shaft is locked from the garrison's command post. The colonel wears the key, and his own men have locked him into the test chamber at the end of the shooting range. Whoever opens it should have something to hide behind. The key turns once, for one of three orders. Choose well.");
				break;
			case DFB_Stage.DIVE:
				CueAll(DFB_Cue.CHIME);
				TellAll("The shaft is open. The flood door at the bottom only opens from the lab side. Somebody has to go round, through the water. There are suits and tanks at the dock.");
				break;
			case DFB_Stage.PURGE:
				CueAll(DFB_Cue.HOWL);
				TellAll("The flood door is open. The labs are behind it.");
				break;
			case DFB_Stage.BOSS:
				CueAll(DFB_Cue.ALARM);
				break;
			case DFB_Stage.ESCAPE:
				CueAll(DFB_Cue.FINALE);
				break;
			case DFB_Stage.SAMPLE:
			case DFB_Stage.READER:
				CueAll(DFB_Cue.CHIME);
				break;
		}
	}

	//! the helicopter has hit: every breaker is out and one generator is wrecked
	void OnImpact()
	{
		for (int i = 0; i < 3; i++)
			m_State.patches.Set(i, DFB_Disaster.OPEN);
		m_State.canister = 0;
		m_State.poweredRooms.Clear();
		for (int k = 2; k >= 0; k--)
		{
			if (m_State.generators.Get(k) != 1)
				continue;
			m_State.generators.Set(k, 2);
			DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(m_Bunker.Station(DFB_StationKind.GENERATOR, k));
			if (gen)
			{
				gen.m_HP = 0;
				gen.SetPercent(0);
				gen.PlaySfx(DFB_Sfx.SMASH);
			}
			break;
		}
		SetStage(DFB_Stage.BREACH);
		TellAll("The helicopter came through the roof. Three ruptures, gas, no power, and something hot in the wreck. Steel plates, a wrench, and gas masks from the red cross boxes: barracks, tram stops, power station, turbine hall, mine.");
	}

	// ------------------------------------------------------------------ guidance
	//! nobody gets anywhere for a while: say again what comes next
	protected void TickHint(float dt)
	{
		float after = DFB_Config.Get().hintMinutes * 60;
		if (after <= 0 || m_Inside.Count() == 0 || m_State.escaped == 1)
			return;
		m_HintTimer += dt;
		if (m_HintTimer < after)
			return;
		m_HintTimer = 0;
		TellAll(NextStep());
	}

	protected string Lacking(int roomA, int roomB = -1)
	{
		string text = "";
		if (!IsPowered(roomA))
			text = DFB_Room.Name(roomA);
		if (roomB >= 0 && !IsPowered(roomB))
		{
			if (text != "")
				text += " and ";
			text += DFB_Room.Name(roomB);
		}
		if (text != "")
			text = " No power yet: " + text + ".";
		return text;
	}

	//! "!quest": the next thing to do, and where
	string NextStep()
	{
		string tail = "";
		switch (m_State.stage)
		{
			case DFB_Stage.POWER:
				if (DFB_QuestItem.Exists("DFB_TurbineRotor"))
					return "NEXT: carry the rotor to the end of the walkway in the turbine hall and seat it.";
				return "NEXT: build a rotor for the turbine. The shaft is in the workshop, the storage or the old mine. The blades are in the canteen, the chapel or the farm. Combine them. Mine and farm: take the tram.";
			case DFB_Stage.OVERRIDE:
				return "NEXT: give Security power on the touch screen in the power station, start the lockdown console in there and hold the room." + Lacking(DFB_Room.SECURITY);
			case DFB_Stage.SAMPLE:
				return "NEXT: find the empty vial in Medical, crouch at a dead infected and take a sample, then spin it in the centrifuge in Medical." + Lacking(DFB_Room.MEDICAL);
			case DFB_Stage.SIGNAL:
				return "NEXT: fit a radio tube into the radio in the map room. One lies in the school, in Security or in the shrine. Shrine: take the tram to the Old Mine." + Lacking(DFB_Room.COMMON);
			case DFB_Stage.ROOF:
				return "NEXT: take the tram to the Old Mine and open the helipad roof with the switch on the pad. Take a gas mask from a red cross box first, everybody. Then get out of the yellow circle." + Lacking(DFB_Room.COMMON, DFB_Room.SECURITY);
			case DFB_Stage.BREACH:
				return BreachStep();
			case DFB_Stage.KEYCARD:
				return "NEXT: combine the blank keycard from Security with the biomarker from Medical, and encode it at the machine in the workshop." + Lacking(DFB_Room.WORKSHOP);
			case DFB_Stage.ORDERS:
				tail = Lacking(DFB_Room.ARMORY);
				if (DFB_QuestItem.Exists("DFB_CommandKey"))
					return "NEXT: turn the colonel's key in the command post. ONE of three consoles: reserve power, lockdown or the arms locker." + tail;
				if (m_State.colonel == 2)
					return "NEXT: the colonel is loose. Stay behind cover, move when he has fired, and take the key from him.";
				if (m_State.colonel == 1)
					return "NEXT: the colonel's key lies at the panel of his chamber, at the end of the shooting range. It belongs in the command post." + tail;
				return "NEXT: the colonel has the key to the command post. He is locked into the test chamber at the end of the shooting range, in the garrison. Get ready, then open it at the panel." + tail;
			case DFB_Stage.READER:
				return "NEXT: take the tram to the Labs and use the encoded card at the door behind the platform." + Lacking(DFB_Room.LAB, DFB_Room.SECURITY);
			case DFB_Stage.DIVE:
				return "NEXT: one of you takes a suit and a tank at the dive dock, walks through the flooded cave to Lab A and pulls the lever of the flood door. About 110 seconds the straight way, a tank lasts " + Math.Round(DFB_Config.Get().tankSeconds).ToString() + ".";
			case DFB_Stage.PURGE:
				return "NEXT: open the three purge valves in Lab A. Something comes out with every one." + Lacking(DFB_Room.LAB);
			case DFB_Stage.BOSS:
				if (DFB_QuestItem.Exists("DFB_FleshCore"))
					return "NEXT: burn its core in the incinerator in Lab B." + Lacking(DFB_Room.LAB);
				return "NEXT: kill what lives in Lab B, and take its core.";
			case DFB_Stage.ESCAPE:
				return "NEXT: use an NBC locker behind Lab B, it puts the suit on you. Then leave through the exit hatch.";
		}
		return "";
	}

	protected string BreachStep()
	{
		int plates = m_Disaster.Missing();
		int bolts = -plates;
		foreach (int p : m_State.patches)
		{
			if (p != DFB_Disaster.BOLTED)
				bolts++;
		}
		if (plates > 0)
			return "NEXT: close the ruptures on the helipad (tram to the Old Mine), in the tunnel and at the Works stop. " + plates.ToString() + " still need a steel plate. Those are in the turbine hall, the workshop and the storage. Then bolt each one with a wrench or a hammer.";
		if (bolts > 0)
			return "NEXT: " + bolts.ToString() + " steel plate(s) still have to be bolted down with a wrench or a hammer.";
		if (m_State.canister == 0)
			return "NEXT: put on a radiation suit (old mine, turbine hall or Hearth stop) and carry the cracked canister from the wreck to the lead cask in the turbine hall. Have the tram waiting at the Old Mine. Whoever has no suit stays 5 m away." + Lacking(DFB_Room.TURBINE);
		return "NEXT: start the ventilation in the pump room, and keep the power on until the air is clean." + Lacking(DFB_Room.COMMON, DFB_Room.WORKSHOP);
	}

	protected bool VentReady()
	{
		return m_State.stage == DFB_Stage.BREACH && m_State.canister == 1 && m_Disaster.AllClosed();
	}

	protected void UseVent(DFB_Station st, PlayerBase player)
	{
		if (st.GetState() == DFB_StationState.READY)
		{
			StartMachine(st, DFB_Config.Get().ventSeconds);
			CueAll(DFB_Cue.POWERUP);
			TellAll("The fans are turning. Keep Commons and Workshop powered until the air is clean.");
			m_Director.Surge(st.m_AreaIdx, 8);
			return;
		}
		st.PlaySfx(DFB_Sfx.BUZZ);
		if (m_State.stage != DFB_Stage.BREACH)
			DFB_Util.Tell(player, "The air is as good as it gets.");
		else if (!m_Disaster.AllClosed())
			DFB_Util.Tell(player, "Pointless while the ruptures are open.");
		else if (m_State.canister == 0)
			DFB_Util.Tell(player, "That would blow the canister's dust through every room. Seal it in the cask in the turbine hall first.");
		else
			DFB_Util.Tell(player, "The fans need Commons and Workshop powered at the same time.");
	}

	protected void UseRoof(DFB_Station st, PlayerBase player)
	{
		if (st.GetState() == DFB_StationState.READY)
		{
			m_Disaster.CallIn();
			Refresh();
			return;
		}
		st.PlaySfx(DFB_Sfx.BUZZ);
		if (m_State.stage < DFB_Stage.ROOF)
			DFB_Util.Tell(player, "Interlocked. Nobody is expected.");
		else
			DFB_Util.Tell(player, "The roof needs Commons and Security powered at the same time.");
	}

	protected void TakeMask(DFB_Station st, PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		float now = g_Game.GetTickTime();
		float last = -1000;
		m_MaskTaken.Find(uid, last);
		// as often as you lose it, but not one for the pocket
		if (CarriesMask(player) || now - last < 30)
		{
			DFB_Util.Tell(player, "You have a mask. Put it on before you go into the gas.");
			st.PlaySfx(DFB_Sfx.BUZZ);
			return;
		}
		m_MaskTaken.Set(uid, now);
		st.PlaySfx(DFB_Sfx.CLICK);
		ItemBase mask = DFB_Util.SpawnItem("GP5GasMask", st.OutputPosition());
		if (mask)
			mask.GetInventory().CreateAttachment("GasMask_Filter");
	}

	//! doors that belong to the quest
	protected void ApplyStage()
	{
		foreach (int idx, DFB_Door door : m_Bunker.m_Doors)
		{
			int needed = -1;
			switch (m_Bunker.m_Layout.m_Portals.Get(idx).m_Kind)
			{
				case DFB_PortalKind.AIRLOCK: needed = DFB_Stage.DIVE; break;
				case DFB_PortalKind.FLOODGATE: needed = DFB_Stage.PURGE; break;
				case DFB_PortalKind.CONTAINMENT: needed = DFB_Stage.BOSS; break;
				case DFB_PortalKind.DECON: needed = DFB_Stage.ESCAPE; break;
			}
			if (needed < 0)
				continue;
			if (m_State.stage < needed)
				door.SetSealed(true);
			else if (!door.IsPassable())
				door.ForceOpen();
		}
		m_Disaster.Sync(m_State.stage);
		foreach (DFB_Station st : m_Bunker.m_Stations)
		{
			DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(st);
			if (!gen || gen.m_HP > 0)
				continue;
			int g = m_State.generators.Get(gen.GetIndex());
			if (g == 1)
			{
				gen.m_HP = DFB_Config.Get().generatorHealth;
				gen.SetPercent(100);
			}
		}
		Refresh();
	}

	protected DFB_Door DoorOfKind(int kind)
	{
		foreach (int idx, DFB_Door door : m_Bunker.m_Doors)
		{
			if (m_Bunker.m_Layout.m_Portals.Get(idx).m_Kind == kind)
				return door;
		}
		return null;
	}

	//! bare hands on a machine
	void OnUse(DFB_Station st, PlayerBase player)
	{
		if (!st || !player || st.UseText(player) == "")
			return;
		if (st == m_Hatch)
		{
			DFB_Util.Teleport(player, StartPosition());
			return;
		}
		switch (st.Kind())
		{
			case DFB_StationKind.BREAKER:
				ToggleBreaker(st, player);
				break;
			case DFB_StationKind.CONSOLE:
				st.m_Timer = DFB_Config.Get().overrideSeconds;
				st.m_Duration = st.m_Timer;
				m_SurgeStep = 0;
				CueAll(DFB_Cue.ALARM);
				TellAll("Lockdown override running. Keep the power on Security.");
				Refresh();
				break;
			case DFB_StationKind.VALVE:
				UseValve(st);
				break;
			case DFB_StationKind.LOCKER:
				TakeSuit(st, player);
				break;
			case DFB_StationKind.EXIT:
				Leave(st, player);
				break;
			case DFB_StationKind.ROOF:
				UseRoof(st, player);
				break;
			case DFB_StationKind.VENT:
				UseVent(st, player);
				break;
			case DFB_StationKind.MASKS:
				TakeMask(st, player);
				break;
			case DFB_StationKind.NVG:
				TakeEye(st, player);
				break;
			case DFB_StationKind.CELL:
				OpenCell(st, player);
				break;
			case DFB_StationKind.DOSSIER:
			{
				array<string> names = new array<string>;
				if (st.GetIndex() == 7)
				{
					foreach (PlayerBase subject : m_All)
					{
						if (subject.GetIdentity())
							names.Insert(subject.GetIdentity().GetName());
					}
				}
				DFB_Paper.Send(player, st.GetIndex(), names);
				break;
			}
			case DFB_StationKind.DIVELOCKER:
				TakeDiveGear(st, player);
				break;
			case DFB_StationKind.COMPRESSOR:
				FillTanks(st, player);
				break;
			case DFB_StationKind.FLOODGATE:
				if (st.GetState() == DFB_StationState.READY)
				{
					st.PlaySfx(DFB_Sfx.OK);
					SetStage(DFB_Stage.PURGE);
				}
				break;
			case DFB_StationKind.TRAM:
				m_Tram.Press(st, player);
				break;
		}
	}

	//! an item goes into a machine. Returns true when the machine keeps it.
	bool OnInsert(DFB_Station st, PlayerBase player, ItemBase item)
	{
		switch (st.Kind())
		{
			case DFB_StationKind.GENERATOR:
			{
				DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(st);
				gen.m_HP = DFB_Config.Get().generatorHealth;
				gen.SetPercent(100);
				m_State.generators.Set(gen.GetIndex(), 1);
				gen.PlaySfx(DFB_Sfx.OK);
				CueAll(DFB_Cue.POWERUP);
				if (gen.GetIndex() == 0 && m_State.stage == DFB_Stage.POWER)
					SetStage(DFB_Stage.OVERRIDE);
				PowerChanged();
				m_Director.Noise(player, 60);
				return true;
			}
			case DFB_StationKind.CENTRIFUGE:
				return StartMachine(st, DFB_Config.Get().centrifugeSeconds);
			case DFB_StationKind.ENCODER:
				return StartMachine(st, DFB_Config.Get().encoderSeconds);
			case DFB_StationKind.INCINERATOR:
				return StartMachine(st, 12);
			case DFB_StationKind.RADIO:
			{
				if (m_State.stage != DFB_Stage.SIGNAL || st.GetState() != DFB_StationState.READY)
				{
					st.PlaySfx(DFB_Sfx.BUZZ);
					DFB_Util.Tell(player, "Dead. The map room is on the Commons circuit.");
					return false;
				}
				st.PlaySfx(DFB_Sfx.OK);
				SetStage(DFB_Stage.ROOF);
				return true;
			}
			case DFB_StationKind.CASK:
			{
				if (st.GetState() != DFB_StationState.READY)
				{
					st.PlaySfx(DFB_Sfx.BUZZ);
					DFB_Util.Tell(player, "The lid will not move without power in the Turbine Hall. Do not stand there holding that.");
					return false;
				}
				m_State.canister = 1;
				st.PlaySfx(DFB_Sfx.OK);
				CueAll(DFB_Cue.CHIME);
				TellAll("The canister is sealed.");
				Refresh();
				Save();
				return true;
			}
			case DFB_StationKind.BREACH:
			{
				if (st.GetState() != DFB_StationState.IDLE)
					return false;
				m_Disaster.Plate(st);
				Refresh();
				Save();
				return true;
			}
			case DFB_StationKind.READER:
			{
				if (st.GetState() != DFB_StationState.READY)
				{
					st.PlaySfx(DFB_Sfx.BUZZ);
					DFB_Util.Tell(player, "No response. The lock needs Labs and Security powered at the same time.");
					return false;
				}
				st.PlaySfx(DFB_Sfx.OK);
				SetStage(DFB_Stage.DIVE);
				return true;
			}
			case DFB_StationKind.COMMAND:
			{
				if (st.GetState() != DFB_StationState.READY)
				{
					st.PlaySfx(DFB_Sfx.BUZZ);
					DFB_Util.Tell(player, "The board is dark. The garrison hangs on the Armory circuit.");
					return false;
				}
				st.PlaySfx(DFB_Sfx.OK);
				GiveOrder(st);
				SetStage(DFB_Stage.READER);
				CueAll(DFB_Cue.HOWL);
				m_Director.Surge(st.m_AreaIdx, 9);
				return true;
			}
		}
		return false;
	}

	//! the key turns once: what it was turned for stays until the quest starts over
	protected void GiveOrder(DFB_Station st)
	{
		m_State.order = st.GetIndex() + 1;
		switch (m_State.order)
		{
			case DFB_Order.RESERVE:
				TellAll("The shaft is released, and the garrison's batteries are on the grid: one more room can have power. Everything in here heard the siren.");
				PowerChanged();
				break;
			case DFB_Order.LOCKDOWN:
				TellAll("The shaft is released, and the bulkheads come down: half as many infected will find their way into the halls. The ones in here heard the siren.");
				break;
			case DFB_Order.ARMS:
				TellAll("The shaft is released, and the arms locker is open: a grenade launcher and grenades, on the floor in front of it. Everything in here heard the siren.");
				Arms(st);
				break;
		}
	}

	protected void Arms(DFB_Station st)
	{
		array<PlayerBase> team = new array<PlayerBase>;
		PlayersInside(team);
		array<string> things = {"M79"};
		int people = Math.Clamp(team.Count(), 1, 8);
		for (int i = 0; i < people; i++)
		{
			things.Insert("Ammo_40mm_Explosive");
			things.Insert("Ammo_40mm_Explosive");
			things.Insert("M67Grenade");
			things.Insert("M67Grenade");
		}
		if (people > 3)
			things.Insert("M79");
		foreach (string thing : things)
			DFB_Util.SpawnItem(thing, st.OutputPosition() + Vector(Math.RandomFloat(-0.5, 0.5), 0.05, Math.RandomFloat(-0.4, 0.4)));
	}

	protected bool StartMachine(DFB_Station st, float seconds)
	{
		if (st.GetState() != DFB_StationState.READY)
			return false;
		st.m_Timer = seconds;
		st.m_Duration = seconds;
		st.PlaySfx(DFB_Sfx.CLICK);
		RefreshStation(st);
		return true;
	}

	protected void TickStations(float dt)
	{
		foreach (DFB_Station st : m_Bunker.m_Stations)
		{
			// without power the timer simply stands still
			if (!st || st.m_Timer <= 0 || st.GetState() != DFB_StationState.BUSY || st.Kind() == DFB_StationKind.GENERATOR)
				continue;
			st.m_Timer -= dt;
			float done = 1 - st.m_Timer / st.m_Duration;
			st.SetPercent(done * 100);
			if (st.Kind() == DFB_StationKind.CONSOLE && done * 3 >= m_SurgeStep)
			{
				m_SurgeStep++;
				if (st.m_Timer > 0)
				{
					m_Director.Surge(st.m_AreaIdx, 9);
					CueAll(DFB_Cue.HOWL);
				}
			}
			if (st.m_Timer <= 0)
			{
				st.m_Timer = 0;
				st.SetPercent(0);
				Finished(st);
				break;
			}
		}
	}

	protected void Finished(DFB_Station st)
	{
		st.PlaySfx(DFB_Sfx.OK);
		switch (st.Kind())
		{
			case DFB_StationKind.CONSOLE:
				DFB_Util.SpawnItem("DFB_KeycardBlank", st.OutputPosition());
				SetStage(DFB_Stage.SAMPLE);
				break;
			case DFB_StationKind.CENTRIFUGE:
				DFB_Util.SpawnItem("DFB_BioMarker", st.OutputPosition());
				// a second sample may finish late and must not turn the quest back
				if (m_State.stage == DFB_Stage.SAMPLE)
					SetStage(DFB_Stage.SIGNAL);
				else
					Refresh();
				break;
			case DFB_StationKind.ENCODER:
				DFB_Util.SpawnItem("DFB_LabKeycard", st.OutputPosition());
				SetStage(DFB_Stage.ORDERS);
				break;
			case DFB_StationKind.VENT:
				SetStage(DFB_Stage.KEYCARD);
				break;
			case DFB_StationKind.INCINERATOR:
				SetStage(DFB_Stage.ESCAPE);
				TellAll("The growth is screaming. Decontamination has unlocked.");
				break;
		}
	}

	protected void UseValve(DFB_Station st)
	{
		if (st.GetState() != DFB_StationState.READY)
			return;
		m_State.valves.Set(st.GetIndex(), 1);
		st.PlaySfx(DFB_Sfx.CLICK);
		m_Director.Release("DFB_ProtoZombie", st.m_AreaIdx, m_Director.Scaled(DFB_Config.Get().protoPerValve));
		int open = 0;
		foreach (int v : m_State.valves)
			open += v;
		if (open >= 3)
		{
			SetStage(DFB_Stage.BOSS);
			SpawnHulk();
			return;
		}
		Refresh();
		Save();
	}

	protected int LabArea()
	{
		return m_Bunker.m_Layout.AreaIndex("labb");
	}

	protected void SpawnHulk()
	{
		DFB_SpawnJob job = new DFB_SpawnJob();
		job.m_Type = "DFB_Hulk";
		job.m_Pos = m_Bunker.m_Layout.m_Areas.Get(LabArea()).FloorCenter() + "4 0.05 0";
		if (!m_Bunker.m_Nav.Free(job.m_Pos))
			job.m_Pos = m_Bunker.FreePoint(LabArea(), 3);
		job.m_Target = m_Director.NearestPlayer(job.m_Pos);
		m_Hulk = m_Director.Spawn(job);
		m_HulkFor = Math.Max(m_Director.Fighters(), 1);
		if (m_Hulk)
			m_Hulk.DfbSetPool(DFB_Config.Get().hulkHealth * m_Director.BossScale());
		DFB_Door gate = DoorOfKind(DFB_PortalKind.CONTAINMENT);
		if (gate)
			gate.PlaySfx(DFB_Sfx.ROAR);
	}

	//! after a restart in the middle of the fight the boss has to come back
	protected void TickBoss()
	{
		if (m_State.stage == DFB_Stage.BOSS && m_Hulk && m_Hulk.IsAlive() && m_Director.Fighters() > m_HulkFor)
		{
			// somebody joined the fight: it gets the share that belongs to them
			int more = m_Director.Fighters() - m_HulkFor;
			m_HulkFor += more;
			m_Hulk.DfbAddPool(DFB_Config.Get().hulkHealth * DFB_Config.Get().bossPerPlayer * more);
		}
		if (m_State.stage != DFB_Stage.BOSS || m_Hulk || DFB_QuestItem.Exists("DFB_FleshCore"))
			return;
		DFB_Station burner = m_Bunker.Station(DFB_StationKind.INCINERATOR, 0);
		if (burner && burner.m_Timer > 0)
			return;
		vector lab = m_Bunker.m_Layout.m_Areas.Get(LabArea()).FloorCenter();
		if (m_Director.NearestPlayerDistance(lab) < 60)
			SpawnHulk();
	}

	//! the colonel on his rounds, and the ones that drowned in the cave
	protected void TickGarrison()
	{
		int i;
		TickColonel();
		if (m_State.stage < DFB_Stage.DIVE)
			return;
		array<int> cave = new array<int>;
		int swimmers = 0;
		for (i = 0; i < m_Bunker.m_Layout.m_Areas.Count(); i++)
		{
			if (!m_Bunker.Area(i).IsWet())
				continue;
			swimmers += m_Director.m_Count.Get(i);
			if (!m_Bunker.Area(i).m_Sloped)
				cave.Insert(i);
		}
		if (swimmers >= DFB_Config.Get().drownedZombies || cave.Count() == 0)
			return;
		int where = cave.GetRandomElement();
		vector spot = m_Bunker.FreePoint(where, 0.8);
		float far = m_Director.NearestPlayerDistance(spot);
		if (far < 18 || far > 90)
			return;
		DFB_SpawnJob drowned = new DFB_SpawnJob();
		drowned.m_Type = DFB_Config.Get().garrisonZombies.GetRandomElement();
		drowned.m_Pos = spot;
		drowned.m_Stay = true;
		drowned.m_MaxSpeed = 1;
		m_Director.Spawn(drowned);
	}

	protected void TakeEye(DFB_Station st, PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		if (st.GetState() != DFB_StationState.READY || m_State.goggled.Find(uid) >= 0)
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			if (st.GetState() != DFB_StationState.READY)
				DFB_Util.Tell(player, "Locked, and dead. The garrison hangs on the Armory circuit.");
			else
				DFB_Util.Tell(player, "ONE DOSE. NEVER TWO. You had yours.");
			return;
		}
		m_State.goggled.Insert(uid);
		st.PlaySfx(DFB_Sfx.CLICK);
		DFB_Util.GiveOrDrop(player, "DFB_NightEye");
		DFB_Util.Tell(player, "A syringe with two needles. Take it in your hands and inject it: it teaches your eyes to work without light.");
		Save();
	}

	// ------------------------------------------------------------------ the colonel
	protected vector ColonelHome(float ahead)
	{
		int range = m_Bunker.m_Layout.AreaIndex("range");
		float rad = DFB_LayoutData.CELL_YAW * Math.DEG2RAD;
		float x = DFB_LayoutData.CELL_X + Math.Sin(rad) * ahead;
		float z = DFB_LayoutData.CELL_Z + Math.Cos(rad) * ahead;
		return Vector(x, m_Bunker.Area(range).FloorY(x, z) + 0.05, z);
	}

	//! where the sonar finds him, zero when there is nobody
	vector ColonelAt()
	{
		if (m_Colonel && m_Colonel.m_Man && !m_Colonel.m_Dead)
			return m_Colonel.m_Man.GetPosition();
		return vector.Zero;
	}

	void PlayersInside(array<PlayerBase> people)
	{
		foreach (PlayerBase p : m_Inside)
			people.Insert(p);
	}

	//! once a second: the door of the chamber, and somebody behind it as soon as the quest needs him
	protected void TickColonel()
	{
		if (m_State.colonel == 0 && !m_CellDoor)
			m_CellDoor = m_Bunker.Place("DFB_Celldoor", ColonelHome(0), DFB_LayoutData.CELL_YAW);
		else if (m_State.colonel != 0 && m_CellDoor)
		{
			g_Game.ObjectDelete(m_CellDoor);
			m_CellDoor = null;
		}
		if (m_ColonelGone > 0 && g_Game.GetTickTime() > m_ColonelGone)
			DropColonel();
		if (m_Colonel && !m_Colonel.m_Dead && !m_Colonel.Body())
			DropColonel();
		if (m_CellTimer > 0)
		{
			m_CellTimer--;
			if (m_CellTimer <= 0)
				LetOut();
			return;
		}
		if (m_Colonel || m_State.colonel == 1 || m_State.stage < DFB_Stage.ORDERS)
			return;
		if (m_Director.NearestPlayerDistance(ColonelHome(0)) > 45)
			return;
		m_Colonel = new DFB_Colonel(this);
		if (!m_Colonel.Embody(ColonelHome(-0.1), DFB_LayoutData.CELL_YAW))
		{
			m_Colonel = null;
			return;
		}
		m_Officer = m_Colonel.m_Zed;
		// the server was restarted in the middle of the fight
		if (m_State.colonel == 2)
			m_Colonel.SetLoose(ColonelHome(2.4));
	}

	protected void DropColonel()
	{
		m_ColonelGone = 0;
		m_CellTimer = 0;
		if (m_Colonel)
			m_Colonel.Remove();
		m_Colonel = null;
		m_Officer = null;
	}

	protected void OpenCell(DFB_Station st, PlayerBase player)
	{
		if (st.GetState() != DFB_StationState.READY || !m_Colonel || m_CellTimer > 0)
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			if (!IsPowered(DFB_Room.ARMORY))
				DFB_Util.Tell(player, "Dead. The garrison hangs on the Armory circuit. Behind the slit somebody breathes.");
			else
				DFB_Util.Tell(player, "The lock does not answer. Somebody looks at you through the slit, and does not blink.");
			return;
		}
		st.PlaySfx(DFB_Sfx.CLICK);
		m_CellTimer = 5;
		CueAll(DFB_Cue.ALARM);
		TellAll("The chamber on the range is opening. GET BEHIND SOMETHING. He takes aim before he fires, you can hear it.");
		Refresh();
	}

	protected void LetOut()
	{
		if (!m_Colonel || !m_Colonel.Body())
		{
			Refresh();
			return;
		}
		m_State.colonel = 2;
		if (m_CellDoor)
			g_Game.ObjectDelete(m_CellDoor);
		m_CellDoor = null;
		m_Colonel.SetLoose(ColonelHome(2.4));
		TellAll("Colonel: \"You should have read the orders on the wall.\"");
		Refresh();
		Save();
	}

	//! either body: the key, and what he has not fired
	void OnColonelDead(vector at)
	{
		m_State.colonel = 1;
		if (m_State.stage <= DFB_Stage.ORDERS && !DFB_QuestItem.Exists("DFB_CommandKey"))
			DFB_Util.SpawnItem("DFB_CommandKey", at + "0 0.3 0");
		ItemBase device = DFB_Util.SpawnItem("DFB_Leash", at + "0.4 0.3 0");
		if (device)
			device.SetQuantity(m_State.leash, false);
		TellAll("The colonel is down. Take his key. The Leash lies next to him: " + m_State.leash.ToString() + " charges, and there will never be more.");
		m_ColonelGone = g_Game.GetTickTime() + 600;
		Refresh();
		Save();
	}

	//! dressed on the spot, and a tank whenever somebody stands here without one
	protected void TakeDiveGear(DFB_Station st, PlayerBase player)
	{
		array<DFB_DiveTank> tanks = new array<DFB_DiveTank>;
		DFB_Senses.Tanks(player, tanks);
		bool suit = !DFB_Senses.WearsWetsuit(player);
		if (!suit && tanks.Count() > 0)
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			DFB_Util.Tell(player, "You have a tank. The compressor fills it.");
			return;
		}
		st.PlaySfx(DFB_Sfx.CLICK);
		if (suit)
		{
			DFB_Outfit.Change(player, DFB_Outfit.WETSUIT);
		}
		if (tanks.Count() == 0)
			DFB_Util.SpawnItem("DFB_DiveTank", st.OutputPosition());
		DFB_Util.Tell(player, "You are in the suit. What you wore lies on the floor, with everything in the pockets. The tank belongs on your shoulder or in your hands. Your light works under water, and so do their eyes.");
	}

	protected void FillTanks(DFB_Station st, PlayerBase player)
	{
		if (st.GetState() != DFB_StationState.READY)
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			DFB_Util.Tell(player, "The compressor hangs on the Labs circuit.");
			return;
		}
		array<DFB_DiveTank> tanks = new array<DFB_DiveTank>;
		DFB_Senses.Tanks(player, tanks);
		if (tanks.Count() == 0)
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			DFB_Util.Tell(player, "You have no tank with you.");
			return;
		}
		foreach (DFB_DiveTank tank : tanks)
			tank.SetQuantity(100);
		st.PlaySfx(DFB_Sfx.OK);
		m_Director.Noise(player, 14);
	}

	//! a full tank waits in every air pocket of the cave
	protected void Tanks()
	{
		foreach (DFB_SpotDef d : m_Bunker.m_Layout.m_Spots)
		{
			if (d.m_Item != "DFB_DiveTank")
				continue;
			vector pos = m_Bunker.ToWorld(d.m_Pos);
			array<Object> objects = new array<Object>;
			array<CargoBase> cargos = new array<CargoBase>;
			g_Game.GetObjectsAtPosition3D(pos, 3, objects, cargos);
			bool there = false;
			foreach (Object o : objects)
			{
				// one that lies here, or somebody who is about to take it
				if (DFB_DiveTank.Cast(o) || PlayerBase.Cast(o))
					there = true;
			}
			if (!there)
				DFB_Util.SpawnItem("DFB_DiveTank", pos + "0 0.4 0");
		}
	}

	void OnZombieDead(ZombieBase z, DFB_Instance inst)
	{
		if (z == m_Officer)
		{
			m_Officer = null;
			if (m_Colonel)
				m_Colonel.m_Dead = true;
			OnColonelDead(z.GetPosition());
		}
		if (z == m_Hulk)
		{
			vector at = z.GetPosition() + "0 0.4 0";
			DFB_Util.SpawnItem("DFB_FleshCore", at);
			m_Hulk = null;
			TellAll("It is down. Something in it is still beating.");
		}
		if (!m_Corpses.Contains(z))
			m_Corpses.Insert(z, g_Game.GetTickTime() + 240);
	}

	protected void TickCorpses()
	{
		float now = g_Game.GetTickTime();
		for (int i = m_Corpses.Count() - 1; i >= 0; i--)
		{
			ZombieBase z = m_Corpses.GetKey(i);
			if (z && now < m_Corpses.GetElement(i))
				continue;
			m_Corpses.RemoveElement(i);
			if (z)
				g_Game.ObjectDelete(z);
		}
	}

	//! the Hulk swings
	//! The game only knows the small body inside a giant. The shooter's own game has seen the bullet go into the big one.
	void OnBigHit(PlayerBase shooter, vector where, bool head, string ammo)
	{
		foreach (DFB_Brain brain : m_Director.m_Brains)
		{
			if (!brain)
				continue;
			DFB_Giant giant = DFB_Giant.Cast(brain.m_Z);
			if (!giant || !giant.IsAlive() || vector.Distance(giant.GetPosition(), where) > 3)
				continue;
			if (vector.Distance(giant.GetPosition(), shooter.GetPosition()) > 80 || !brain.CanTouch(shooter))
				return;
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(giant.BigHit, 250, false, shooter, head, ammo);
			return;
		}
	}

	void Slam(ZombieBase from, float range, float damage)
	{
		foreach (PlayerBase p : m_All)
		{
			if (!p || !p.IsAlive() || from.DfbIsTame())
				continue;
			vector to = p.GetPosition() - from.GetPosition();
			if (to.Length() > range || vector.Dot(to.Normalized(), from.GetDirection()) < 0.2)
				continue;
			if (from.m_DfbBrain && !from.m_DfbBrain.CanTouch(p))
				continue;
			DFB_Team.Hurt(p, "Health", damage);
			DFB_Team.Hurt(p, "Shock", damage);
		}
		if (!from.DfbIsTame())
			return;
		// it obeys the Leash: its own kind feel it
		foreach (DFB_Brain b : m_Director.m_Brains)
		{
			if (!b || !b.m_Z || b.m_Z == from || !b.m_Z.IsAlive() || b.Leashed())
				continue;
			vector gap = b.m_Z.GetPosition() - from.GetPosition();
			if (gap.Length() > range || vector.Dot(gap.Normalized(), from.GetDirection()) < 0.2)
				continue;
			b.m_Z.DfbBitten(from, damage * 2.5);
		}
	}

	protected void TakeSuit(DFB_Station st, PlayerBase player)
	{
		if (st.GetIndex() >= DFB_Locker.RADIATION)
		{
			TakeRadiationSuit(st, player);
			return;
		}
		if (WearsSuit(player))
		{
			DFB_Util.Tell(player, "You are wearing it. The exit hatch is on the other side of this room.");
			st.PlaySfx(DFB_Sfx.BUZZ);
			return;
		}
		st.PlaySfx(DFB_Sfx.CLICK);
		DFB_Outfit.Change(player, DFB_Outfit.NBC);
		DFB_Util.Tell(player, "You are in the suit, mask on. What you wore lies on the floor, with everything in the pockets.");
		string uid = DFB_Util.Uid(player);
		if (m_State.suited.Find(uid) < 0)
		{
			// a second filter, once
			m_State.suited.Insert(uid);
			DFB_Util.SpawnItem("GasMask_Filter", st.OutputPosition());
			Save();
		}
	}

	protected void TakeRadiationSuit(DFB_Station st, PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		if (WearsSuit(player))
		{
			DFB_Util.Tell(player, "You are wearing one already.");
			st.PlaySfx(DFB_Sfx.BUZZ);
			return;
		}
		st.PlaySfx(DFB_Sfx.CLICK);
		DFB_Outfit.Change(player, DFB_Outfit.RADIATION);
		DFB_Util.Tell(player, "Radiation suit and mask are on. Your clothes lie on the floor, with everything in the pockets. The suit does not stop teeth.");
		if (m_Tablets.Find(uid) >= 0)
			return;
		m_Tablets.Insert(uid);
		DFB_Util.SpawnItem("ChelatingTablets", st.OutputPosition());
	}

	protected bool CarriesMask(PlayerBase player)
	{
		if (WearsMask(player))
			return true;
		array<EntityAI> all = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, all);
		foreach (EntityAI e : all)
		{
			if (e && DFB_Outfit.IsMask(e.GetType()))
				return true;
		}
		return false;
	}

	bool WearsMask(PlayerBase player)
	{
		return DFB_Outfit.WearsMask(player);
	}

	bool WearsSuit(PlayerBase player)
	{
		return DFB_Outfit.WearsSuit(player);
	}

	protected void Leave(DFB_Station st, PlayerBase player)
	{
		if (!WearsSuit(player))
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			DFB_Util.Tell(player, "The air outside kills. Put on the NBC suit and the mask first.");
			return;
		}
		vector dir = m_Hatch.GetDirection();
		vector pos = m_Hatch.GetPosition() + dir * 2.4;
		pos[1] = Math.Max(g_Game.SurfaceY(pos[0], pos[2]), m_Hatch.GetPosition()[1] - 1) + 0.1;
		DFB_Util.Teleport(player, pos);
		if (m_State.escaped == 0)
		{
			m_State.escaped = 1;
			m_State.resetTimer = DFB_Config.Get().resetMinutesAfterEscape * 60;
			Save();
		}
	}

	protected void TickReset(float dt)
	{
		if (m_State.escaped == 1 && DFB_Config.Get().resetMinutesAfterEscape > 0)
		{
			m_State.resetTimer -= dt;
			// never pull the lab out from under somebody
			if (m_State.resetTimer <= 0 && !SomeoneInLab())
				ResetQuest();
		}
		else if (DFB_Config.Get().resetWhenEmpty == 1 && m_All.Count() == 0 && m_State.stage > 0)
			ResetQuest();
	}

	protected bool SomeoneInLab()
	{
		foreach (PlayerBase p : m_Inside)
		{
			int a = m_Bunker.AreaAt(p.GetPosition());
			if (a >= 0 && m_Bunker.Area(a).m_Room == DFB_Room.LAB)
				return true;
		}
		return false;
	}

	void ResetQuest()
	{
		m_State = new DFB_StateData();
		m_State.EnsureArrays();
		DFB_QuestItem.DeleteAll();
		DFB_Leash.DeleteAll();
		m_Missing.Clear();
		m_Tablets.Clear();
		ClearStage();
		m_Loot.RefillAll();
		ApplyStage();
		Save();
		TellAll("The bunker groans. Everything is dark again.");
	}

	//! nobody left standing
	void StartOver()
	{
		ResetQuest();
		m_Director.Clear();
		if (m_People.linked)
			m_People.linked.Clear();
		if (m_People.sighted)
			m_People.sighted.Clear();
		SavePeople();
	}

	//! film: the bunker as `state` says, with nobody in it
	void ShowState(DFB_StateData state)
	{
		m_State = state;
		ClearStage();
		m_Director.Clear();
		ApplyStage();
	}

	void LoadState()
	{
		string err;
		DFB_StateData state = new DFB_StateData();
		if (FileExist(DFB_Const.FILE_STATE))
			JsonFileLoader<DFB_StateData>.LoadFile(DFB_Const.FILE_STATE, state, err);
		state.EnsureArrays();
		ShowState(state);
	}

	void PowerUp(int room)
	{
		if (m_State.poweredRooms.Find(room) < 0)
			m_State.poweredRooms.Insert(room);
		Refresh();
	}

	//! a film scene: every light in the bunker goes out at once
	void PowerOut()
	{
		m_State.poweredRooms.Clear();
		CueAll(DFB_Cue.POWERDOWN);
		Refresh();
	}

	//! a film scene: the tram leaves without anybody touching the panel
	void FilmRide(int stop)
	{
		m_Tram.Go(stop);
	}

	void FilmHulk(ZombieBase hulk)
	{
		m_Hulk = hulk;
		m_NextRoar = g_Game.GetTickTime() + 100000;		// until RoarNow
	}

	void RoarNow()
	{
		m_NextRoar = 0;
	}

	//! machines, doors and creatures of the quest back to the start
	protected void ClearStage()
	{
		m_Disaster.Reset();
		// a tram on its way stops here, or it would still carry people off later
		if (m_Tram)
			m_Tram.Reset();
		if (m_Hulk)
			g_Game.ObjectDelete(m_Hulk);
		m_Hulk = null;
		DropColonel();
		foreach (DFB_Station st : m_Bunker.m_Stations)
		{
			st.m_Timer = 0;
			st.SetPercent(0);
			DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(st);
			if (gen)
				gen.m_HP = 0;
		}
		foreach (int idx, DFB_Door door : m_Bunker.m_Doors)
			door.Restore();
	}

	// ------------------------------------------------------------------ quest items
	//! parts the players still need but that exist nowhere are put back, so nobody can lock the quest by losing one
	protected void CheckItems()
	{
		int s = m_State.stage;
		if (s == DFB_Stage.POWER && !DFB_QuestItem.Exists("DFB_TurbineRotor"))
		{
			Need("DFB_TurbineShaft", true);
			Need("DFB_TurbineBlades", true);
		}
		Need("DFB_IgnitionCoil", m_State.generators.Get(1) == 0);
		Need("DFB_CableSpool", m_State.generators.Get(2) == 0);

		bool raw = DFB_QuestItem.Exists("DFB_KeycardRaw");
		DFB_Station spin = m_Bunker.Station(DFB_StationKind.CENTRIFUGE, 0);
		DFB_Station enc = m_Bunker.Station(DFB_StationKind.ENCODER, 0);
		bool encoding = enc && enc.m_Timer > 0;
		bool spinning = spin && spin.m_Timer > 0;
		if (s == DFB_Stage.SAMPLE)
			Need("DFB_SampleVial", !spinning && !DFB_QuestItem.Exists("DFB_SampleVialFull"));
		Need("DFB_RadioTube", s == DFB_Stage.SIGNAL);
		if (s == DFB_Stage.BREACH)
		{
			// one plate for every hole that has none yet
			Need("DFB_SteelPlate", true, m_Disaster.Missing());
			if (Gone("DFB_Isotope", m_State.canister == 0))
				DFB_Util.SpawnItem("DFB_Isotope", m_Disaster.PadCenter() + "-10 0.1 1");
		}
		if (s >= DFB_Stage.SAMPLE && s <= DFB_Stage.KEYCARD)
			NeedAt("DFB_KeycardBlank", !raw && !encoding, m_Bunker.Station(DFB_StationKind.CONSOLE, 0));
		if (s > DFB_Stage.SAMPLE && s <= DFB_Stage.KEYCARD)
			NeedAt("DFB_BioMarker", !raw && !encoding, spin);
		Tanks();
		if (s == DFB_Stage.READER || s == DFB_Stage.ORDERS)
			NeedAt("DFB_LabKeycard", true, enc);
		if (s == DFB_Stage.ORDERS)
			NeedAt("DFB_CommandKey", m_State.colonel == 1, m_Bunker.Station(DFB_StationKind.CELL, 0));
	}

	protected bool Gone(string type, bool needed, int amount = 1)
	{
		if (!needed || DFB_QuestItem.Count(type) >= amount)
		{
			m_Missing.Set(type, 0);
			return false;
		}
		int n = 0;
		m_Missing.Find(type, n);
		n++;
		m_Missing.Set(type, n);
		// twice in a row, because items in the middle of a swap can be gone for a moment
		return n >= 2;
	}

	protected void Need(string type, bool needed, int amount = 1)
	{
		if (!Gone(type, needed, amount))
			return;
		array<vector> spots = new array<vector>;
		foreach (DFB_SpotDef d : m_Bunker.m_Layout.m_Spots)
		{
			if (d.m_Item == type)
				spots.Insert(d.m_Pos);
		}
		if (spots.Count() > 0)
			DFB_Util.SpawnItem(type, m_Bunker.ToWorld(spots.GetRandomElement()) + "0 0.05 0");
	}

	protected void NeedAt(string type, bool needed, DFB_Station st)
	{
		if (st && Gone(type, needed))
			DFB_Util.SpawnItem(type, st.OutputPosition());
	}

	// ------------------------------------------------------------------ chat commands
	void OnChat(PlayerBase player, string text)
	{
		text.ToLower();
		text.TrimInPlace();
		if (text == "!intro")
		{
			AskIntro(player);
			return;
		}
		if (text == "!quest" || text == "!hint")
		{
			DFB_Util.Tell(player, NextStep());
			return;
		}
		if (text.IndexOf("!bunker") == 0)
			Admin(player, text);
	}

	protected void AskIntro(PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		if (!player.IsAlive() || IntroOf(uid))
			return;
		DFB_Intro intro = FreeIntro();
		if (!intro)
		{
			DFB_Util.Tell(player, "The intro is busy or switched off. Try again in a few minutes.");
			return;
		}
		float now = g_Game.GetTickTime();
		float asked = -1000;
		m_IntroAsked.Find(uid, asked);
		if (now - asked > 20)
		{
			m_IntroAsked.Set(uid, now);
			DFB_Util.Tell(player, "The intro ends with your death. Your gear is left here on the floor. Type !intro again to start.");
			return;
		}
		m_IntroAsked.Remove(uid);
		DropEverything(player);
		intro.Reserve(uid);
		intro.Begin(player, 1.5);
	}

	protected void DropEverything(PlayerBase player)
	{
		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		foreach (EntityAI item : items)
		{
			// only what sits directly on the body, the contents come along
			if (item && item != player && item.GetHierarchyParent() == player)
				player.ServerDropEntity(item);
		}
	}

	protected void Admin(PlayerBase player, string text)
	{
		string plain = "";
		if (player.GetIdentity())
			plain = player.GetIdentity().GetPlainId();
		if (!DFB_Config.IsAdmin(plain))
		{
			string trouble = DFB_Config.ReloadAdmins();
			if (!DFB_Config.IsAdmin(plain))
			{
				if (trouble == "")
					trouble = "You are not an admin. Put " + plain + " into adminSteamIds in config.json, save, and try again.";
				DFB_Util.Tell(player, trouble);
				Print("[DFB] command refused for " + plain + ": " + trouble);
				// the number in a file, to copy it from
				FileHandle asked = OpenFile(DFB_Const.FILE_ASKED, FileMode.WRITE);
				if (asked != 0)
				{
					FPrintln(asked, "\"" + plain + "\"");
					CloseFile(asked);
				}
				return;
			}
		}
		array<string> words = new array<string>;
		text.Split(" ", words);
		string cmd = "status";
		string arg = "";
		if (words.Count() > 1)
			cmd = words.Get(1);
		if (words.Count() > 2)
			arg = words.Get(2);
		if (m_Film.Command(player, cmd, arg))
			return;
		switch (cmd)
		{
			case "tp":
			{
				int area = m_Bunker.m_Layout.AreaIndex(arg);
				if (area < 0)
					DFB_Util.Teleport(player, StartPosition());
				else
					DFB_Util.Teleport(player, m_Bunker.ToWorld(m_Bunker.FreePoint(area, 1)));
				break;
			}
			case "stage":
			{
				int stage = Math.Clamp(arg.ToInt(), 0, DFB_Stage.ESCAPE);
				if (stage > DFB_Stage.POWER)
					m_State.generators.Set(0, 1);
				SetStage(stage);
				break;
			}
			case "power":
			{
				for (int i = 0; i < 3; i++)
					m_State.generators.Set(i, 1);
				ApplyStage();
				break;
			}
			case "reset":
			{
				ResetQuest();
				break;
			}
			case "down":
			{
				if (!DFB_Team.CanGoDown(player))
				{
					DFB_Util.Tell(player, "Only inside the bunker, and not during the intro or a film scene.");
					return;
				}
				DFB_Team.GoDown(player);
				return;
			}
			case "revive":
			{
				foreach (PlayerBase fallen : m_All)
					m_Team.Revive(fallen, player);
				return;
			}
			case "static":
			{
				// a test: one of them in this room, and the implant to find it with
				int room = m_Bunker.AreaAt(player.GetPosition());
				if (room < 0)
				{
					DFB_Util.Tell(player, "Only inside the bunker.");
					return;
				}
				m_Team.Implant(player);
				m_Director.Enqueue("DFB_Shade", m_Bunker.FreePoint(room, 1));
				DFB_Util.Tell(player, "A Static is somewhere in this room.");
				return;
			}
			case "colonel":
			{
				// "free" lets him out, "again" puts him back behind the door
				if (arg == "again")
				{
					DropColonel();
					m_State.colonel = 0;
					m_State.leash = 8;
					Refresh();
					DFB_Util.Tell(player, "The colonel is back in his chamber. He appears at quest step " + DFB_Stage.ORDERS.ToString() + " or later, when somebody is near.");
					return;
				}
				if (!m_Colonel)
				{
					DFB_Util.Tell(player, "No colonel right now. Quest step " + m_State.stage.ToString() + ", he needs " + DFB_Stage.ORDERS.ToString() + " and somebody near the range. State " + m_State.colonel.ToString());
					return;
				}
				if (arg == "free" && m_State.colonel == 0)
					LetOut();
				string report = m_Colonel.Explain();
				Print("[DFB] " + report);
				DFB_Util.Tell(player, report);
				return;
			}
			case "leash":
			{
				DFB_Util.GiveOrDrop(player, "DFB_Leash");
				return;
			}
			case "eye":
			{
				DFB_Util.GiveOrDrop(player, "DFB_NightEye");
				return;
			}
			case "body":
			{
				// a test: 1 = no texture, 2 = the game's own switch, 3 = both, 0 = show it
				int hide = Math.Clamp(arg.ToInt(), 0, 3);
				foreach (PlayerBase viewer : m_All)
					DFB_Cue.Send(viewer, DFB_Cue.BODY, Vector(hide, 0, 0));
				DFB_Util.Tell(player, "The body under Hulk, Rattler, Crawler and Static: way " + hide.ToString() + " of hiding it.");
				return;
			}
			case "why":
			{
				// stand in front of an infected that does nothing: what is the matter with it?
				DFB_Brain closest = null;
				float least = 15;
				foreach (DFB_Brain brain : m_Director.m_Brains)
				{
					if (!brain || !brain.m_Z || !brain.m_Z.IsAlive())
						continue;
					float gap = vector.Distance(brain.m_Z.GetPosition(), player.GetPosition());
					if (gap < least)
					{
						least = gap;
						closest = brain;
					}
				}
				string why = "No infected of the bunker within 15 m.";
				if (closest)
					why = closest.Explain(player);
				why += ". Swings " + DFB_Brain.s_Swings.ToString() + ", hit " + DFB_Brain.s_Landed.ToString() + ", too far " + DFB_Brain.s_TooFar.ToString() + ", wall " + DFB_Brain.s_Walled.ToString() + ", late " + DFB_Brain.s_Late.ToString() + ", ignored by the game " + DFB_Brain.s_Silent.ToString();
				why += ". Your health " + Math.Round(player.GetHealth("", "Health")).ToString();
				if (!player.GetAllowDamage())
					why += ", YOU CANNOT BE HURT";
				if (player.m_DfbGhost)
					why += ", GHOST IS ON";
				Print("[DFB] why: " + why);
				DFB_Util.Tell(player, why);
				return;
			}
			case "resite":
			{
				DeleteFile(DFB_Const.FILE_SITE);
				DFB_Util.Tell(player, "A new site is picked at the next server start.");
				return;
			}
		}
		string msg = "stage " + m_State.stage.ToString() + ", circuits " + m_State.poweredRooms.Count().ToString() + "/" + Capacity().ToString();
		msg += ", infected " + m_Director.Living().ToString() + ", inside " + m_Inside.Count().ToString() + ", outside " + m_Outside.Count().ToString();
		msg += ". Swings " + DFB_Brain.s_Swings.ToString() + ": hit " + DFB_Brain.s_Landed.ToString() + ", too far " + DFB_Brain.s_TooFar.ToString() + ", wall " + DFB_Brain.s_Walled.ToString() + ", late " + DFB_Brain.s_Late.ToString() + ", ignored by the game " + DFB_Brain.s_Silent.ToString();
		if (!player.GetAllowDamage())
			msg += ". YOU CANNOT BE HURT";
		if (player.m_DfbGhost)
			msg += ". GHOST IS ON: nothing hurts you";
		DFB_Util.Tell(player, msg);
	}
}
