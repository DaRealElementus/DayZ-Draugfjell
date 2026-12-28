// Nobody dies in the bunker any more: whoever would, goes down and lies there until a friend helps them up.
// When nobody is left standing, the bunker starts over.
// Also here: the tracker implant. It knows where the others are, listens into the dark and carries pings and waypoints.

//! one thing pointed out, as the server keeps it and as the clients draw it. Positions are inside the bunker, not in the world.
class DFB_Mark
{
	static const int LOOK = 0;
	static const int DANGER = 1;
	static const int THING = 2;
	static const int WAYPOINT = 3;

	int m_Id;
	int m_Kind;
	vector m_Pos;
	string m_Name;		// of the player who set it
	string m_Uid;		// server only
	float m_Until;		// server only
	bool m_Mine;		// client only
}

class DFB_Mate
{
	string m_Name;
	vector m_Pos;
	vector m_Shown;		// follows m_Pos smoothly
	bool m_Down;
}

//! server
class DFB_Team
{
	static const float HELP_SECONDS = 8;	// client and server count this on their own, so it is no setting

	protected DFB_Core m_Core;
	protected ref array<ref DFB_Mark> m_Marks = new array<ref DFB_Mark>;
	protected ref map<string, float> m_NextSonar = new map<string, float>;
	protected ref map<string, float> m_NextPing = new map<string, float>;
	protected int m_LastId;
	protected float m_LinkTimer;
	protected float m_CareTimer;
	protected float m_Alone = -1;			// seconds since nobody stands, -1: somebody does

	void DFB_Team(DFB_Core core)
	{
		m_Core = core;
	}

	// ------------------------------------------------------------------ going down
	static bool CanGoDown(PlayerBase p)
	{
		if (!g_Game.IsServer() || !p || !p.GetIdentity() || !p.IsAlive() || !DFB_Core.Get())
			return false;
		if (DFB_Config.Get().downed == 0 || DFB_Film.IsOn() || p.m_DfbLost || p.m_DfbLetGo)
			return false;
		// the intro and the open air still kill
		return DFB_Core.Get().m_Bunker.AreaAt(p.GetPosition()) >= 0;
	}

	//! would this blow be the last one?
	static bool WouldKill(PlayerBase p, TotalDamageResult damage, string zone)
	{
		if (!damage)
			return false;
		if (damage.GetDamage("", "Health") >= p.GetHealth("", "Health") - 1)
			return true;
		if (damage.GetDamage("", "Blood") >= p.GetHealth("", "Blood") - PlayerConstants.BLOOD_THRESHOLD_FATAL)
			return true;
		return (zone == "Head" || zone == "Brain") && damage.GetDamage(zone, "Health") >= p.GetHealth(zone, "Health");
	}

	//! every harm the mod does by itself goes through here
	static void Hurt(PlayerBase p, string type, float amount)
	{
		if (!p || p.DfbSpared())
			return;
		if (type == "Health" && amount >= p.GetHealth("", "Health") - 1 && CanGoDown(p))
		{
			GoDown(p);
			return;
		}
		p.DecreaseHealth("", type, amount);
	}

	static void Kill(PlayerBase p)
	{
		if (!p || p.DfbSpared())
			return;
		if (CanGoDown(p))
			GoDown(p);
		else
			p.SetHealth("", "", 0);
	}

