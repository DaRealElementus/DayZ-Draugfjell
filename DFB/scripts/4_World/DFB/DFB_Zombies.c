enum DFB_Mode
{
	WANDER,		// shuffle around the hallways
	GOTO,		// heard something, or part of a rush
	RAID,		// going for a generator
	HUNT,		// chasing a player
	BRAWL		// at another infected: it obeys the Leash, or defends itself against one that does
}

// Server-side steering for one infected inside the bunker. DayZ builds no reliable navmesh for buildings that a
// script spawns at runtime, so inside the bunker the infected follow the room graph instead.
class DFB_Brain
{
	static const float REACH = 1.75;
	static const float STAND = 1.2;		// it comes this close, a swing can start sooner
	static const float STRIKE = 2.2;	// a swing that has started lands up to here: a quick step back still saves you
	// for "!bunker status"
	static int s_Swings;
	static int s_Landed;
	static int s_TooFar;
	static int s_Walled;
	static int s_Late;
	static int s_Silent;
	static const float LATEST = 0.65;	// seconds into a swing
	static const float REACH_DOOR = 1.7;

	ZombieBase m_Z;
	DFB_Instance m_Inst;
	int m_Mode = DFB_Mode.WANDER;
	PlayerBase m_Target;
	DFB_Station m_Raid;
	vector m_Goal;
	int m_GoalArea = -1;
	int m_Area = -1;
	int m_BornArea = -1;
	protected int m_HomeArea = -1;		// the room whose walls hold it
	float m_Memory;
	float m_Think;
	float m_Pause;
	float m_Lane;
	float m_MaxSpeed = 3;
	int m_Hole = -1;		// the rupture it came through
	bool m_Called;			// on its way to a gunshot
	float m_DeafUntil;		// just appeared: has not heard the fight it appeared in
	bool m_Fixed;			// intro horde: never gives up, never wanders
	bool m_Keen;			// needs no eyes: the Growth
	bool m_Still;			// film: stands where it was put, until it notices somebody
	bool m_Frozen;			// film: notices nobody until the cue
	bool m_Stay;			// placed by the quest: never cleaned up, keeps to its rooms
	protected float m_SeenAt;
	protected vector m_LastSeen;	// local, where the prey was noticed last

	protected DFB_Door m_Blocker;
	protected EntityAI m_BashTarget;
	protected bool m_HitDone;
	protected float m_Cooldown;
	protected vector m_LastPos;
	protected float m_StuckTimer;
	protected float m_Detour;
	protected float m_DetourYaw;
	protected vector m_StepPoint;
	protected float m_StepTimer;
	protected bool m_HasStep;
	protected float m_TouchTimer;
	protected bool m_Walled;		// the target is within reach, but behind something
	protected float m_LeashUntil;	// obeys until then
	protected PlayerBase m_Leader;
	protected ZombieBase m_Foe;
	protected float m_FoeUntil;
	static int s_PathBudget;		// searches left this server tick, refilled by the director

	void DFB_Brain(ZombieBase z, DFB_Instance inst)
	{
		m_Z = z;
		m_Inst = inst;
		m_Lane = Math.RandomFloat(-1, 1);
		m_Think = Math.RandomFloat(0, 0.5);
		m_LastPos = z.GetPosition();
		z.m_DfbBrain = this;
		// a few slow ones string the pack out instead of everybody arriving at once
		if (Math.RandomFloat01() < 0.22)
			m_MaxSpeed = 2;
	}

	bool Leashed()
	{
		return m_LeashUntil > g_Game.GetTickTime();
	}

	//! the Leash has hit it
	void Obey(PlayerBase leader, float seconds)
	{
		m_Leader = leader;
		m_LeashUntil = g_Game.GetTickTime() + seconds;
		m_Target = null;
		m_Raid = null;
		m_Foe = null;
		m_Think = 0;
		m_Z.DfbSetTame(true);
		PickWander();
	}

	//! bitten by another one
	void Provoke(ZombieBase biter)
	{
		if (m_Frozen || Leashed())
			return;
		m_Foe = biter;
		m_FoeUntil = g_Game.GetTickTime() + 8;
	}

