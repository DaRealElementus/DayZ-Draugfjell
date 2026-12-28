// Fills the bunker with infected, tells them what they heard, and cleans up after them.
class DFB_SpawnJob
{
	string m_Type;
	vector m_Pos;		// local
	int m_GoalArea = -1;
	vector m_Goal;
	bool m_Fixed;
	bool m_Stay;
	float m_MaxSpeed;		// 0 = as it comes
	PlayerBase m_Target;
	int m_Hole = -1;		// the rupture it comes through
}

//! the place of a dead one, taken until the clock runs out
class DFB_Slot
{
	int m_Area;
	int m_Hole;
	float m_Until;
}

class DFB_Director
{
	DFB_Instance m_Inst;
	ref array<ref DFB_Brain> m_Brains = new array<ref DFB_Brain>;
	ref array<ref DFB_SpawnJob> m_Queue = new array<ref DFB_SpawnJob>;
	ref array<int> m_Count = new array<int>;			// living infected per area
	protected ref array<ref DFB_Slot> m_Held = new array<ref DFB_Slot>;
	protected ref array<float> m_LastActive = new array<float>;
	protected ref array<float> m_RefillAt = new array<float>;
	protected ref array<PlayerBase> m_Players = new array<PlayerBase>;
	protected float m_SpawnTimer;
	protected float m_CrowdTimer;
	protected float m_FightUntil;	// no newcomers before this
	protected float m_RaidTimer;
	bool m_Crowd;		// keep the halls populated (main bunker only)

	void DFB_Director(DFB_Instance inst, bool crowd)
	{
		m_Inst = inst;
		m_Crowd = crowd;
		m_RaidTimer = DFB_Config.Get().generatorRaidMinutes * 60;
		for (int i = 0; i < inst.m_Layout.m_Areas.Count(); i++)
		{
			m_Count.Insert(0);
			m_LastActive.Insert(-100000);
			m_RefillAt.Insert(0);
		}
	}

	//! how many are after somebody within `range` of this player
	int HuntersNear(PlayerBase player, float range)
	{
		int n = 0;
		foreach (DFB_Brain b : m_Brains)
		{
			if (b && b.m_Z && b.IsAggressive() && vector.Distance(b.m_Z.GetPosition(), player.GetPosition()) < range)
				n++;
		}
		return n;
	}

	//! one of those hunters, null when there is none
	ZombieBase AnyHunter(PlayerBase player, float range)
	{
		array<ZombieBase> list = new array<ZombieBase>;
		foreach (DFB_Brain b : m_Brains)
		{
			if (b && b.m_Z && b.IsAggressive() && vector.Distance(b.m_Z.GetPosition(), player.GetPosition()) < range)
				list.Insert(b.m_Z);
		}
		if (list.Count() == 0)
			return null;
		return list.GetRandomElement();
	}

	//! the more players, the more infected: 1 for the first, 0.2 more for each one after
	float CrowdScale()
	{
		int count = 0;
		foreach (PlayerBase p : m_Players)
		{
			if (p && p.IsAlive() && !p.m_DfbGhost)
				count++;
		}
		return 1 + DFB_Config.Get().crowdPerPlayer * Math.Max(count - 1, 0);
	}

	//! health of the big ones: every player after the first adds a share
	float BossScale()
	{
		return 1 + DFB_Config.Get().bossPerPlayer * Math.Max(Fighters() - 1, 0);
	}

	int Fighters()
	{
		int count = 0;
		foreach (PlayerBase p : m_Players)
		{
			if (p && !p.m_DfbGhost)
				count++;
		}
		return count;
	}

	//! the colonel's lockdown: half of the halls stay shut
	protected float Calm()
	{
		if (DFB_Core.Get() && DFB_Core.Get().m_State.order == DFB_Order.LOCKDOWN)
			return 0.5;
		return 1;
	}

	//! places still taken by the dead
	int HeldSlots()
	{
		return m_Held.Count();
	}

