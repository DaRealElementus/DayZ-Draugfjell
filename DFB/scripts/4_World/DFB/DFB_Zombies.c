enum DFB_Mode
{
	WANDER,		// shuffle around the hallways
	GOTO,		// heard something, or part of a rush
	RAID,		// going for a generator
	HUNT		// chasing a player
}

// Server-side steering for one infected inside the bunker. DayZ builds no reliable navmesh for buildings that a
// script spawns at runtime, so inside the bunker the infected follow the room graph instead.
class DFB_Brain
{
	static const float REACH = 1.75;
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

	void SetGoal(vector lpos, int area, int mode, float memory)
	{
		m_Goal = lpos;
		m_GoalArea = area;
		m_Called = false;
		m_Mode = mode;
		m_Memory = memory;
	}

	void Hunt(PlayerBase player, float memory)
	{
		if (m_Frozen)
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
		return g_Game.GetTickTime() - m_SeenAt > 2.5;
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

		if (m_Mode == DFB_Mode.HUNT)
		{
			if (!m_Target || !m_Target.IsAlive() || (m_Memory <= 0 && !m_Fixed))
			{
				m_Target = null;
				PickWander();
				return;
			}
			int targetArea = m_Inst.AreaAt(m_Target.GetPosition());
			if (targetArea < 0)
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
		if (m_Area < 0)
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
		if (someone && someone.m_DfbGhost)
			return false;
		vector theirs = m_Inst.ToLocal(victim.GetPosition());
		vector mine = m_Inst.ToLocal(m_Z.GetPosition());
		if (!m_Inst.NoWallBetween(mine, m_Inst.m_Layout.AreaAt(mine), theirs, m_Inst.m_Layout.AreaAt(theirs)))
			return false;
		return !DFB_Util.Blocked(m_Z, victim);
	}

	//! movement, every simulation step while the infected can walk
	void Steer(float dt)
	{
		DayZInfectedInputController ctrl = m_Z.GetInputController();
		if (!ctrl)
			return;
		if (m_Cooldown > 0)
			m_Cooldown -= dt;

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
		if (m_Mode == DFB_Mode.HUNT || (m_Fixed && m_Mode == DFB_Mode.GOTO))
			speed = 3;
		speed = Math.Min(speed, m_MaxSpeed);

		if (!m_Blocker)
			aim = Around(here, aim, dt);
		vector to = Flat(aim) - Flat(here);
		float dist = vector.Distance(Flat(m_Goal), Flat(here));

		if (m_Mode == DFB_Mode.HUNT && m_Target)
		{
			float gap = vector.Distance(Flat(m_Target.GetPosition()), Flat(pos));
			if (gap >= REACH)
				m_Walled = false;
			if (gap < REACH && !m_Blocker && !HasLost() && CanTouchTarget(dt))
			{
				to = Flat(m_Target.GetPosition()) - Flat(pos);
				speed = 0;
			}
		}
		else if (m_Mode == DFB_Mode.RAID && m_Raid && m_Area == m_Raid.m_AreaIdx && dist < 0.9)
		{
			to = Flat(m_Raid.GetPosition()) - Flat(pos);
			m_BashTarget = m_Raid;
			speed = 0;
		}

		if (m_Blocker && m_Mode != DFB_Mode.WANDER)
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
			// a wandering infected turns away from closed doors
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
		if (m_Cooldown > 0)
			return false;
		// the game's own senses found somebody within arm's reach: that counts as noticing them
		if (m_Mode != DFB_Mode.HUNT)
		{
			DayZInfectedInputController senses = m_Z.GetInputController();
			PlayerBase near = null;
			if (senses)
				near = PlayerBase.Cast(senses.GetTargetEntity());
			if (near && near.IsAlive() && vector.Distance(near.GetPosition(), m_Z.GetPosition()) < REACH && (m_Keen || !DFB_Senses.Unseen(near)) && CanTouch(near))
				Hunt(near, 15);
		}
		EntityAI victim = m_BashTarget;
		float gap = 1.0;
		int pitch = 0;
		bool melee = false;
		if (!victim)
		{
			if (m_Mode != DFB_Mode.HUNT || !m_Target || !m_Target.IsAlive() || m_Blocker || HasLost())
				return false;
			gap = vector.Distance(m_Target.GetPosition(), m_Z.GetPosition());
			if (gap > REACH + 0.25)
				return false;
			victim = m_Target;
			pitch = m_Z.GetAttackPitch(victim);
			melee = true;
		}

		vector to = Flat(victim.GetPosition()) - Flat(m_Z.GetPosition());
		if (Math.AbsFloat(Math.DiffAngle(to.VectorToAngles()[0], m_Z.GetOrientation()[0])) > 40)
			return false;
		// last, because it is the expensive question; a miss waits a moment before asking again
		if (melee && !CanTouch(m_Target))
		{
			m_Cooldown = 0.25;
			return false;
		}

		DayZInfectedAttackType at = m_Z.GetDayZInfectedType().ChooseAttack(DayZInfectedAttackGroupType.FIGHT, gap, pitch);
		if (!at)
			at = m_Z.GetDayZInfectedType().ChooseAttack(DayZInfectedAttackGroupType.FIGHT, 1.0, 0);
		if (!at)
			return false;

		// vanilla code deals the damage to players; doors and machines are handled in OnAttackStep
		m_Z.m_ActualAttackType = at;
		m_Z.m_ActualTarget = null;
		if (melee)
			m_Z.m_ActualTarget = victim;
		m_HitDone = melee;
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
		float power = m_Z.DfbBashPower();
		DFB_Door door = DFB_Door.Cast(m_BashTarget);
		if (door)
			door.Bash(DFB_Config.Get().zombieHitOnDoor * power);
		DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(m_BashTarget);
		if (gen && DFB_Core.Get())
			DFB_Core.Get().OnGeneratorHit(gen, DFB_Config.Get().zombieHitOnGenerator * power);
	}
}

modded class ZombieBase
{
	DFB_Brain m_DfbBrain;		// owned by the director
	protected float m_DfbPool;	// extra health of the mutated infected, 0 = vanilla rules
	protected int m_DfbMindSent = -1;

	void DfbSetPool(float health)
	{
		m_DfbPool = health;
	}

	float DfbBashPower()
	{
		return 1;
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
				m_DfbBrain.OnAttackStep();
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

	//! the swing takes a moment: whoever got behind a wall or shut a door by then is not hit
	override bool FightLogic(int pCurrentCommandID, DayZInfectedInputController pInputController, float pDt)
	{
		if (m_DfbBrain && m_ActualTarget && pCurrentCommandID == DayZInfectedConstants.COMMANDID_ATTACK)
		{
			DayZInfectedCommandAttack swing = GetCommand_Attack();
			if (swing && swing.WasHit() && !m_DfbBrain.CanTouch(m_ActualTarget))
				m_ActualTarget = null;
		}
		return super.FightLogic(pCurrentCommandID, pInputController, pDt);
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

	override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		if (m_DfbPool > 0 && g_Game.IsServer() && damageResult && IsAlive())
		{
			float dmg = damageResult.GetDamage(dmgZone, "Health");
			string weapon = "";
			if (source)
				weapon = source.GetType();
			dmg *= DfbWound(dmgZone, ammo, weapon, damageType);
			m_DfbPool -= dmg;
			if (m_DfbBrain && source)
			{
				PlayerBase shooter = PlayerBase.Cast(source.GetHierarchyRootPlayer());
				if (shooter)
					m_DfbBrain.Hunt(shooter, 30);
			}
			if (m_DfbPool <= 0)
			{
				m_DfbPool = 0;
				SetHealth("", "", 0);
			}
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

//! the thing in the last lab: a mountain of flesh with a mouth in its chest and the heads of those it met
class DFB_Hulk extends DFB_Mutant
{
	static ref array<DFB_Hulk> s_Seen = new array<DFB_Hulk>;		// client
	static const float SHUDDER = 3;		// seconds, about as long as the roar

	protected ref array<float> m_Sizes = new array<float>;
	protected ScriptedLightBase m_Heat;
	protected float m_Shudder;
	protected bool m_Lit;
	protected bool m_Slammed;

	void DFB_Hulk()
	{
		if (g_Game && g_Game.IsServer())
			m_DfbPool = DFB_Config.Get().hulkHealth;
	}

	void ~DFB_Hulk()
	{
		if (s_Seen)
			s_Seen.RemoveItem(this);
		if (g_Game && m_Shudder > 0)
			g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.OnShudder);
		if (m_Heat && g_Game)
			m_Heat.Destroy();
	}

	override protected void PutOn()
	{
		s_Seen.Insert(this);
		vector front = GetDirection();
		Hang("DFB_GrowthBack", "Spine3", vector.Up, front);
		Hang("DFB_GrowthMaw", "Spine", vector.Up, front);
		// the face stays where the game thinks the head is, or nobody could hit it
		Hang("DFB_GrowthFace", "Head", vector.Up, front, 0, front * 0.12);
		// one arm that is far too big, and a bundle of something else
		vector right = Cross(vector.Up, front) * 0.3;
		HangBetween("DFB_GrowthArm", "RightArm", "RightForeArm", front, 0.28, right);
		HangBetween("DFB_GrowthFore", "RightForeArm", "RightHand", front, 0.26, right);
		Hang("DFB_GrowthClub", "RightHand", BoneAt("RightHand") - BoneAt("RightForeArm"), front, 0, right);
		HangBetween("DFB_GrowthArm", "LeftArm", "LeftForeArm", front, 0.28, right * -0.9);
		Hang("DFB_GrowthLash", "LeftForeArm", BoneAt("LeftHand") - BoneAt("LeftForeArm"), front, 0, right * -0.9);
		Leg("Left", front);
		Leg("Right", front);
		foreach (Object piece : m_Pieces)
			m_Sizes.Insert(piece.GetScale());
	}

	protected void Leg(string side, vector front)
	{
		HangBetween("DFB_GrowthThigh", side + "UpLeg", side + "Leg", front, 0.42);
		HangBetween("DFB_GrowthShin", side + "Leg", side + "Foot", front, 0.42);
		Hang("DFB_GrowthFoot", side + "Foot", front, vector.Up);
	}

	//! client: the roar came from here
	static void ShudderAt(vector where, PlayerBase player)
	{
		foreach (DFB_Hulk hulk : s_Seen)
		{
			if (hulk && hulk.IsAlive() && vector.Distance(hulk.GetPosition(), where) < 6)
				hulk.Shudder(player);
		}
	}

	void Shudder(PlayerBase player)
	{
		if (m_Shudder <= 0)
			g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(this.OnShudder);
		m_Shudder = SHUDDER;
		if (!m_Heat)
			m_Heat = ScriptedLightBase.CreateLight(DFB_HeatLight, GetPosition() + "0 1.4 0");
		if (player && player.GetCurrentCamera() && vector.Distance(player.GetPosition(), GetPosition()) < 25)
			player.GetCurrentCamera().SpawnCameraShake(1.1, 2, 6, 1.6);
	}

	//! the flesh swells, twitches and burns from inside, strongest in the middle of the roar
	protected void OnShudder(float dt)
	{
		m_Shudder -= dt;
		float part = Math.Clamp(1 - m_Shudder / SHUDDER, 0, 1);
		float force = Math.Sin(part * Math.PI);
		if (!IsAlive())
			m_Shudder = 0;
		bool lit = m_Shudder > 0 && Math.RandomFloat01() < 0.35 + force;
		for (int i = 0; i < m_Sizes.Count(); i++)
		{
			Object lump = m_Pieces.Get(i);
			if (!lump)
				continue;
			float size = m_Sizes.Get(i);
			if (m_Shudder > 0)
				size = size * (1 + force * Math.RandomFloat(0.02, 0.16));
			lump.SetScale(size);
			lump.Update();
			if (lit != m_Lit)
			{
				EntityAI skin = EntityAI.Cast(lump);
				if (skin)
					skin.SetObjectMaterial(0, HeatMaterial(lit));
			}
		}
		m_Lit = lit;
		if (m_Heat)
		{
			m_Heat.SetPosition(GetPosition() + "0 1.4 0");
			m_Heat.SetBrightnessTo(5 * force * Math.RandomFloat(0.6, 1));
		}
		if (m_Shudder > 0)
			return;
		if (m_Heat)
			m_Heat.Destroy();
		m_Heat = null;
		g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.OnShudder);
	}

	protected string HeatMaterial(bool lit)
	{
		if (lit)
			return "DFB\\data\\dfb_flesh_on.rvmat";
		return "DFB\\data\\dfb_flesh.rvmat";
	}

	//! bullets sink into all that flesh, a grenade does not
	override float DfbWound(string zone, string ammo, string weapon, int damageType)
	{
		if (damageType == DamageType.EXPLOSION)
			return 4;
		return super.DfbWound(zone, ammo, weapon, damageType);
	}

	override float DfbBashPower()
	{
		return 15;
	}

	override protected float DfbHeadFactor()
	{
		return 1.5;
	}

	//! every swing is a slam that hurts everyone in front of it
	override bool ModCommandHandlerInside(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
	{
		if (pCurrentCommandID != DayZInfectedConstants.COMMANDID_ATTACK)
			m_Slammed = false;
		else if (!m_Slammed && g_Game.IsServer())
		{
			DayZInfectedCommandAttack cmd = GetCommand_Attack();
			if (cmd && cmd.WasHit())
			{
				m_Slammed = true;
				if (DFB_Core.Get())
					DFB_Core.Get().Slam(this, 2.9, 30);
			}
		}
		return super.ModCommandHandlerInside(pDt, pCurrentCommandID, pCurrentCommandFinished);
	}
}