	static void GoDown(PlayerBase p)
	{
		if (p.m_DfbDown)
			return;
		p.m_DfbDown = true;
		p.SetSynchDirty();
		p.SetAllowDamage(false);
		// not from inside the damage calculation of the game
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Team.Settle, 1, false, p);
		DFB_Core.Get().TellAll(p.GetIdentity().GetName() + " is down. Hold F next to them to help them up, or use an epinephrine injector.");
	}

	//! keeps somebody who is down alive and out cold
	static void Settle(PlayerBase p)
	{
		if (!p || !p.m_DfbDown || !p.IsAlive())
			return;
		if (p.GetBleedingManagerServer())
			p.GetBleedingManagerServer().RemoveAllSources();
		if (p.GetHealth("", "Health") < 15)
			p.SetHealth("", "Health", 15);
		if (p.GetHealth("", "Blood") < 3500)
			p.SetHealth("", "Blood", 3500);
		p.SetHealth("", "Shock", 5);
	}

	void Revive(PlayerBase p, PlayerBase helper)
	{
		if (!p || !p.m_DfbDown || !p.IsAlive())
			return;
		p.m_DfbDown = false;
		p.m_DfbSafeUntil = g_Game.GetTickTime() + 6;
		p.SetSynchDirty();
		p.SetAllowDamage(!p.m_DfbGhost);
		array<string> zones = {"Head", "Brain", "Torso"};
		foreach (string zone : zones)
			p.SetHealth(zone, "Health", p.GetMaxHealth(zone, "Health"));
		p.SetHealth("", "Health", Math.Clamp(DFB_Config.Get().reviveHealth, 5, p.GetMaxHealth("", "Health")));
		if (p.GetHealth("", "Blood") < 4200)
			p.SetHealth("", "Blood", 4200);
		p.SetHealth("", "Shock", p.GetMaxHealth("", "Shock"));
		if (helper && helper.GetIdentity() && p.GetIdentity())
			DFB_Util.Tell(p, helper.GetIdentity().GetName() + " got you back on your feet.");
	}

	//! the slow ways to die: hunger, sickness, loss of blood. Often, so that the game does not get there first.
	protected void Watch()
	{
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (!p || p.m_DfbDown || !p.IsAlive() || p.m_DfbGhost)
				continue;
			if (p.GetHealth("", "Health") > 3 && p.GetHealth("", "Blood") > PlayerConstants.BLOOD_THRESHOLD_FATAL + 60)
				continue;
			if (CanGoDown(p))
				GoDown(p);
		}
	}

	// ------------------------------------------------------------------ game over
	protected void CountHeads(float dt)
	{
		int standing = 0;
		int lying = 0;
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (!p)
				continue;
			if (p.m_DfbDown || p.m_DfbFell)
				lying++;
			else
				standing++;
		}
		if (lying == 0 || standing > 0 || DFB_Config.Get().gameOver == 0 || DFB_Config.Get().downed == 0 || DFB_Film.IsOn())
		{
			m_Alone = -1;
			// without the restart, everybody down means everybody dies the old way
			if (lying > 0 && standing == 0 && DFB_Config.Get().downed == 1 && !DFB_Film.IsOn())
				LetGo(false);
			return;
		}
		if (m_Alone < 0)
			m_Alone = 0;
		else
			m_Alone += dt;
		if (m_Alone < DFB_Config.Get().gameOverSeconds)
			return;
		m_Alone = -1;
		GameOver();
	}

	protected void GameOver()
	{
		Print("[DFB] nobody is left standing, the bunker starts over");
		array<PlayerBase> people = new array<PlayerBase>;
		people.Copy(m_Core.m_All);
		foreach (PlayerBase p : people)
		{
			DFB_Cue.Send(p, DFB_Cue.POWERDOWN);
			DFB_Util.Tell(p, "GAME OVER. Nobody was left standing. The bunker is dark again and everything starts from the beginning.");
		}
		LetGo(true);
		m_Marks.Clear();
		m_Core.StartOver();
	}

	//! ends it for everybody who is down
	protected void LetGo(bool forGood)
	{
		array<PlayerBase> fallen = new array<PlayerBase>;
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (p && (p.m_DfbDown || p.m_DfbFell))
				fallen.Insert(p);
		}
		foreach (PlayerBase f : fallen)
		{
			if (forGood)
			{
				// nothing comes along into the next round
				f.m_DfbLost = true;
				string uid = DFB_Util.Uid(f);
				if (uid == "")
					uid = f.GetCachedID();
				m_Core.m_Gear.Forget(uid);
				f.RemoveAllItems();
			}
			bool wasDown = f.m_DfbDown;
			f.m_DfbDown = false;
			f.m_DfbFell = false;
			if (!wasDown || !f.IsAlive())
				continue;
			f.m_DfbLetGo = true;
			f.SetAllowDamage(true);
			f.SetHealth("", "", 0);
		}
	}

	// ------------------------------------------------------------------ every step
	void Tick(float dt)
	{
		Watch();
		m_CareTimer += dt;
		if (m_CareTimer >= 1)
		{
			foreach (PlayerBase p : m_Core.m_All)
				Settle(p);
			CountHeads(m_CareTimer);
			m_CareTimer = 0;
		}
		m_LinkTimer += dt;
		if (m_LinkTimer < 0.5)
			return;
		m_LinkTimer = 0;
		float now = g_Game.GetTickTime();
		for (int i = m_Marks.Count() - 1; i >= 0; i--)
		{
			if (m_Marks.Get(i).m_Until > 0 && m_Marks.Get(i).m_Until < now)
				m_Marks.RemoveOrdered(i);
		}
		foreach (PlayerBase viewer : m_Core.m_All)
			SendLink(viewer);
	}

	//! who is where and what is marked. Sent in full every time: a lost packet costs half a second, no more.
	protected void SendLink(PlayerBase viewer)
	{
		if (!viewer || !viewer.GetIdentity())
			return;
		bool on = HasImplant(viewer);
		bool blind = DFB_Film.IsOn() || m_Core.IntroOf(DFB_Util.Uid(viewer)) != null;
		array<PlayerBase> mates = new array<PlayerBase>;
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (blind || !p || p == viewer || !p.IsAlive() || !p.GetIdentity() || p.m_DfbGhost)
				continue;
			// a cry for help reaches everybody, the rest takes the implant
			if (!p.m_DfbDown && !on)
				continue;
			if (m_Core.IntroOf(DFB_Util.Uid(p)))
				continue;
			mates.Insert(p);
		}
		vector mine = m_Core.m_Bunker.ToLocal(viewer.GetPosition());
		vector shift = m_Core.m_Tram.TruePlace(mine) - mine;
		int left = -1;
		if (m_Alone >= 0)
			left = Math.Ceil(DFB_Config.Get().gameOverSeconds - m_Alone);

		bool down = viewer.m_DfbDown;
		vector origin = m_Core.m_Bunker.m_Origin;
		int people = mates.Count();
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(on);
		rpc.Write(down);
		rpc.Write(left);
		rpc.Write(origin);
		rpc.Write(shift);
		// what the implant reads from the body it is in. Nothing left of the blood is where it kills, not where it is all gone
		int vitals = 0;
		if (on && DFB_Config.Get().implantBars == 1)
			vitals = 5;
		rpc.Write(vitals);
		if (vitals > 0)
		{
			float fatal = PlayerConstants.BLOOD_THRESHOLD_FATAL;
			float health = viewer.GetHealth("", "Health") / viewer.GetMaxHealth("", "Health");
			float blood = (viewer.GetHealth("", "Blood") - fatal) / (viewer.GetMaxHealth("", "Blood") - fatal);
			float heat = viewer.GetStatHeatComfort().Get();
			float water = viewer.GetStatWater().Get() / PlayerConstants.SL_WATER_MAX;
			float food = viewer.GetStatEnergy().Get() / PlayerConstants.SL_ENERGY_MAX;
			health = Math.Clamp(health, 0, 1);
			blood = Math.Clamp(blood, 0, 1);
			heat = Math.Clamp(heat, -1, 1);
			water = Math.Clamp(water, 0, 1);
			food = Math.Clamp(food, 0, 1);
			rpc.Write(health);
			rpc.Write(blood);
			rpc.Write(heat);
			rpc.Write(water);
			rpc.Write(food);
		}
		rpc.Write(people);
		foreach (PlayerBase mate : mates)
		{
			vector place = m_Core.m_Tram.TruePlace(m_Core.m_Bunker.ToLocal(mate.GetPosition()));
			string who = mate.GetIdentity().GetName();
			bool fallen = mate.m_DfbDown;
			rpc.Write(who);
			rpc.Write(place);
			rpc.Write(fallen);
		}
		int marks = 0;
		if (on && !blind)
			marks = m_Marks.Count();
		rpc.Write(marks);
		string uid = DFB_Util.Uid(viewer);
		for (int i = 0; i < marks; i++)
		{
			DFB_Mark mark = m_Marks.Get(i);
			bool own = mark.m_Uid == uid;
			rpc.Write(mark.m_Id);
			rpc.Write(mark.m_Kind);
			rpc.Write(mark.m_Pos);
			rpc.Write(mark.m_Name);
			rpc.Write(own);
		}
		rpc.Send(viewer, DFB_Const.RPC_LINK, true, viewer.GetIdentity());
	}

	// ------------------------------------------------------------------ the implant
	bool HasImplant(PlayerBase p)
	{
		string uid = DFB_Util.Uid(p);
		return uid != "" && m_Core.m_People.linked && m_Core.m_People.linked.Find(uid) >= 0;
	}

	void Implant(PlayerBase p)
	{
		string uid = DFB_Util.Uid(p);
		if (uid == "" || HasImplant(p))
			return;
		if (!m_Core.m_People.linked)
			m_Core.m_People.linked = new array<string>;
		m_Core.m_People.linked.Insert(uid);
		m_Core.SavePeople();
		DFB_Util.Tell(p, "The tracker is in. It reads your body too: exact bars over the icons in the corner. J: map and waypoint. H: sonar. Middle mouse button or N: ping what you look at.");
	}

	bool HasEye(PlayerBase p)
	{
		string uid = DFB_Util.Uid(p);
		return uid != "" && m_Core.m_People.sighted && m_Core.m_People.sighted.Find(uid) >= 0;
	}

	void GiveEye(PlayerBase p)
	{
		string uid = DFB_Util.Uid(p);
		if (uid == "" || HasEye(p))
			return;
		if (!m_Core.m_People.sighted)
			m_Core.m_People.sighted = new array<string>;
		m_Core.m_People.sighted.Insert(uid);
		m_Core.SavePeople();
		DFB_Util.Tell(p, "It burns, and then the dark has edges. K opens the Night Eye and closes it. It sees ahead for 30 seconds, then it has to rest. Lamps off first: torches, lit rooms and shots blind it.");
	}

	//! one injector for everybody who has neither the implant nor an injector
	void Supply(PlayerBase p)
	{
		if (!p || !p.IsAlive() || HasImplant(p))
			return;
		array<EntityAI> items = new array<EntityAI>;
		p.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		foreach (EntityAI item : items)
		{
			if (DFB_Injector.Cast(item))
				return;
		}
		DFB_Util.GiveOrDrop(p, "DFB_Injector");
	}

	protected bool TooSoon(map<string, float> times, string uid, float seconds)
	{
		float next = 0;
		times.Find(uid, next);
		float now = g_Game.GetTickTime();
		if (now < next)
			return true;
		times.Set(uid, now + seconds);
		return false;
	}

	//! a client asks for something
	void OnAsk(PlayerBase p, int what, vector where, int kind)
	{
		if (!p.IsAlive() || p.m_DfbDown || p.IsUnconscious() || !HasImplant(p) || !p.GetIdentity())
			return;
		int area = m_Core.m_Bunker.AreaAt(p.GetPosition());
		if (area < 0)
			return;
		string uid = DFB_Util.Uid(p);
		if (what == DFB_Link.SONAR)
		{
			float charge = Math.Clamp(kind * 0.01, 0, 1);
			if (!TooSoon(m_NextSonar, uid, DFB_Config.Get().sonarSeconds * Rest(charge)))
				Sonar(p, where, charge);
			return;
		}
		if (what == DFB_Link.CLEAR)
		{
			DropMarks(uid, true, 0);
			return;
		}
		DFB_Mark mark = new DFB_Mark();
		mark.m_Pos = where;
		mark.m_Uid = uid;
		mark.m_Name = p.GetIdentity().GetName();
		if (what == DFB_Link.WAYPOINT)
		{
			if (m_Core.m_Bunker.m_Layout.AreaAt(where) < 0)
				return;
			DropMarks(uid, true, 0);
			mark.m_Kind = DFB_Mark.WAYPOINT;
		}
		else if (what == DFB_Link.PING)
		{
			if (vector.Distance(where, m_Core.m_Bunker.ToLocal(p.GetPosition())) > 150 || TooSoon(m_NextPing, uid, 0.5))
				return;
			DropMarks(uid, false, 2);
			mark.m_Kind = Math.Clamp(kind, DFB_Mark.LOOK, DFB_Mark.THING);
			mark.m_Until = g_Game.GetTickTime() + DFB_Config.Get().pingSeconds;
		}
		else
			return;
		m_LastId++;
		mark.m_Id = m_LastId;
		m_Marks.Insert(mark);
		// right away, not at the next turn
		m_LinkTimer = 1;
	}

	//! this player's waypoint, or all pings but the newest `keep`
	protected void DropMarks(string uid, bool waypoint, int keep)
	{
		int seen = 0;
		for (int i = m_Marks.Count() - 1; i >= 0; i--)
		{
			DFB_Mark mark = m_Marks.Get(i);
			bool isWaypoint = mark.m_Kind == DFB_Mark.WAYPOINT;
			if (mark.m_Uid != uid || isWaypoint != waypoint)
				continue;
			seen++;
			if (seen > keep)
				m_Marks.RemoveOrdered(i);
		}
	}

	//! where the infected are at this moment: the client aims its pulse at them too, walls still stop it. It clicks, and what is close hears that.
	//! `charge` 0 to 1 is how long the key was held: a tap is a short look ahead, all of it reaches far and all around
	protected void Sonar(PlayerBase p, vector look, float charge)
	{
		DFB_Config cfg = DFB_Config.Get();
		float width = Math.Clamp(cfg.sonarWidth, 30, 360);
		float least = Math.Min(width, 90);
		width = least + (width - least) * charge;
		float range = cfg.sonarRange * (0.4 + 0.6 * charge);
		int walls = Math.Floor(cfg.sonarWalls * charge + 0.01);
		look[1] = 0;
		array<vector> found = new array<vector>;
		vector here = p.GetPosition();
		foreach (DFB_Brain b : m_Core.m_Director.m_Brains)
		{
			if (!b || !b.m_Z || !b.m_Z.IsAlive() || found.Count() >= 60)
				continue;
			if (Covers(here, look, width, range, b.m_Z.GetPosition()))
				found.Insert(m_Core.m_Bunker.ToLocal(b.m_Z.GetPosition()));
		}
		vector boss = m_Core.ColonelAt();
		if (boss != vector.Zero && Covers(here, look, width, range, boss))
			found.Insert(m_Core.m_Bunker.ToLocal(boss));
		// the pulse is the one thing a Static feels, behind as many walls as the pulse can take
		foreach (DFB_Brain other : m_Core.m_Director.m_Brains)
		{
			if (!other)
				continue;
			DFB_Shade shade = DFB_Shade.Cast(other.m_Z);
			if (!shade || !shade.IsAlive() || !Covers(here, look, width, range, shade.GetPosition()))
				continue;
			vector from = m_Core.m_Bunker.ToLocal(here);
			vector to = m_Core.m_Bunker.ToLocal(shade.GetPosition());
			int between = 0;
			if (!m_Core.m_Bunker.NoWallBetween(from, m_Core.m_Bunker.m_Layout.AreaAt(from), to, m_Core.m_Bunker.m_Layout.AreaAt(to)))
				between = Math.Max(m_Core.m_Bunker.WallsBetween(from, to), 1);
			if (between <= walls && vector.Distance(from, to) <= range - between * DFB_Link.WALL_COST)
				shade.Enrage(p);
		}
		ScriptRPC rpc = new ScriptRPC();
		float wait = cfg.sonarSeconds * Rest(charge);
		int echoes = found.Count();
		rpc.Write(range);
		rpc.Write(wait);
		rpc.Write(width);
		rpc.Write(walls);
		rpc.Write(echoes);
		foreach (vector v : found)
			rpc.Write(v);
		rpc.Send(p, DFB_Const.RPC_SONAR, true, p.GetIdentity());
		if (cfg.sonarNoise > 0)
			m_Core.m_Director.Gasp(p, cfg.sonarNoise * Rest(charge));
	}

	//! a tap costs a third of the wait and is heard a third as far
	protected float Rest(float charge)
	{
		return (1 + 2 * charge) / 3;
	}

	protected bool Covers(vector from, vector look, float width, float range, vector at)
	{
		if (vector.Distance(from, at) > range)
			return false;
		vector to = at - from;
		to[1] = 0;
		// right at the feet, or nothing to compare with
		if (width >= 359 || to.Length() < 1 || look.Length() < 0.01)
			return true;
		float part = vector.Dot(to.Normalized(), look.Normalized());
		return Math.Acos(Math.Clamp(part, -1, 1)) * Math.RAD2DEG <= width * 0.5;
	}
}