	protected void Hold(DFB_Brain b)
	{
		DFB_Config cfg = DFB_Config.Get();
		DFB_Slot slot = new DFB_Slot();
		slot.m_Area = b.m_BornArea;
		slot.m_Hole = b.m_Hole;
		slot.m_Until = g_Game.GetTickTime() + Math.RandomFloat(cfg.slotSecondsMin, Math.Max(cfg.slotSecondsMax, cfg.slotSecondsMin + 1));
		m_Held.Insert(slot);
	}

	//! how many more may come at all
	int FreeSlots()
	{
		return Math.Max(MostZombies() - Living() - m_Held.Count(), 0);
	}

	//! how many more may come through one rupture
	int FreeAtHole(int hole, bool plated)
	{
		float slots = DFB_Config.Get().breachSlots * CrowdScale();
		if (plated)
			slots = slots / 3;
		int free = Math.Ceil(slots);
		foreach (DFB_Brain b : m_Brains)
		{
			if (b && b.m_Hole == hole)
				free--;
		}
		foreach (DFB_SpawnJob job : m_Queue)
		{
			if (job.m_Hole == hole)
				free--;
		}
		foreach (DFB_Slot slot : m_Held)
		{
			if (slot.m_Hole == hole)
				free--;
		}
		return Math.Clamp(free, 0, FreeSlots());
	}

	//! `n` of them, for this many players. The part behind the point is a chance, so that small groups come out right on average too
	int Scaled(int n)
	{
		return Math.Floor(n * CrowdScale() + Math.RandomFloat01());
	}

	int MostZombies()
	{
		DFB_Config cfg = DFB_Config.Get();
		float most = Math.Min(cfg.maxBunkerZombies * CrowdScale(), Math.Max(cfg.maxBunkerZombies, cfg.maxBunkerZombiesEver));
		return Math.Round(most);
	}

	int Living()
	{
		return m_Brains.Count() + m_Queue.Count();
	}

	void Clear()
	{
		m_Queue.Clear();
		m_Held.Clear();
		foreach (DFB_Brain b : m_Brains)
		{
			if (b && b.m_Z)
			{
				b.m_Z.m_DfbBrain = null;
				g_Game.ObjectDelete(b.m_Z);
			}
		}
		m_Brains.Clear();
	}

	DFB_SpawnJob Enqueue(string type, vector lpos)
	{
		DFB_SpawnJob job = new DFB_SpawnJob();
		job.m_Type = type;
		job.m_Pos = lpos;
		m_Queue.Insert(job);
		return job;
	}

	ZombieBase Spawn(DFB_SpawnJob job)
	{
		vector pos = m_Inst.ToWorld(job.m_Pos);
		int flags = ECE_INITAI | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_CREATEPHYSICS | ECE_EQUIP_ATTACHMENTS;
		ZombieBase z = ZombieBase.Cast(g_Game.CreateObjectEx(job.m_Type, pos, flags));
		if (!z)
			return null;
		z.SetPosition(pos);
		z.SetOrientation(Vector(Math.RandomFloat(0, 360), 0, 0));
		DFB_Brain brain = new DFB_Brain(z, m_Inst);
		brain.m_Fixed = job.m_Fixed;
		brain.m_Hole = job.m_Hole;
		if (DFB_Brute.Cast(z))
			z.DfbSetPool(DFB_Config.Get().bruteHealth * BossScale());
		if (IsOpening() && Math.RandomFloat01() < 0.6)
			brain.m_MaxSpeed = 2;
		if (job.m_MaxSpeed > 0)
			brain.m_MaxSpeed = job.m_MaxSpeed;
		brain.m_Stay = job.m_Stay;
		brain.m_Keen = DFB_Hulk.Cast(z) != null;
		brain.m_Area = m_Inst.AreaAt(pos);
		brain.m_BornArea = brain.m_Area;
		if (job.m_Target)
			brain.Hunt(job.m_Target, 45);
		else if (job.m_GoalArea >= 0)
			brain.SetGoal(job.m_Goal, job.m_GoalArea, DFB_Mode.GOTO, 60);
		else
		{
			brain.PickWander();
			brain.m_DeafUntil = g_Game.GetTickTime() + 45;
		}
		m_Brains.Insert(brain);
		return z;
	}