	//! the leashed look for others and otherwise stay with whoever leads them. The bitten only defend themselves
	protected void Brawl()
	{
		if (Leashed())
		{
			if (!m_Foe || !m_Foe.IsAlive())
				m_Foe = null;
			if (!m_Foe && DFB_Core.Get() && DFB_Core.Get().m_Bunker == m_Inst)
				m_Foe = DFB_Core.Get().m_Director.NearestFoe(this, 18);
		}
		else if (!m_Foe || !m_Foe.IsAlive() || m_FoeUntil < g_Game.GetTickTime())
			m_Foe = null;
		if (m_Foe)
		{
			m_Goal = m_Inst.ToLocal(m_Foe.GetPosition());
			m_GoalArea = m_Inst.m_Layout.AreaAt(m_Goal);
			m_Mode = DFB_Mode.BRAWL;
			return;
		}
		PickWander();
		if (!Leashed() || !m_Leader || !m_Leader.IsAlive())
			return;
		m_Goal = m_Inst.ToLocal(m_Leader.GetPosition());
		m_GoalArea = m_Inst.m_Layout.AreaAt(m_Goal);
		m_Pause = 0;
		if (vector.Distance(m_Leader.GetPosition(), m_Z.GetPosition()) < 2.6)
			m_Pause = 1;
		else
			m_Mode = DFB_Mode.GOTO;
	}

	void SetGoal(vector lpos, int area, int mode, float memory)
	{
		if (Leashed())
			return;
		// this one does not care
		if (mode != DFB_Mode.WANDER && m_Z.DfbCalm())
			return;
		m_Goal = lpos;
		m_GoalArea = area;
		m_Called = false;
		m_Mode = mode;
		m_Memory = memory;
	}

	void Hunt(PlayerBase player, float memory)
	{
		if (m_Frozen || Leashed() || m_Z.DfbCalm())
			return;
		m_Target = player;
		m_Mode = DFB_Mode.HUNT;
		m_Memory = memory;
		m_Raid = null;
		m_SeenAt = g_Game.GetTickTime();
		m_LastSeen = m_Inst.ToLocal(player.GetPosition());
	}

	//! the prey has gone quiet in the dark
	bool HasLost()
	{
		if (m_Fixed || m_Keen || DFB_Config.Get().stealth == 0 || !m_Target || m_Target.m_DfbLit)
			return false;
		float patience = 2.5;
		// not a sound any more
		if (m_Target.m_DfbHolding)
			patience = 1.2;
		return g_Game.GetTickTime() - m_SeenAt > patience;
	}

	bool IsAggressive()
	{
		return m_Mode != DFB_Mode.WANDER;
	}

	//! decisions, a few times a second
	void Think(float dt)
	{
		m_Memory -= dt;
		m_Area = m_Inst.AreaAt(m_Z.GetPosition());
		if (m_LeashUntil > 0 && !Leashed())
		{
			m_LeashUntil = 0;
			m_Foe = null;
			m_Z.DfbSetTame(false);
			PickWander();
			return;
		}
		if (Leashed() || m_Foe || m_Mode == DFB_Mode.BRAWL)
		{
			Brawl();
			return;
		}
		if (m_Mode != DFB_Mode.WANDER && m_Z.DfbCalm())
		{
			m_Target = null;
			PickWander();
			return;
		}

		if (m_Mode == DFB_Mode.HUNT)
		{
			if (!m_Target || !m_Target.IsAlive() || m_Target.DfbSpared() || (m_Memory <= 0 && !m_Fixed))
			{
				m_Target = null;
				PickWander();
				return;
			}
			int targetArea = m_Inst.AreaAt(m_Target.GetPosition());
			// gone, or taken away by the tram
			if (targetArea < 0 || (m_Area >= 0 && m_Inst.m_Layout.RouteLength(m_Area, targetArea) > 99999))
			{
				m_Target = null;
				PickWander();
				return;
			}
			if (HasLost())
			{
				// to where it was last, then stand there and listen
				m_Goal = m_LastSeen;
				m_GoalArea = m_Inst.m_Layout.AreaAt(m_LastSeen);
				m_Memory = Math.Min(m_Memory, 7);
				if (m_GoalArea < 0 || vector.Distance(Flat(m_Inst.ToLocal(m_Z.GetPosition())), Flat(m_LastSeen)) < 1.3)
				{
					m_Target = null;
					PickWander();
					m_Pause = Math.RandomFloat(3, 7);
				}
				return;
			}
			m_Goal = m_Inst.ToLocal(m_Target.GetPosition());
			m_GoalArea = targetArea;
			return;
		}

		if (m_Mode == DFB_Mode.RAID)
		{
			DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(m_Raid);
			if (!gen || !gen.IsRunning() || m_Memory <= 0)
			{
				m_Raid = null;
				PickWander();
			}
			return;
		}

		float left = vector.Distance(Flat(m_Inst.ToLocal(m_Z.GetPosition())), Flat(m_Goal));
		if (m_Mode == DFB_Mode.GOTO)
		{
			if (m_Memory <= 0 || left < 1.5)
				PickWander();
			return;
		}
		if (m_GoalArea < 0 || left < 1.2 || m_Memory <= 0)
			PickWander();
	}