//! client: what the server said last. Drawn by DFB_LinkHud and DFB_MapMenu.
class DFB_Link
{
	static const int PING = 0;
	static const int WAYPOINT = 1;
	static const int CLEAR = 2;
	static const int SONAR = 3;

	static bool s_On;
	static bool s_Down;
	static int s_Left = -1;		// seconds until the bunker starts over
	static vector s_Origin;
	static vector s_Shift;		// on the tram: how far the true place is from where the passengers stand
	static ref array<ref DFB_Mate> s_Mates = new array<ref DFB_Mate>;
	static ref array<ref DFB_Mark> s_Marks = new array<ref DFB_Mark>;
	static int s_LastId;

	static float s_SonarAt = -1000;
	static float s_SonarReady;
	static float s_SonarRange = 25;
	static float s_SonarWidth = 360;
	static int s_SonarWalls;		// how many the pulse goes through
	static const float WALL_COST = 5;	// metres of range for each
	static ref array<vector> s_Echoes = new array<vector>;
	static ref array<float> s_Vitals = new array<float>;	// health, blood, warmth, water, food
	static bool s_NewSonar;
	static ref DFB_Layout s_Layout;

	static void Forget()
	{
		s_On = false;
		s_Down = false;
		s_Left = -1;
		s_Mates.Clear();
		s_Marks.Clear();
		s_Echoes.Clear();
		s_Vitals.Clear();
		s_LastId = 0;
		s_SonarAt = -1000;
		s_SonarReady = 0;
	}