	protected int CountOf(string type)
	{
		int count = 0;
		foreach (DFB_Brain b : m_Brains)
		{
			if (b && b.m_Z && b.m_Z.IsAlive() && b.m_Z.GetType() == type)
				count++;
		}
		foreach (DFB_SpawnJob job : m_Queue)
		{
			if (job.m_Type == type)
				count++;
		}
		return count;
	}

	//! without an implant nobody would ever know it was there
	protected bool AnyImplant()
	{
		foreach (PlayerBase p : m_Players)
		{
			if (p && DFB_Core.Get().m_Team.HasImplant(p))
				return true;
		}
		return false;
	}

	//! now and then something worse takes the place of one of the crowd
	protected string Mutate(string type, int area)
	{
		DFB_Config cfg = DFB_Config.Get();
		if (!m_Crowd || !DFB_Core.Get() || IsOpening() || m_Inst.Area(area).IsWet() || Math.RandomFloat01() > cfg.mutantShare)
			return type;
		DFB_AreaDef def = m_Inst.Area(area);
		bool narrow = Math.Min(def.m_X1 - def.m_X0, def.m_Z1 - def.m_Z0) < 4;
		float dice = Math.RandomFloat01();
		// it needs room, and by then the players have guns
		if (dice < 0.25 && !narrow && DFB_Core.Get().m_State.stage > DFB_Stage.OVERRIDE && CountOf("DFB_Brute") < cfg.maxHulks)
			return "DFB_Brute";
		if (Math.RandomFloat01() < 0.25 && CountOf("DFB_Shade") < cfg.maxStatics && AnyImplant())
			return "DFB_Shade";
		if (dice < 0.6 && narrow && CountOf("DFB_Crawler") < cfg.maxCrawlers)
			return "DFB_Crawler";
		if (CountOf("DFB_Rattler") < cfg.maxRattlers)
			return "DFB_Rattler";
		return type;
	}

	//! a group that comes running from the rooms around `area`
	void Surge(int area, int count)
	{
		if (DFB_Film.IsOn())
			return;
		array<int> from = new array<int>;
		int i;
		for (i = 0; i < m_Inst.m_Layout.m_Areas.Count(); i++)
		{
			float d = m_Inst.m_Layout.RouteLength(i, area);
			int room = m_Inst.Area(i).m_Room;
			if (d > 18 && d < 75 && room == DFB_Room.HALL && !SeenByPlayer(i))
				from.Insert(i);
		}
		if (from.Count() == 0)
			return;
		// out of halls that are not cleared, as long as there are any
		array<int> wild = new array<int>;
		foreach (int hall : from)
		{
			if (!m_Inst.IsPeaceful(hall))
				wild.Insert(hall);
		}
		if (wild.Count() > 0)
			from = wild;
		count = Math.Min(Scaled(count), FreeSlots());
		for (i = 0; i < count; i++)
		{
			int src = from.GetRandomElement();
			DFB_SpawnJob job = Enqueue(Mutate(DFB_Config.Get().hallZombies.GetRandomElement(), src), m_Inst.FreePoint(src, 0.6));
			job.m_GoalArea = area;
			job.m_Goal = m_Inst.FreePoint(area, 1);
		}
	}

	//! mutated infected break out inside an area and go straight for the nearest player
	void Release(string type, int area, int count)
	{
		for (int i = 0; i < count; i++)
		{
			vector p = m_Inst.FreePoint(area, 1.5);
			for (int t = 0; t < 8 && NearestPlayerDistance(p) < 6; t++)
				p = m_Inst.FreePoint(area, 1.5);
			DFB_SpawnJob job = Enqueue(type, p);
			job.m_Target = NearestPlayer(p);
		}
	}