	void PickWander()
	{
		m_Mode = DFB_Mode.WANDER;
		m_Memory = Math.RandomFloat(15, 40);
		m_Pause = Math.RandomFloat(0, 9);
		m_GoalArea = m_Area;
		if (m_Area < 0 || m_Inst.Area(m_Area).m_Portals.Count() == 0)
			return;
		// drift into a neighbouring hallway now and then
		DFB_AreaDef here = m_Inst.Area(m_Area);
		if (here.m_Room != DFB_Room.HALL || Math.RandomFloat01() < 0.35)
		{
			DFB_PortalDef p = m_Inst.m_Layout.m_Portals.Get(here.m_Portals.GetRandomElement());
			int other = p.Other(m_Area);
			if (m_Stay && (m_Inst.Area(other).IsWet() != here.IsWet() || m_Inst.Area(other).m_Tier != here.m_Tier) && !here.IsWet())
				other = m_Area;
			if (m_Stay && here.IsWet() && !m_Inst.Area(other).IsWet())
				other = m_Area;
			if (m_Inst.Area(other).m_Room == here.m_Room || m_Inst.Area(other).m_Room == DFB_Room.HALL)
			{
				if (p.m_Kind == DFB_PortalKind.OPEN && !m_Inst.IsPeaceful(other))
					m_GoalArea = other;
			}
		}
		m_Goal = m_Inst.FreePoint(m_GoalArea, 0.8);
	}

	protected vector Flat(vector v)
	{
		v[1] = 0;
		return v;
	}

	//! Turning an infected by script can push it into a wall, and so can the leap of an attack. Runs every step.
	void Keep()
	{
		vector here = m_Inst.ToLocal(m_Z.GetPosition());
		int home = m_HomeArea;
		vector good = m_Inst.KeepInside(here, home);
		m_HomeArea = home;
		if (vector.Distance(here, good) > 0.02)
			m_Z.SetPosition(m_Inst.ToWorld(good));
	}

	//! CanTouch for every step: asks again a few times a second only
	protected bool CanTouchTarget(float dt)
	{
		m_TouchTimer -= dt;
		if (m_TouchTimer <= 0)
		{
			m_TouchTimer = 0.25;
			m_Walled = !CanTouch(m_Target);
		}
		return !m_Walled;
	}

	//! rooms and doors first, then whatever stands in the way inside the room: huts, fences, bars, the side of a tram
	bool CanTouch(EntityAI victim)
	{
		if (!victim || m_Frozen)
			return false;
		PlayerBase someone = PlayerBase.Cast(victim);
		if (someone && someone.DfbSpared())
			return false;
		vector theirs = m_Inst.ToLocal(victim.GetPosition());
		vector mine = m_Inst.ToLocal(m_Z.GetPosition());
		if (!m_Inst.NoWallBetween(mine, m_Inst.m_Layout.AreaAt(mine), theirs, m_Inst.m_Layout.AreaAt(theirs)))
			return false;
		// chest to chest there is no room for anything in between
		if (vector.Distance(mine, theirs) < 1)
			return true;
		return !DFB_Util.Blocked(m_Z, victim);
	}

	//! for "!bunker why": what this one thinks of that player
	string Explain(PlayerBase player)
	{
		vector zp = m_Z.GetPosition();
		vector pp = player.GetPosition();
		string msg = m_Z.GetType() + " at " + vector.Distance(zp, pp).ToString() + " m";
		if (m_Mode == DFB_Mode.HUNT && m_Target == player)
			msg += ", hunts you";
		else if (m_Mode == DFB_Mode.HUNT)
			msg += ", hunts somebody else";
		else
			msg += ", is not hunting, mode " + m_Mode.ToString();
		msg += ", notices you up to " + DFB_Senses.Reach(player).ToString() + " m";
		if (m_Frozen)
			msg += ", FROZEN for a film scene";
		if (HasLost())
			msg += ", has lost you";
		int home = m_Inst.AreaAt(zp);
		int yours = m_Inst.AreaAt(pp);
		msg += ", rooms " + home.ToString() + " and " + yours.ToString();
		if (!m_Inst.NoWallBetween(m_Inst.ToLocal(zp), home, m_Inst.ToLocal(pp), yours))
			msg += ", WALL between the rooms";
		if (DFB_Util.Blocked(m_Z, player))
			msg += ", BLOCKED by " + DFB_Util.s_InTheWay;
		vector to = Flat(pp) - Flat(zp);
		float off = Math.AbsFloat(Math.DiffAngle(to.VectorToAngles()[0], m_Z.GetOrientation()[0]));
		msg += ", turned away " + Math.Round(off).ToString() + " degrees, waits " + m_Cooldown.ToString() + " s";
		if (m_Blocker)
			msg += ", busy with a door";
		return msg;
	}