	static DFB_Layout Layout()
	{
		if (!s_Layout)
			s_Layout = DFB_LayoutData.Main();
		return s_Layout;
	}

	//! place inside the bunker to where this client sees it
	static vector ToWorld(vector l)
	{
		return l + s_Origin - s_Shift;
	}

	static vector ToLocal(vector w)
	{
		return w - s_Origin + s_Shift;
	}

	static void Ask(PlayerBase me, int what, vector where, int kind = 0)
	{
		Param3<int, vector, int> ask = new Param3<int, vector, int>(what, where, kind);
		g_Game.RPCSingleParam(me, DFB_Const.RPC_LINKASK, ask, true);
	}

	static void Beep(PlayerBase me, string soundSet)
	{
		EffectSound snd = SEffectManager.PlaySoundOnObject(soundSet, me);
		if (snd)
			snd.SetAutodestroy(true);
	}

	static void Read(PlayerBase me, ParamsReadContext ctx)
	{
		bool on;
		bool down;
		int left;
		int count;
		int vitals;
		vector origin;
		vector shift;
		if (!ctx.Read(on) || !ctx.Read(down) || !ctx.Read(left) || !ctx.Read(origin) || !ctx.Read(shift) || !ctx.Read(vitals))
			return;
		array<float> body = new array<float>;
		for (int q = 0; q < vitals; q++)
		{
			float level;
			if (!ctx.Read(level))
				return;
			body.Insert(level);
		}
		if (!ctx.Read(count))
			return;
		s_Vitals = body;
		s_On = on;
		s_Down = down;
		s_Left = left;
		s_Origin = origin;
		s_Shift = shift;

		array<ref DFB_Mate> mates = new array<ref DFB_Mate>;
		for (int i = 0; i < count; i++)
		{
			string who;
			vector place;
			bool fallen;
			if (!ctx.Read(who) || !ctx.Read(place) || !ctx.Read(fallen))
				return;
			DFB_Mate mate = new DFB_Mate();
			mate.m_Name = who;
			mate.m_Pos = place;
			mate.m_Shown = place;
			mate.m_Down = fallen;
			foreach (DFB_Mate old : s_Mates)
			{
				if (old.m_Name == who && vector.Distance(old.m_Shown, place) < 15)
					mate.m_Shown = old.m_Shown;
			}
			mates.Insert(mate);
		}
		s_Mates = mates;

		if (!ctx.Read(count))
			return;
		array<ref DFB_Mark> marks = new array<ref DFB_Mark>;
		int newest = s_LastId;
		for (int k = 0; k < count; k++)
		{
			int id;
			int kind;
			vector at;
			string setBy;
			bool mine;
			if (!ctx.Read(id) || !ctx.Read(kind) || !ctx.Read(at) || !ctx.Read(setBy) || !ctx.Read(mine))
				return;
			DFB_Mark mark = new DFB_Mark();
			mark.m_Id = id;
			mark.m_Kind = kind;
			mark.m_Pos = at;
			mark.m_Name = setBy;
			mark.m_Mine = mine;
			marks.Insert(mark);
			newest = Math.Max(newest, id);
		}
		s_Marks = marks;
		if (newest > s_LastId)
		{
			s_LastId = newest;
			Beep(me, "DFB_CuePing_SoundSet");
		}
	}