	PlayerBase NearestPlayer(vector lpos)
	{
		PlayerBase best;
		float bestD = 1000000;
		vector w = m_Inst.ToWorld(lpos);
		foreach (PlayerBase p : m_Players)
		{
			if (!p || !p.IsAlive() || p.DfbSpared())
				continue;
			float d = vector.Distance(p.GetPosition(), w);
			if (d < bestD)
			{
				bestD = d;
				best = p;
			}
		}
		return best;
	}

	float NearestPlayerDistance(vector lpos)
	{
		PlayerBase p = NearestPlayer(lpos);
		if (!p)
			return 1000000;
		return vector.Distance(p.GetPosition(), m_Inst.ToWorld(lpos));
	}

	protected bool SeenByPlayer(int area)
	{
		foreach (PlayerBase p : m_Players)
		{
			if (!p)
				continue;
			int a = m_Inst.AreaAt(p.GetPosition());
			if (a == area)
				return true;
			if (m_Inst.m_Layout.AreNeighbours(a, area))
				return true;
		}
		return false;
	}

	//! until the first power is on, the bunker holds back
	protected bool IsOpening()
	{
		return m_Crowd && DFB_Core.Get() && DFB_Core.Get().m_State.stage == DFB_Stage.POWER;
	}

	protected int HunterLimit()
	{
		if (!m_Crowd || !DFB_Core.Get())
			return 0;
		int limit = DFB_Config.Get().openingHunters;
		if (DFB_Core.Get().m_State.stage == DFB_Stage.POWER)
			return limit;
		// the next step is half way to normal
		if (DFB_Core.Get().m_State.stage == DFB_Stage.OVERRIDE)
			return limit * 2;
		return DFB_Config.Get().hunters;
	}

	protected bool MayHunt(DFB_Brain hunter, PlayerBase prey)
	{
		if (prey.DfbSpared())
			return false;
		if (DFB_Film.IsOn())
			return true;
		int limit = HunterLimit();
		if (limit <= 0 || (hunter.m_Mode == DFB_Mode.HUNT && hunter.m_Target == prey))
			return true;
		// nobody walks past a player they could touch
		if (vector.Distance(hunter.m_Z.GetPosition(), prey.GetPosition()) < 3)
			return true;
		int count = 0;
		foreach (DFB_Brain b : m_Brains)
		{
			if (!b || !b.m_Z || !b.m_Z.IsAlive() || b == hunter)
				continue;
			if (b.m_Mode == DFB_Mode.HUNT && b.m_Target == prey)
				count++;
			else if (b.m_Mode == DFB_Mode.GOTO && b.m_Called)
				count++;
		}
		return count < limit;
	}

	//! a shot: everything in earshot starts moving
	void Noise(PlayerBase source, float range, bool fight = true)
	{
		int area = m_Inst.AreaAt(source.GetPosition());
		if (area < 0)
			return;
		float now = g_Game.GetTickTime();
		if (fight)
			m_FightUntil = now + DFB_Config.Get().fightQuietSeconds;
		vector lpos = m_Inst.ToLocal(source.GetPosition());
		foreach (DFB_Brain b : m_Brains)
		{
			if (!b || !b.m_Z || !b.m_Z.IsAlive() || b.m_Area < 0 || b.m_Mode == DFB_Mode.HUNT || now < b.m_DeafUntil)
				continue;
			float straight = vector.Distance(b.m_Z.GetPosition(), source.GetPosition());
			if (straight > range)
				continue;
			if (m_Inst.m_Layout.AreNeighbours(b.m_Area, area))
			{
				if (MayHunt(b, source))
					b.Hunt(source, 15);
			}
			else if (!IsOpening() && m_Inst.m_Layout.RouteLength(b.m_Area, area) < range * 1.3 && b.m_Mode == DFB_Mode.WANDER && MayHunt(b, source))
			{
				b.SetGoal(lpos, area, DFB_Mode.GOTO, 40);
				b.m_Called = true;
			}
		}
	}