	//! movement, every simulation step while the infected can walk
	void Steer(float dt)
	{
		DayZInfectedInputController ctrl = m_Z.GetInputController();
		if (!ctrl)
			return;
		if (m_Cooldown > 0)
			m_Cooldown -= dt;
		// both feet on the ground while the fist comes down: whoever sees it coming can step aside
		if (m_Z.DfbSwinging() || m_Z.DfbIsHeld() || m_Z.DfbRests(dt))
		{
			ctrl.OverrideMovementSpeed(true, 0);
			return;
		}

		vector pos = m_Z.GetPosition();
		vector here = m_Inst.ToLocal(pos);
		m_BashTarget = null;
		m_Blocker = null;

		if (m_Area < 0 || m_GoalArea < 0)
		{
			ctrl.OverrideMovementSpeed(true, 0);
			return;
		}

		if (m_Mode == DFB_Mode.WANDER && (m_Pause > 0 || m_Still))
		{
			m_Pause -= dt;
			ctrl.OverrideMovementSpeed(true, 0);
			return;
		}

		vector aim = m_Inst.Waypoint(here, m_Area, m_Goal, m_GoalArea, m_Lane, m_Blocker);
		if (!m_Blocker && m_Z.DfbHugsWalls())
			aim = AlongWall(here, aim);
		float speed = 1;
		if (m_Mode == DFB_Mode.GOTO || m_Mode == DFB_Mode.RAID)
			speed = 2;
		if (m_Mode == DFB_Mode.HUNT || m_Mode == DFB_Mode.BRAWL || (m_Fixed && m_Mode == DFB_Mode.GOTO))
			speed = 3;
		speed = Math.Min(speed, Math.Min(m_MaxSpeed, m_Z.DfbTopSpeed()));

		if (!m_Blocker)
			aim = Around(here, aim, dt);
		vector to = Flat(aim) - Flat(here);
		float dist = vector.Distance(Flat(m_Goal), Flat(here));

		if (m_Mode == DFB_Mode.HUNT && m_Target)
		{
			float gap = vector.Distance(Flat(m_Target.GetPosition()), Flat(pos));
			float reach = m_Z.DfbReach();
			if (gap >= reach)
				m_Walled = false;
			if (gap < reach && !m_Blocker && !HasLost() && CanTouchTarget(dt))
			{
				to = Flat(m_Target.GetPosition()) - Flat(pos);
				if (m_Z.DfbOwnSwing() || gap < STAND)
					speed = 0;
				else
					speed = Math.Min(speed, 2);
			}
		}
		else if (m_Mode == DFB_Mode.BRAWL && m_Foe)
		{
			vector toFoe = Flat(m_Foe.GetPosition()) - Flat(pos);
			if (toFoe.Length() < m_Z.DfbReach() && !m_Blocker)
			{
				to = toFoe;
				if (m_Z.DfbOwnSwing() || toFoe.Length() < STAND)
					speed = 0;
			}
		}
		else if (m_Mode == DFB_Mode.RAID && m_Raid && m_Area == m_Raid.m_AreaIdx && dist < 0.9)
		{
			to = Flat(m_Raid.GetPosition()) - Flat(pos);
			m_BashTarget = m_Raid;
			speed = 0;
		}

		if (m_Blocker && m_Mode != DFB_Mode.WANDER && m_Mode != DFB_Mode.BRAWL && !Leashed())
		{
			vector toDoor = Flat(m_Blocker.GetPosition()) - Flat(pos);
			if (toDoor.Length() < REACH_DOOR)
			{
				to = toDoor;
				m_BashTarget = m_Blocker;
				speed = 0;
			}
		}
		else if (m_Blocker)
		{
			// a wandering infected turns away from closed doors, and so does one that obeys
			m_Foe = null;
			PickWander();
			return;
		}

		if (to.Length() > 0.05)
			Face(to, dt, speed);

		Unstick(dt, pos, speed);
		ctrl.OverrideMovementSpeed(true, speed);
	}