	static void ReadSonar(PlayerBase me, ParamsReadContext ctx)
	{
		float range;
		float wait;
		float width;
		int walls;
		int count;
		if (!ctx.Read(range) || !ctx.Read(wait) || !ctx.Read(width) || !ctx.Read(walls) || !ctx.Read(count))
			return;
		s_Echoes.Clear();
		for (int i = 0; i < count; i++)
		{
			vector v;
			if (!ctx.Read(v))
				return;
			s_Echoes.Insert(v);
		}
		s_SonarRange = range;
		s_SonarWidth = width;
		s_SonarWalls = walls;
		s_SonarAt = g_Game.GetTickTime();
		s_SonarReady = s_SonarAt + wait;
		s_NewSonar = true;
		Beep(me, "DFB_CueSonar_SoundSet");
	}
}

// ------------------------------------------------------------------ item and actions
class DFB_Injector extends Inventory_Base
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBInject);
	}
}

class ActionDFBInject extends ActionInjectSelf
{
	void ActionDFBInject()
	{
		m_Text = "Inject the tracker";
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (g_Game.IsDedicatedServer())
			return DFB_Core.Get() && !DFB_Core.Get().m_Team.HasImplant(player);
		return !DFB_Link.s_On;
	}

	override void ApplyModifiers(ActionData action_data)
	{
		if (DFB_Core.Get())
			DFB_Core.Get().m_Team.Implant(action_data.m_Player);
	}
}