	//! a voice without a body, from a radio on the floor: they go and look, and leave whoever they cannot make out
	void Lure(vector pos, float range)
	{
		int area = m_Inst.AreaAt(pos);
		if (area < 0)
			return;
		vector lpos = m_Inst.ToLocal(pos);
		foreach (DFB_Brain b : m_Brains)
		{
			if (!b || !b.m_Z || !b.m_Z.IsAlive() || b.m_Fixed || b.m_Keen || b.m_Stay || b.m_Area < 0)
				continue;
			if (b.m_Mode == DFB_Mode.RAID || (b.m_Mode == DFB_Mode.HUNT && !b.HasLost()))
				continue;
			float straight = vector.Distance(b.m_Z.GetPosition(), pos);
			if (straight > range || straight < 1.8)
				continue;
			if (b.m_Area != area && !m_Inst.m_Layout.AreNeighbours(b.m_Area, area) && m_Inst.m_Layout.RouteLength(b.m_Area, area) > range * 1.3)
				continue;
			b.m_Target = null;
			b.SetGoal(lpos, area, DFB_Mode.GOTO, 25);
			b.m_Called = true;
		}
	}

	//! the Leash in the colonel's hands: the nearest ones go for this player
	void Command(PlayerBase prey, int count, float range)
	{
		vector at = prey.GetPosition();
		for (int i = 0; i < count; i++)
		{
			DFB_Brain next = null;
			float least = range;
			foreach (DFB_Brain b : m_Brains)
			{
				if (!b || !b.m_Z || !b.m_Z.IsAlive() || b.m_Mode == DFB_Mode.HUNT || b.m_Area < 0 || b.Leashed() || b.m_Z.DfbCalm())
					continue;
				float d = vector.Distance(b.m_Z.GetPosition(), at);
				if (d >= least)
					continue;
				least = d;
				next = b;
			}
			if (!next)
				return;
			next.Hunt(prey, 25);
		}
	}

	//! for one that obeys: whom it can get at
	ZombieBase NearestFoe(DFB_Brain hound, float range)
	{
		ZombieBase best = null;
		vector here = hound.m_Z.GetPosition();
		foreach (DFB_Brain b : m_Brains)
		{
			if (!b || b == hound || !b.m_Z || !b.m_Z.IsAlive() || b.Leashed() || b.m_Area < 0 || DFB_Shade.Cast(b.m_Z))
				continue;
			float d = vector.Distance(b.m_Z.GetPosition(), here);
			if (d >= range)
				continue;
			if (b.m_Area != hound.m_Area)
			{
				if (!m_Inst.m_Layout.AreNeighbours(hound.m_Area, b.m_Area))
					continue;
				DFB_Door door = m_Inst.DoorOf(m_Inst.m_Layout.NextPortal(hound.m_Area, b.m_Area));
				if (door && !door.IsPassable())
					continue;
			}
			range = d;
			best = b.m_Z;
		}
		return best;
	}

	//! somebody could not hold it any longer
	//! `look`: they only come to see what that was. Otherwise they know, and hunt
	void Gasp(PlayerBase source, float range, bool look = false)
	{
		int area = m_Inst.AreaAt(source.GetPosition());
		if (area < 0)
			return;
		foreach (DFB_Brain b : m_Brains)
		{
			if (!b || !b.m_Z || !b.m_Z.IsAlive() || b.m_Fixed || b.m_Area < 0)
				continue;
			if (vector.Distance(b.m_Z.GetPosition(), source.GetPosition()) > range)
				continue;
			if (b.m_Area != area && !m_Inst.m_Layout.AreNeighbours(b.m_Area, area))
				continue;
			if (!look)
			{
				if (MayHunt(b, source))
					b.Hunt(source, 10);
			}
			else if (b.m_Mode != DFB_Mode.HUNT)
				b.SetGoal(m_Inst.ToLocal(source.GetPosition()), area, DFB_Mode.GOTO, 8);
		}
	}

