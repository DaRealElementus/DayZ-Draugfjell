// Scenes for a trailer. Admins only, everything in chat:
//   !bunker shot <name>   builds the scene, puts everybody in place and holds it
//   !bunker action        starts it four seconds later, time enough to close the chat
//   !bunker cut           back to the quest as it was
// The saved quest is not touched, and nothing of the mod is written on the screen meanwhile.
class DFB_Film
{
	static const float LEAD = 4;

	protected static bool s_On;

	protected DFB_Core m_Core;
	protected string m_Shot;
	protected bool m_Waiting;
	protected float m_Clock = -1;		// seconds since the cue, negative before it
	protected bool m_Rolling;
	protected int m_Step;
	protected ref array<ZombieBase> m_Cast = new array<ZombieBase>;
	protected ref array<EntityAI> m_Gear = new array<EntityAI>;
	protected ref array<DFB_QuestItem> m_Before = new array<DFB_QuestItem>;		// the players' own quest items
	protected PlayerBase m_Star;

	void DFB_Film(DFB_Core core)
	{
		m_Core = core;
		s_On = false;
	}

	static bool IsOn()
	{
		return s_On;
	}

	//! a scene is built and nobody has called action yet
	bool IsWaiting()
	{
		return s_On && !m_Rolling;
	}

	static void SetGhost(PlayerBase player, bool on)
	{
		// only undo our own: another admin tool may have made this player invulnerable
		if (!player || player.m_DfbGhost == on)
			return;
		player.m_DfbGhost = on;
		player.SetAllowDamage(!on);
	}

	bool Command(PlayerBase player, string cmd, string arg)
	{
		if ((cmd == "shot" || cmd == "ghost" || cmd == "tp" || cmd == "bring") && m_Core.IntroOf(DFB_Util.Uid(player)))
		{
			DFB_Util.Tell(player, "Not during the intro. Finish it first, it ends with your death.");
			return true;
		}
		switch (cmd)
		{
			case "shot":
				Build(player, arg);
				return true;
			case "action":
			{
				if (!s_On || m_Shot == "")
				{
					DFB_Util.Tell(player, "No scene yet. " + Names());
					return true;
				}
				m_Rolling = false;
				m_Waiting = true;
				m_Clock = -LEAD;
				m_Step = 0;
				return true;
			}
			case "cut":
				bool filming = s_On;
				Cut();
				// not left behind in a lab or under water
				if (filming && player.IsAlive() && !m_Core.IntroOf(DFB_Util.Uid(player)))
					DFB_Util.Teleport(player, m_Core.StartPosition());
				foreach (PlayerBase someone : m_Core.m_All)
					SetGhost(someone, false);
				DFB_Util.Tell(player, "Cut. The quest is back where it was, and nobody is a ghost any more.");
				return true;
			case "ghost":
			{
				SetGhost(player, !player.m_DfbGhost);
				if (player.m_DfbGhost)
					DFB_Util.Tell(player, "Camera: the infected do not see you, and nothing hurts you.");
				else
					DFB_Util.Tell(player, "You are one of the living again.");
				return true;
			}
			case "bring":
			{
				array<PlayerBase> people = new array<PlayerBase>;
				m_Core.PlayersInside(people);
				foreach (PlayerBase p : people)
				{
					if (p != player)
						DFB_Util.Teleport(p, player.GetPosition() + Vector(Math.RandomFloat(-0.6, 0.6), 0, Math.RandomFloat(-0.6, 0.6)));
				}
				return true;
			}
		}
		return false;
	}

	protected string Names()
	{
		return "!bunker shot gunfire, sneak, horde, crash, dive, boss, screen or lights";
	}

	// ------------------------------------------------------------------ building a scene
	protected vector Spot(float x, float z, string area)
	{
		int idx = m_Core.m_Bunker.m_Layout.AreaIndex(area);
		return m_Core.m_Bunker.ToWorld(Vector(x, m_Core.m_Bunker.Area(idx).FloorY(x, z) + 0.05, z));
	}

	//! yaw: 0 = north, 90 = east
	protected void Put(PlayerBase player, float x, float z, string area, float yaw)
	{
		DFB_Util.Teleport(player, Spot(x, z, area));
		player.SetOrientation(Vector(yaw, 0, 0));
		m_Star = player;
	}

	protected ZombieBase Extra(string type, float x, float z, string area, float yaw, bool frozen, float speed = 0)
	{
		DFB_SpawnJob job = new DFB_SpawnJob();
		job.m_Type = type;
		job.m_Pos = m_Core.m_Bunker.ToLocal(Spot(x, z, area));
		job.m_Stay = true;
		job.m_MaxSpeed = speed;
		ZombieBase z1 = m_Core.m_Director.Spawn(job);
		if (!z1)
			return null;
		z1.SetOrientation(Vector(yaw, 0, 0));
		z1.m_DfbBrain.m_Still = true;
		z1.m_DfbBrain.m_Frozen = frozen;
		m_Cast.Insert(z1);
		return z1;
	}