	//! a crawler goes down a corridor along one of its walls and only leaves it for a doorway or for its prey
	protected vector AlongWall(vector here, vector aim)
	{
		DFB_AreaDef def = m_Inst.Area(m_Area);
		if (def.IsCar())
			return aim;
		int axis = 0;
		int side = 2;
		float lo = def.m_Z0;
		float hi = def.m_Z1;
		if (def.m_X1 - def.m_X0 < def.m_Z1 - def.m_Z0)
		{
			axis = 2;
			side = 0;
			lo = def.m_X0;
			hi = def.m_X1;
		}
		float ahead = aim[axis] - here[axis];
		if (hi - lo > 6 || Math.AbsFloat(ahead) < 3)
			return aim;
		vector p = here;
		p[axis] = here[axis] + Math.Clamp(ahead, -1.8, 1.8);
		p[side] = hi - 0.55;
		if (m_Lane < 0)
			p[side] = lo + 0.55;
		if (m_Inst.m_Nav && !m_Inst.m_Nav.Free(p))
			return aim;
		return p;
	}

	//! first leg of the way round whatever furniture stands between here and the aim
	protected vector Around(vector here, vector aim, float dt)
	{
		m_StepTimer -= dt;
		DFB_Nav nav = m_Inst.m_Nav;
		if (!nav || (vector.Distance(Flat(here), Flat(aim)) < 1.6 && !m_Walled) || m_Area >= m_Inst.m_Layout.m_Areas.Count())
			return aim;
		if (m_Inst.Area(m_Area).IsCar())
			return aim;
		if (m_StepTimer > 0)
		{
			if (!m_HasStep)
				return aim;
			if (vector.Distance(Flat(here), Flat(m_StepPoint)) > 0.45)
				return m_StepPoint;
		}
		if (nav.Clear(here, aim))
		{
			m_HasStep = false;
			m_StepTimer = Math.RandomFloat(0.3, 0.5);
			return aim;
		}
		if (s_PathBudget <= 0)
		{
			if (m_HasStep)
				return m_StepPoint;
			return aim;
		}
		s_PathBudget--;
		m_StepPoint = nav.NextPoint(here, aim, m_Inst.Area(m_Area));
		m_HasStep = true;
		m_StepTimer = Math.RandomFloat(0.7, 1.1);
		return m_StepPoint;
	}

	protected void Face(vector to, float dt, out float speed)
	{
		float want = to.VectorToAngles()[0];
		if (m_Detour > 0)
		{
			m_Detour -= dt;
			want += m_DetourYaw;
		}
		float cur = m_Z.GetOrientation()[0];
		float diff = Math.DiffAngle(want, cur);
		float step = 260 * dt;
		if (m_Mode == DFB_Mode.WANDER)
			step = 110 * dt;
		if (Math.AbsFloat(diff) > 75 && speed > 1)
			speed = 1;
		if (Math.AbsFloat(diff) < 2)
			return;
		m_Z.SetOrientation(Vector(cur + Math.Clamp(diff, -step, step), 0, 0));
	}

	//! walk around furniture and each other
	protected void Unstick(float dt, vector pos, float speed)
	{
		m_StuckTimer += dt;
		if (m_StuckTimer < 0.8)
			return;
		float moved = vector.Distance(pos, m_LastPos);
		m_LastPos = pos;
		m_StuckTimer = 0;
		if (speed < 1 || moved > 0.3 || m_Detour > 0)
			return;
		m_Detour = Math.RandomFloat(0.5, 1.1);
		m_DetourYaw = Math.RandomFloat(45, 100);
		if (Math.RandomFloat01() < 0.5)
			m_DetourYaw = -m_DetourYaw;
	}