	//! how far off the middle of its view, in degrees
	protected float Aside(ZombieBase z, PlayerBase p)
	{
		vector to = p.GetPosition() - z.GetPosition();
		to[1] = 0;
		return Math.AbsFloat(Math.DiffAngle(to.VectorToAngles()[0], z.GetOrientation()[0]));
	}

	protected void Notice(DFB_Brain b)
	{
		if (b.Leashed() || b.m_Fixed || b.m_Area < 0)
			return;
		vector zp = b.m_Z.GetPosition();
		float bestD = 1000;
		PlayerBase best;
		foreach (PlayerBase p : m_Players)
		{
			if (!p || !p.IsAlive() || p.DfbSpared())
				continue;
			float d = vector.Distance(p.GetPosition(), zp);
			if (d > DFB_Config.Get().detectRange * 2.1 || d > bestD)
				continue;
			float reach = DFB_Senses.Reach(p);
			if (b.m_Mode == DFB_Mode.HUNT)
				reach *= 1.5;
			else if (Aside(b.m_Z, p) > DFB_Senses.FRONT)
				reach *= DFB_Senses.BEHIND;
			if (b.m_Keen)
				reach = 30;
			if (d > reach)
				continue;
			int theirs = m_Inst.AreaAt(p.GetPosition());
			if (theirs != b.m_Area)
			{
				if (!m_Inst.m_Layout.AreNeighbours(b.m_Area, theirs))
					continue;
				// nothing is noticed through a closed door
				DFB_Door door = m_Inst.DoorOf(m_Inst.m_Layout.NextPortal(b.m_Area, theirs));
				if (door && !door.IsPassable())
					continue;
			}
			bestD = d;
			best = p;
		}
		if (best && MayHunt(b, best))
			b.Hunt(best, 15);
	}

	void Tick(float dt, array<PlayerBase> players)
	{
		int i;
		m_Players.Clear();
		foreach (PlayerBase p : players)
		{
			if (p && m_Inst.AreaAt(p.GetPosition()) >= 0)
				m_Players.Insert(p);
		}
		DFB_Brain.s_PathBudget = 3;

		m_SpawnTimer -= dt;
		if (m_SpawnTimer <= 0)
		{
			// one by one: three in the same frame can be felt
			m_SpawnTimer = 0.1;
			if (m_Queue.Count() > 0)
			{
				Spawn(m_Queue.Get(0));
				m_Queue.RemoveOrdered(0);
			}
		}

		float clock = g_Game.GetTickTime();
		for (i = m_Held.Count() - 1; i >= 0; i--)
		{
			if (clock >= m_Held.Get(i).m_Until)
				m_Held.Remove(i);
		}

		array<int> bled = new array<int>;
		for (i = 0; i < m_Count.Count(); i++)
			m_Count.Set(i, 0);
		for (i = m_Brains.Count() - 1; i >= 0; i--)
		{
			DFB_Brain b = m_Brains.Get(i);
			if (!b || !b.m_Z)
			{
				m_Brains.Remove(i);
				continue;
			}
			if (!b.m_Z.IsAlive())
			{
				// where it fell, and the room it was lured out of
				bled.Insert(b.m_Area);
				bled.Insert(b.m_BornArea);
				if (m_Crowd)
					Hold(b);
				DFB_Core.Get().OnZombieDead(b.m_Z, m_Inst);
				b.m_Z.m_DfbBrain = null;
				m_Brains.Remove(i);
				continue;
			}
			b.m_Think -= dt;
			if (b.m_Think <= 0)
			{
				b.m_Think = 0.5;
				Notice(b);
				b.Think(0.5);
			}
			// nobody has to find the one they cannot see before a room counts as cleared
			if (b.m_Area >= 0 && !DFB_Shade.Cast(b.m_Z))
				m_Count.Set(b.m_Area, m_Count.Get(b.m_Area) + 1);
		}

		if (!m_Crowd || DFB_Film.IsOn())
			return;
		foreach (int cleared : bled)
		{
			if (cleared >= 0 && m_Count.Get(cleared) == 0)
				m_Inst.m_PeaceUntil.Set(cleared, g_Game.GetTickTime() + DFB_Config.Get().roomPeaceMinutes * 60);
		}
		m_CrowdTimer -= dt;
		if (m_CrowdTimer <= 0)
		{
			m_CrowdTimer = 2;
			TickCrowd();
		}
		m_RaidTimer -= dt;
		if (m_RaidTimer <= 0)
		{
			m_RaidTimer = DFB_Config.Get().generatorRaidMinutes * 60 * Math.RandomFloat(0.7, 1.3);
			Raid();
		}
	}