class ActionDFBReviveCB extends ActionContinuousBaseCB
{
	override void CreateActionComponent()
	{
		m_ActionData.m_ActionComponent = new CAContinuousTime(DFB_Team.HELP_SECONDS);
	}
}

//! the game's own heart massage, with an end to it
class ActionDFBRevive extends ActionCPR
{
	void ActionDFBRevive()
	{
		m_CallbackClass = ActionDFBReviveCB;
		m_Text = "Help up";
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		PlayerBase other = PlayerBase.Cast(target.GetObject());
		if (!other || !other.m_DfbDown)
			return false;
		return !item || !item.IsHeavyBehaviour();
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		PlayerBase other = PlayerBase.Cast(action_data.m_Target.GetObject());
		if (DFB_Core.Get())
			DFB_Core.Get().m_Team.Revive(other, action_data.m_Player);
	}
}

//! one entry in the list is enough
modded class ActionCPR
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		PlayerBase other = PlayerBase.Cast(target.GetObject());
		if (other && other.m_DfbDown)
			return false;
		return super.ActionCondition(player, target, item);
	}
}

modded class Epinephrine
{
	override void OnApply(PlayerBase player)
	{
		super.OnApply(player);
		if (g_Game.IsServer() && player && player.m_DfbDown && DFB_Core.Get())
			DFB_Core.Get().m_Team.Revive(player, null);
	}
}