	//! returns true when an attack was started this step
	bool TryAttack()
	{
		if (m_Cooldown > 0 || m_Z.DfbIsHeld())
			return false;
		// the game's own senses found somebody within arm's reach: that counts as noticing them
		if (m_Mode != DFB_Mode.HUNT && m_Mode != DFB_Mode.BRAWL && !Leashed())
		{
			DayZInfectedInputController senses = m_Z.GetInputController();
			PlayerBase near = null;
			if (senses)
				near = PlayerBase.Cast(senses.GetTargetEntity());
			if (near && near.IsAlive() && vector.Distance(near.GetPosition(), m_Z.GetPosition()) < m_Z.DfbReach() && (m_Keen || !DFB_Senses.Unseen(near)) && CanTouch(near))
				Hunt(near, 15);
		}
		EntityAI victim = m_BashTarget;
		float gap = 1.0;
		int pitch = 0;
		bool melee = false;
		if (!victim && m_Mode == DFB_Mode.BRAWL)
		{
			if (!m_Foe || !m_Foe.IsAlive())
				return false;
			gap = vector.Distance(m_Foe.GetPosition(), m_Z.GetPosition());
			if (gap > m_Z.DfbReach() + 0.25)
				return false;
			victim = m_Foe;
			melee = true;
		}
		if (!victim)
		{
			if (m_Mode != DFB_Mode.HUNT || !m_Target || !m_Target.IsAlive() || m_Blocker || HasLost())
				return false;
			gap = vector.Distance(m_Target.GetPosition(), m_Z.GetPosition());
			if (gap > m_Z.DfbReach() + 0.25)
				return false;
			victim = m_Target;
			pitch = m_Z.GetAttackPitch(victim);
			melee = true;
		}

		vector to = Flat(victim.GetPosition()) - Flat(m_Z.GetPosition());
		if (Math.AbsFloat(Math.DiffAngle(to.VectorToAngles()[0], m_Z.GetOrientation()[0])) > 40)
			return false;
		// last, because it is the expensive question; a miss waits a moment before asking again
		if (melee && !CanTouch(victim))
		{
			m_Cooldown = 0.25;
			return false;
		}

		// a giant has a swing of its own
		if (m_Z.DfbOwnSwing())
		{
			m_HitDone = true;
			m_Cooldown = 2.2 + Math.RandomFloat(0.2, 0.9);
			m_Z.DfbSwing(m_BashTarget);
			return true;
		}

		DayZInfectedAttackType at = m_Z.GetDayZInfectedType().ChooseAttack(DayZInfectedAttackGroupType.FIGHT, Math.Min(gap, 1.6), pitch);
		if (!at)
			at = m_Z.GetDayZInfectedType().ChooseAttack(DayZInfectedAttackGroupType.FIGHT, 1.0, 0);
		if (!at)
			return false;

		// ZombieBase.FightLogic deals the damage to players; doors and machines are handled in OnAttackStep
		m_Z.m_ActualAttackType = at;
		m_Z.m_ActualTarget = null;
		if (melee)
			m_Z.DfbAim(victim);
		else
			m_Z.DfbAim(null);
		m_HitDone = melee;
		if (melee)
			s_Swings++;
		m_Cooldown = at.m_Cooldown + Math.RandomFloat(0.1, 0.6);
		m_Z.StartCommand_Attack(victim, at.m_Type, at.m_Subtype);
		return true;
	}

	//! while the attack animation plays
	void OnAttackStep()
	{
		if (m_HitDone)
			return;
		DayZInfectedCommandAttack cmd = m_Z.GetCommand_Attack();
		if (!cmd || !cmd.WasHit())
			return;
		m_HitDone = true;
		Smash(m_BashTarget);
	}

	//! doors and machines
	void Smash(EntityAI thing)
	{
		float power = m_Z.DfbBashPower();
		DFB_Door door = DFB_Door.Cast(thing);
		if (door)
			door.Bash(DFB_Config.Get().zombieHitOnDoor * power);
		DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(thing);
		if (gen && DFB_Core.Get())
			DFB_Core.Get().OnGeneratorHit(gen, DFB_Config.Get().zombieHitOnGenerator * power);
	}
}