	//! people nearby -> the corridors around them are full
	protected void TickCrowd()
	{
		DFB_Config cfg = DFB_Config.Get();
		float now = g_Game.GetTickTime();
		array<float> dist = new array<float>;
		array<int> here = new array<int>;
		foreach (PlayerBase p : m_Players)
			here.Insert(DFB_Core.Get().m_Tram.Seat(m_Inst.AreaAt(p.GetPosition())));

		int i;
		for (i = 0; i < m_Count.Count(); i++)
		{
			float best = 100000;
			foreach (int a : here)
				best = Math.Min(best, m_Inst.m_Layout.RouteLength(a, i));
			dist.Insert(best);
		}

		for (i = m_Brains.Count() - 1; i >= 0; i--)
		{
			DFB_Brain b = m_Brains.Get(i);
			if (b.m_Fixed || b.m_Stay || b.m_Mode != DFB_Mode.WANDER)
				continue;
			// lost somewhere in the walls, or far away from everybody
			if (b.m_Area < 0 || dist.Get(b.m_Area) > cfg.crowdRange + 45)
			{
				g_Game.ObjectDelete(b.m_Z);
				b.m_Z = null;
				m_Brains.Remove(i);
			}
		}

		int startArea = m_Inst.m_Layout.AreaIndex("barracks");
		float calm = 35;
		float refill = cfg.crowdRefillSeconds;
		float forget = 300;
		int cap = MostZombies();
		float scale = CrowdScale() * Calm();
		bool opening = IsOpening();
		array<string> types = cfg.hallZombies;
		if (opening)
		{
			calm = 60;
			refill *= cfg.openingRefill;
			forget *= cfg.openingRefill;
			types = cfg.openingZombies;
			// the ones that drift off into other rooms must not add up
			cap = Math.Min(cap, 18 + 8 * m_Players.Count());
		}

		int total = Living() + m_Held.Count();
		array<int> taken = new array<int>;
		for (i = 0; i < m_Count.Count(); i++)
			taken.Insert(0);
		foreach (DFB_Slot slot : m_Held)
		{
			if (slot.m_Area >= 0 && slot.m_Hole < 0)
				taken.Set(slot.m_Area, taken.Get(slot.m_Area) + 1);
		}
		array<int> order = new array<int>;
		for (i = 0; i < m_Count.Count(); i++)
			order.Insert(i);
		order.ShuffleArray();
		foreach (int area : order)
		{
			DFB_AreaDef def = m_Inst.Area(area);
			if (def.IsCar() || (def.m_Room != DFB_Room.HALL && def.m_Room != DFB_Room.COMMON && def.m_Room != DFB_Room.TRAM && (def.m_Room != DFB_Room.ARMORY || def.m_Tier != 5)))
				continue;
			if (dist.Get(area) > cfg.crowdRange)
				continue;
			// nobody waits right behind the gate when the tram comes in
			if (def.m_Room == DFB_Room.TRAM && def.m_Tier == 0)
				continue;

			bool narrow = Math.Min(def.m_X1 - def.m_X0, def.m_Z1 - def.m_Z0) < 4;
			float density = cfg.roomCrowd;
			if (narrow)
				density = cfg.hallCrowd;
			int want = Math.Min(Math.Ceil(def.Size() * density), 14);
			if (m_Inst.m_Layout.RouteLength(startArea, area) < calm)
				want = Math.Ceil(want * cfg.startCrowd);
			else if (opening)
				want = Math.Ceil(want * cfg.openingCrowd);
			if (want <= 0)
				continue;
			// every room rounds at a point of its own, always the same one: one more in some of them, not in all
			float share = area * 0.618;
			share -= Math.Floor(share);
			want = Math.Floor(want * scale + share);
			if (want <= 0)
				continue;

			// first visit after a while: fill it at once. Otherwise one at a time.
			bool fresh = now - m_LastActive.Get(area) > forget;
			m_LastActive.Set(area, now);
			if (m_Inst.IsPeaceful(area))
				continue;
			int missing = want - m_Count.Get(area) - taken.Get(area);
			if (missing <= 0)
			{
				// the clock starts when somebody goes missing, not when the last one came
				m_RefillAt.Set(area, now + refill / want);
				continue;
			}
			// never behind the next door, and nobody new while there is shooting
			if (SeenByPlayer(area) || now < m_FightUntil)
			{
				m_RefillAt.Set(area, now + refill / want);
				continue;
			}
			if (!fresh)
			{
				// what comes back does so well away from everybody
				if (dist.Get(area) < 40)
				{
					m_RefillAt.Set(area, now + refill / want);
					continue;
				}
				if (now < m_RefillAt.Get(area))
					continue;
				missing = 1;
			}
			m_RefillAt.Set(area, now + refill / want);

			for (int n = 0; n < missing; n++)
			{
				if (total >= cap)
					return;
				vector at = m_Inst.FreePoint(area, 0.6);
				if (NearestPlayerDistance(at) < 13)
					continue;
				if (def.m_Tier == 5 && !opening)
					Enqueue(Mutate(cfg.garrisonZombies.GetRandomElement(), area), at);
				else
					Enqueue(Mutate(types.GetRandomElement(), area), at);
				total++;
			}
		}
	}