	protected EntityAI Lay(string type, vector pos)
	{
		EntityAI item = DFB_Util.SpawnItem(type, pos);
		if (item)
			m_Gear.Insert(item);
		return item;
	}

	protected void Rifle(PlayerBase player)
	{
		vector feet = player.GetPosition() + "0 0.1 0";
		Weapon_Base gun = Weapon_Base.Cast(player.GetHumanInventory().CreateInHands("M4A1"));
		if (!gun)
			gun = Weapon_Base.Cast(DFB_Util.SpawnItem("M4A1", feet));
		if (gun)
		{
			m_Gear.Insert(gun);
			gun.GetInventory().CreateAttachment("M4_RISHndgrd");
			gun.GetInventory().CreateAttachment("M4_OEBttstck");
			gun.GetInventory().CreateAttachment("BUISOptic");
			gun.SpawnAttachedMagazine("Mag_STANAG_60Rnd");
		}
		Lay("Mag_STANAG_60Rnd", feet);
		Lay("Mag_STANAG_60Rnd", feet);
	}

	//! a burning head torch on the head, or on the floor when something else is worn there
	protected void GiveLamp(PlayerBase player)
	{
		EntityAI worn = player.GetInventory().FindAttachmentByName("Headgear");
		if (worn && worn.GetType().IndexOf("Headtorch") == 0 && worn.GetCompEM() && worn.GetCompEM().CanWork())
		{
			DFB_Util.LightOn(worn);
			return;
		}
		EntityAI lamp;
		if (!worn)
			lamp = DFB_Util.Wear(player, "Headtorch_Black");
		if (lamp)
			m_Gear.Insert(lamp);
		else
			lamp = Lay("Headtorch_Black", player.GetPosition() + "0 0.1 0");
		if (!lamp)
			return;
		lamp.GetInventory().CreateAttachment("Battery9V");
		// the battery needs a moment
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Util.LightOn, 1000, false, lamp);
	}

	protected void Strike()
	{
		m_Cast.Clear();
		foreach (EntityAI item : m_Gear)
		{
			if (item)
				g_Game.ObjectDelete(item);
		}
		m_Gear.Clear();
		// plates and the like that the scene itself put out
		array<DFB_QuestItem> extra = new array<DFB_QuestItem>;
		foreach (DFB_QuestItem q : DFB_QuestItem.s_All)
		{
			if (q && m_Before.Find(q) < 0)
				extra.Insert(q);
		}
		foreach (DFB_QuestItem gone : extra)
			g_Game.ObjectDelete(gone);
		m_Rolling = false;
		m_Waiting = false;
		m_Clock = -1;
		m_Step = 0;
	}

	void Cut()
	{
		if (!s_On)
			return;
		Strike();
		m_Shot = "";
		m_Core.LoadState();
		s_On = false;
	}

	protected void Build(PlayerBase player, string shot)
	{
		array<string> known = {"gunfire", "sneak", "horde", "crash", "dive", "boss", "screen", "lights"};
		if (known.Find(shot) < 0)
		{
			DFB_Util.Tell(player, Names());
			return;
		}
		if (!s_On)
		{
			m_Core.Save();
			m_Before.Clear();
			foreach (DFB_QuestItem q : DFB_QuestItem.s_All)
				m_Before.Insert(q);
		}
		s_On = true;
		Strike();
		m_Shot = shot;

		DFB_StateData state = new DFB_StateData();
		state.EnsureArrays();
		if (shot == "crash")
			state.stage = DFB_Stage.ROOF;
		if (shot == "dive")
			state.stage = DFB_Stage.DIVE;
		if (shot == "boss")
			state.stage = DFB_Stage.BOSS;
		if (shot == "crash" || shot == "screen" || shot == "lights")
		{
			for (int g = 0; g < 3; g++)
				state.generators.Set(g, 1);
		}
		if (shot == "crash")
		{
			state.poweredRooms.Insert(DFB_Room.COMMON);
			state.poweredRooms.Insert(DFB_Room.SECURITY);
		}
		m_Core.ShowState(state);

		array<string> crowd = DFB_Config.Get().hallZombies;
		array<string> soldiers = DFB_Config.Get().garrisonZombies;
		int i;
		int lane = 0;		// '%' does not compile inside a float expression
		int row = 0;
		switch (shot)
		{
			case "gunfire":
			{
				// the long corridor in the works: black, until somebody fires
				Put(player, 107, 57.2, "c7", 90);
				Rifle(player);
				for (i = 0; i < 11; i++)
				{
					Extra(crowd.GetRandomElement(), 127 + i * 1.9, 56.75 + lane * 0.45, "c7", 270, true);
					lane++;
					if (lane > 2)
						lane = 0;
				}
				break;
			}
			case "sneak":
			{
				// two soldiers on the firing range who really can notice you
				Put(player, 172, 6.6, "range", 270);
				Extra(soldiers.GetRandomElement(), 163, 5.6, "range", 60, false);
				Extra(soldiers.GetRandomElement(), 155, 8, "range", 120, false);
				ItemBase strap = ItemBase.Cast(Lay("NVGHeadstrap", player.GetPosition() + "0 0.1 0"));
				if (strap)
				{
					EntityAI goggles = strap.GetInventory().CreateAttachment("NVGoggles");
					if (goggles)
						goggles.GetInventory().CreateAttachment("Battery9V");
				}
				break;
			}
			case "horde":
			{
				Put(player, 113, 84.4, "s2", 90);
				Rifle(player);
				Lay("Roadflare", player.GetPosition() + "0 0.1 0");
				for (i = 0; i < 26; i++)
				{
					Extra(crowd.GetRandomElement(), 138 + row * 1.6, 82.9 + lane * 0.6, "s2", 270, true);
					lane++;
					if (lane > 4)
					{
						lane = 0;
						row++;
					}
				}
				break;
			}
			case "crash":
				// 14 m from the middle: close, and alive
				Put(player, 100.2, 105.6, "pad", 60);
				break;
			case "dive":
			{
				Put(player, 193.5, 120, "dock", 0);
				vector feet = player.GetPosition() + "0 0.1 0";
				Lay("DFB_WetsuitTop", feet);
				Lay("DFB_WetsuitPants", feet);
				Lay("DFB_WetsuitGloves", feet);
				Lay("DFB_DiveTank", feet);
				GiveLamp(player);
				// these drift about instead of standing on their mark
				Extra(soldiers.GetRandomElement(), 200, 137.4, "w1", 270, false, 1);
				Extra(soldiers.GetRandomElement(), 205.4, 142, "w2", 180, false, 1);
				foreach (ZombieBase drowned : m_Cast)
					drowned.m_DfbBrain.m_Still = false;
				break;
			}
			case "boss":
			{
				Put(player, 230.5, 112, "labb", 90);
				ZombieBase hulk = Extra("DFB_Hulk", 241, 112, "labb", 270, true);
				if (hulk)
					m_Core.FilmHulk(hulk);
				break;
			}
			case "screen":
				Put(player, 147, 49.6, "power", 180);
				break;
			case "lights":
				Put(player, 40, 50, "commons", 180);
				break;
		}
		DFB_Util.Tell(player, "Scene '" + shot + "' is ready. !bunker action starts it 4 seconds later, !bunker shot " + shot + " sets it up again.");
	}

	// ------------------------------------------------------------------ rolling
	protected void Wake()
	{
		foreach (ZombieBase z : m_Cast)
		{
			if (!z || !z.IsAlive() || !z.m_DfbBrain)
				continue;
			z.m_DfbBrain.m_Frozen = false;
			z.m_DfbBrain.m_Still = false;
			if (m_Star && m_Star.IsAlive() && !m_Star.m_DfbGhost)
				z.m_DfbBrain.Hunt(m_Star, 60);
		}
	}

	protected bool Due(int step, float at)
	{
		if (m_Step != step || m_Clock < at)
			return false;
		m_Step++;
		return true;
	}

	void Tick(float dt)
	{
		if (!s_On || (!m_Waiting && !m_Rolling))
			return;
		m_Clock += dt;
		if (m_Waiting)
		{
			if (m_Clock < 0)
				return;
			m_Waiting = false;
			m_Rolling = true;
		}
		switch (m_Shot)
		{
			case "gunfire":
				if (Due(0, 0))
					Wake();
				break;
			case "horde":
				if (Due(0, 0))
					m_Core.CueAll(DFB_Cue.HOWL);
				if (Due(1, 2))
					Wake();
				break;
			case "crash":
				if (Due(0, 0))
					m_Core.m_Disaster.CallIn();
				break;
			case "boss":
				// it stands there, roars, glows and shakes, and then it comes
				if (Due(0, 1.5))
					m_Core.RoarNow();
				if (Due(1, 5.5))
					Wake();
				break;
			case "screen":
			{
				if (Due(0, 0.5))
					Light(DFB_Room.SECURITY);
				if (Due(1, 2.5))
					Light(DFB_Room.ARMORY);
				if (Due(2, 4.5))
					Light(DFB_Room.LAB);
				break;
			}
			case "lights":
			{
				if (Due(0, 0.5))
				{
					m_Core.CueAll(DFB_Cue.POWERUP);
					Light(DFB_Room.COMMON);
				}
				break;
			}
		}
	}

	protected void Light(int room)
	{
		m_Core.PowerUp(room);
		DFB_Station key = m_Core.m_Bunker.Station(DFB_StationKind.BREAKER, room);
		if (key)
			key.PlaySfx(DFB_Sfx.CLICK);
	}
}