modded class ZombieBase
{
	DFB_Brain m_DfbBrain;		// owned by the director
	protected float m_DfbPool;	// extra health of the mutated infected, 0 = vanilla rules
	protected int m_DfbMindSent = -1;
	protected float m_DfbLastHit = -10;
	protected EntityAI m_DfbPrey;	// the swing that plays is meant for this one
	protected float m_DfbSwung;
	protected float m_DfbHeldUntil;
	protected bool m_DfbTame;				// synced
	protected ScriptedLightBase m_DfbTameLight;	// client

	void DfbAddPool(float health)
	{
		if (m_DfbPool > 0)
			m_DfbPool += health;
	}

	void DfbSetPool(float health)
	{
		m_DfbPool = health;
	}

	float DfbBashPower()
	{
		return 1;
	}

	override void Init()
	{
		super.Init();
		RegisterNetSyncVariableBool("m_DfbTame");
	}

	//! server: stands still and does not swing, for so long
	void DfbHoldFor(bool hold, float seconds)
	{
		float until = g_Game.GetTickTime() + seconds;
		if (hold && until > m_DfbHeldUntil)
			m_DfbHeldUntil = until;
	}

	bool DfbIsHeld()
	{
		return m_DfbHeldUntil > g_Game.GetTickTime();
	}

	void DfbSetTame(bool tame)
	{
		if (m_DfbTame == tame)
			return;
		m_DfbTame = tame;
		SetSynchDirty();
	}

	bool DfbIsTame()
	{
		return m_DfbTame;
	}

	//! server: another infected has hit it
	void DfbBitten(ZombieBase biter, float dmg)
	{
		if (!IsAlive())
			return;
		if (m_DfbBrain)
			m_DfbBrain.Provoke(biter);
		if (m_DfbPool > 0)
			DfbHurt(dmg, null);
		else
			DecreaseHealth("", "Health", dmg);
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		if (g_Game.IsDedicatedServer())
			return;
		bool lit = m_DfbTame && IsAlive();
		if (lit && !m_DfbTameLight)
		{
			m_DfbTameLight = ScriptedLightBase.CreateLight(DFB_TameLight, GetPosition());
			if (m_DfbTameLight)
				m_DfbTameLight.AttachOnObject(this, "0 1.5 0.35");
		}
		else if (!lit && m_DfbTameLight)
		{
			m_DfbTameLight.Destroy();
			m_DfbTameLight = null;
		}
	}

	override void EEDelete(EntityAI parent)
	{
		if (m_DfbTameLight)
			m_DfbTameLight.Destroy();
		m_DfbTameLight = null;
		super.EEDelete(parent);
	}

	//! from how far it strikes
	float DfbReach()
	{
		return DFB_Brain.REACH;
	}

	float DfbTopSpeed()
	{
		return 3;
	}

	//! server: does not hunt, whatever it sees or hears
	bool DfbCalm()
	{
		return false;
	}

	//! server: stands still for now
	bool DfbRests(float dt)
	{
		return false;
	}

	bool DfbOwnSwing()
	{
		return false;
	}

	bool DfbSwinging()
	{
		return false;
	}

	void DfbSwing(EntityAI thing)
	{
	}

	protected float DfbHeadFactor()
	{
		return 1;
	}

	//! how much of a hit counts, for those with a pool of their own
	float DfbWound(string zone, string ammo, string weapon, int damageType)
	{
		if (zone == "Head")
			return DfbHeadFactor();
		return 1;
	}

	bool DfbHugsWalls()
	{
		return false;
	}

	override bool ModCommandHandlerBefore(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
	{
		if (m_DfbBrain && IsAlive())
			m_DfbBrain.Keep();
		if (m_DfbBrain && IsAlive() && pCurrentCommandID == DayZInfectedConstants.COMMANDID_MOVE && !pCurrentCommandFinished)
			m_DfbBrain.Steer(pDt);
		return super.ModCommandHandlerBefore(pDt, pCurrentCommandID, pCurrentCommandFinished);
	}

	override bool ModCommandHandlerInside(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
	{
		if (m_DfbBrain && IsAlive())
		{
			if (pCurrentCommandID == DayZInfectedConstants.COMMANDID_ATTACK)
			{
				m_DfbBrain.OnAttackStep();
				DfbSwingStep(pDt);
			}
			else if (pCurrentCommandID == DayZInfectedConstants.COMMANDID_MOVE && !m_DamageHitToProcess && m_DfbBrain.TryAttack())
				return true;
		}
		return super.ModCommandHandlerInside(pDt, pCurrentCommandID, pCurrentCommandFinished);
	}

	//! The game's own attacks know nothing about our walls. In the bunker every attack starts in DFB_Brain.TryAttack.
	override bool ChaseAttackLogic(int pCurrentCommandID, DayZInfectedInputController pInputController, float pDt)
	{
		if (m_DfbBrain)
			return false;
		return super.ChaseAttackLogic(pCurrentCommandID, pInputController, pDt);
	}

	override bool FightAttackLogic(int pCurrentCommandID, DayZInfectedInputController pInputController, float pDt)
	{
		if (m_DfbBrain)
			return false;
		return super.FightAttackLogic(pCurrentCommandID, pInputController, pDt);
	}

	//! While the swing plays. The game's own code is kept out of it: it only counts hits up to 1.4 or 1.7 m, and asking WasHit() here
	//! seems to use up the answer it waits for. Every swing comes down once, at the latest after LATEST seconds.
	protected void DfbSwingStep(float dt)
	{
		if (!m_DfbPrey)
			return;
		m_ActualTarget = null;
		m_DfbSwung += dt;
		DayZInfectedCommandAttack swing = GetCommand_Attack();
		bool down = swing && swing.WasHit();
		if (!down && m_DfbSwung < DFB_Brain.LATEST)
			return;
		if (!down)
			DFB_Brain.s_Late++;
		EntityAI prey = m_DfbPrey;
		m_DfbPrey = null;
		DfbStrike(prey);
	}

	//! server: a swing at this one has begun
	void DfbAim(EntityAI prey)
	{
		m_DfbPrey = prey;
		m_DfbSwung = 0;
	}

	//! server: the hand comes down on this one, the same way the game does it
	protected void DfbStrike(EntityAI victim)
	{
		if (!g_Game.IsServer() || !m_ActualAttackType)
			return;
		if (vector.Distance(victim.GetPosition(), GetPosition()) > DFB_Brain.STRIKE)
		{
			DFB_Brain.s_TooFar++;
			return;
		}
		if (!m_DfbBrain.CanTouch(victim))
		{
			DFB_Brain.s_Walled++;
			return;
		}
		ZombieBase other = ZombieBase.Cast(victim);
		if (other)
		{
			other.DfbBitten(this, 34 * DfbBashPower());
			return;
		}
		string ammo = m_ActualAttackType.m_AmmoType;
		if (ammo == "")
			ammo = "MeleeZombie";
		bool blocked = false;
		PlayerBase player = PlayerBase.Cast(victim);
		if (player && player.GetMeleeFightLogic() && player.GetMeleeFightLogic().IsInBlock())
		{
			float off = Math.RAD2DEG * Math.AbsFloat(Math3D.AngleFromPosition(player.GetPosition(), MiscGameplayFunctions.GetHeadingVector(player), GetPosition()));
			if (off <= GameConstants.AI_MAX_BLOCKABLE_ANGLE)
			{
				blocked = true;
				ammo = "Dummy_Light";
				if (m_ActualAttackType.m_IsHeavy == 1)
					ammo = "MeleeZombie";
			}
		}
		DFB_Brain.s_Landed++;
		if (player)
			player.m_DfbStruck = false;
		DamageSystem.CloseCombatDamageName(this, victim, victim.GetHitComponentForAI(), ammo, victim.ModelToWorld(victim.GetDefaultHitPosition()));
		if (player && !blocked)
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(player.DfbFelt, 200, false);
	}

	// clients pick growls and screams from the synced mind state
	override bool HandleMindStateChange(int pCurrentCommandID, DayZInfectedInputController pInputController, float pDt)
	{
		bool result = super.HandleMindStateChange(pCurrentCommandID, pInputController, pDt);
		if (m_DfbBrain && m_DfbBrain.IsAggressive() && m_MindState < DayZInfectedConstants.MINDSTATE_CHASE)
		{
			m_MindState = DayZInfectedConstants.MINDSTATE_CHASE;
			if (m_DfbMindSent != m_MindState)
				SetSynchDirty();
		}
		m_DfbMindSent = m_MindState;
		return result;
	}

	void DfbHurt(float dmg, PlayerBase shooter)
	{
		m_DfbPool -= dmg;
		if (m_DfbBrain && shooter)
			m_DfbBrain.Hunt(shooter, 30);
		if (m_DfbPool > 0)
			return;
		m_DfbPool = 0;
		SetHealth("", "", 0);
	}

	override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		if (m_DfbPool > 0 && g_Game.IsServer() && damageResult && IsAlive())
		{
			float dmg = damageResult.GetDamage(dmgZone, "Health");
			string weapon = "";
			if (source)
				weapon = source.GetType();
			dmg *= DfbWound(dmgZone, ammo, weapon, damageType);
			PlayerBase shooter = null;
			if (source)
				shooter = PlayerBase.Cast(source.GetHierarchyRootPlayer());
			m_DfbLastHit = g_Game.GetTickTime();
			DfbHurt(dmg, shooter);
			return false;
		}
		return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}
}

//! "protozombie": wears a plain survivor body (see config.cpp), sprints, takes a lot of body shots
class DFB_ProtoZombie extends ZombieMaleBase
{
	void DFB_ProtoZombie()
	{
		if (g_Game && g_Game.IsServer())
			m_DfbPool = DFB_Config.Get().protoHealth;
	}

	override protected float DfbHeadFactor()
	{
		return 3;
	}

	override float DfbBashPower()
	{
		return 2;
	}
}