	//! a pack goes for one of the running generators
	void Raid()
	{
		if (m_Players.Count() == 0)
			return;
		array<DFB_GeneratorBase> running = new array<DFB_GeneratorBase>;
		foreach (DFB_Station st : m_Inst.m_Stations)
		{
			DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(st);
			if (gen && gen.IsRunning())
				running.Insert(gen);
		}
		if (running.Count() == 0)
			return;
		DFB_GeneratorBase target = running.GetRandomElement();
		vector goal = StandingSpot(target);
		int sent = 0;
		int size = Math.Ceil(Scaled(DFB_Config.Get().generatorRaidSize) * Calm());
		for (int pass = 0; pass < 2; pass++)
		{
			float range = 60;
			if (pass == 1)
				range = 140;
			foreach (DFB_Brain b : m_Brains)
			{
				if (sent >= size)
					break;
				if (!b || b.m_Fixed || b.m_Stay || b.m_Mode != DFB_Mode.WANDER || b.m_Area < 0)
					continue;
				if (m_Inst.m_Layout.RouteLength(b.m_Area, target.m_AreaIdx) > range)
					continue;
				b.SetGoal(goal, target.m_AreaIdx, DFB_Mode.RAID, 150);
				b.m_Raid = target;
				sent++;
			}
		}
	}

	//! a free spot in front of a machine
	vector StandingSpot(DFB_Station st)
	{
		vector p;
		for (float d = 1.0; d < 3.5; d += 0.25)
		{
			p = m_Inst.ToLocal(st.GetPosition() + st.GetDirection() * d);
			if (!m_Inst.m_Nav || m_Inst.m_Nav.Free(p))
				return p;
		}
		return p;
	}
}
