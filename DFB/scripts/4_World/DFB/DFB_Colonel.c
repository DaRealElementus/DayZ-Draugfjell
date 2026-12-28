// The colonel. He ran Project Draug, took every dose himself and is the only one who kept his mind, so his own men locked him in.
// He has the body of a player, which the game cannot steer by itself: the server presses the keys here. The rifle in his hands
// is for show. When he fires, whether he hits and what it costs is decided in Shot(), so that three things hold every time: you hear
// him take aim before he fires, a wall or a sandbag between you stops every bullet, and who keeps moving is hard to hit.
// colonelBody = 0 in config.json gives him the body of an infected instead, with the same rifle.
class DFB_Colonel
{
	static const int LOCKED = 0;
	static const int WAKING = 1;
	static const int LOOSE = 2;

	// what he is doing when loose
	static const int WATCH = 0;
	static const int WALK = 1;
	static const int AIM = 2;
	static const int BURST = 3;

	static const float AIM_TIME = 0.95;
	static const float LEASH_WARN = 1.6;
	static const float SIGHT = 45;

	protected DFB_Core m_Core;
	protected DFB_Instance m_Inst;
	PlayerBase m_Man;
	ZombieBase m_Zed;
	protected EntityAI m_Device;		// the Leash on his back
	int m_State;
	bool m_Dead;

	protected float m_Pool;
	protected float m_Full;
	protected float m_NextRetreat;		// health at which he falls back again

	protected int m_Act;
	protected float m_Timer;
	protected float m_Rest;				// until he may aim again
	protected float m_Held;				// how long he has had the target in sight
	protected int m_Shots;
	protected bool m_WithLeash;
	protected float m_NextLeash;
	protected PlayerBase m_Prey;
	protected float m_LookTimer;
	protected bool m_Sees;

	// walking
	protected vector m_Goal;			// local
	protected int m_GoalArea = -1;
	protected bool m_Walks;
	protected vector m_Exit;			// in front of the chamber
	protected bool m_Leaving;
	protected float m_LeaveBy;
	protected bool m_Hurries;
	protected vector m_Step;
	protected float m_StepIn;
	protected float m_Yaw;
	protected bool m_Raise;
	protected vector m_TryFrom;
	protected float m_TryFor;
	protected int m_Stuck;
	protected bool m_Walked;			// his own feet have carried him before
	protected bool m_Glide;				// they do not: the server pushes him along
	protected float m_DrivenAt;
	protected float m_HeadedAt;

	void DFB_Colonel(DFB_Core core)
	{
		m_Core = core;
		m_Inst = core.m_Bunker;
	}

	EntityAI Body()
	{
		if (m_Man)
			return m_Man;
		return m_Zed;
	}

	// ------------------------------------------------------------------ a body
	bool Embody(vector lpos, float yaw)
	{
		vector pos = m_Inst.ToWorld(lpos);
		m_Yaw = yaw;
		m_DrivenAt = g_Game.GetTickTime();
		if (DFB_Config.Get().colonelBody == 1)
		{
			m_Man = PlayerBase.Cast(g_Game.CreatePlayer(null, "SurvivorM_Boris", pos, 0, "NONE"));
			if (m_Man)
			{
				m_Man.DfbMakeOfficer(this);
				m_Man.SetPosition(pos);
				m_Man.SetOrientation(Vector(yaw, 0, 0));
				Dress();
			}
			else
				Print("[DFB] the game gives the colonel no player body, he gets one of the infected");
		}
		if (!m_Man)
		{
			DFB_SpawnJob job = new DFB_SpawnJob();
			job.m_Type = DFB_Config.Get().officerZombie;
			job.m_Pos = lpos;
			job.m_Stay = true;
			m_Zed = m_Core.m_Director.Spawn(job);
			if (!m_Zed)
				return false;
			m_Zed.SetOrientation(Vector(yaw, 0, 0));
			// behind steel: nobody hears him, he hears nobody
			m_Zed.m_DfbBrain.m_Still = true;
			m_Zed.m_DfbBrain.m_Frozen = true;
			m_Zed.DfbSetPool(100000);
		}
		return true;
	}

	protected void Dress()
	{
		array<string> clothes = {"OfficerHat", "USMCJacket_Woodland", "USMCPants_Woodland", "MilitaryBoots_Black"};
		foreach (string type : clothes)
			m_Man.GetInventory().CreateInInventory(type);
		m_Device = m_Man.GetInventory().CreateAttachment("DFB_Leash");
		string gun = DFB_Config.Get().colonelGun;
		if (gun != "")
			m_Man.GetHumanInventory().CreateInHands(gun);
	}

	//! somebody has opened the chamber
	void Wake()
	{
		if (m_State == LOCKED)
			m_State = WAKING;
	}

	//! `exit` is in front of the chamber, that is where he goes first
	void SetLoose(vector exit)
	{
		m_State = LOOSE;
		m_Exit = exit;
		m_Leaving = m_Man != null;
		m_LeaveBy = g_Game.GetTickTime() + 6;
		m_Full = DFB_Config.Get().officerHealth * m_Core.m_Director.BossScale();
		m_Pool = m_Full;
		m_NextRetreat = m_Full * 0.75;
		m_NextLeash = g_Game.GetTickTime() + 14;
		m_Rest = 1.5;
		if (m_Zed && m_Zed.m_DfbBrain)
		{
			m_Zed.SetPosition(m_Inst.ToWorld(exit));
			m_Zed.DfbSetPool(m_Full);
			m_Zed.m_DfbBrain.m_Still = false;
			m_Zed.m_DfbBrain.m_Frozen = false;
		}
	}

	void Remove()
	{
		if (m_Man)
			g_Game.ObjectDelete(m_Man);
		if (m_Zed)
			g_Game.ObjectDelete(m_Zed);
		m_Man = null;
		m_Zed = null;
		m_Device = null;
	}

	// ------------------------------------------------------------------ being hit
	//! the player body. The infected one keeps its pool like every other infected.
	void Wound(TotalDamageResult damage, string zone, EntityAI source)
	{
		if (m_State != LOOSE || m_Dead || !damage || m_Pool <= 0)
			return;
		float dmg = Math.Max(damage.GetDamage("", "Health"), damage.GetDamage(zone, "Health"));
		dmg = Math.Clamp(dmg, 4, 80);
		if (zone == "Head" || zone == "Brain")
			dmg *= 1.6;
		m_Pool -= dmg;
		PlayerBase shooter = null;
		if (source)
			shooter = PlayerBase.Cast(source.GetHierarchyRootPlayer());
		if (shooter && !shooter.DfbSpared())
			m_Prey = shooter;
	}

	//! the server's next turn, never from inside the damage calculation
	protected void Die()
	{
		m_Dead = true;
		vector at = m_Man.GetPosition();
		if (m_Device)
			g_Game.ObjectDelete(m_Device);
		m_Device = null;
		HumanInputController hic = m_Man.GetInputController();
		if (hic)
		{
			hic.OverrideMovementSpeed(HumanInputControllerOverrideType.DISABLED, 0);
			hic.OverrideMovementAngle(HumanInputControllerOverrideType.DISABLED, 0);
			hic.OverrideRaise(HumanInputControllerOverrideType.DISABLED, false);
		}
		m_Man.SetHealth("", "", 0);
		m_Core.OnColonelDead(at);
	}

	// ------------------------------------------------------------------ ten times a second
	void Tick(float dt)
	{
		EntityAI body = Body();
		if (!body || m_Dead || m_State != LOOSE)
			return;
		if (m_Man && m_Pool <= 0)
		{
			Die();
			return;
		}
		if (m_Zed && !m_Zed.IsAlive())
			return;		// OnZombieDead does the rest

		m_LookTimer -= dt;
		if (m_LookTimer <= 0)
		{
			m_LookTimer = 0.2;
			Look();
		}
		if (m_Sees)
			m_Held += dt;
		else
			m_Held = 0;
		m_Rest -= dt;
		m_Timer -= dt;

		// each time he has lost a quarter he gets out of the line of fire
		if (m_Man && m_Pool < m_NextRetreat && m_Act != BURST)
		{
			m_NextRetreat -= m_Full * 0.25;
			m_Rest = 2.5;
			Go(true, true);
		}

		if (m_Leaving)
			Leave();
		else
			Act();
		Hold(m_Act == AIM || m_Act == BURST);
		// no step was asked of him for a while: the game does not run this body, so the server does it from here
		if (m_Man && g_Game.GetTickTime() - m_DrivenAt > 3)
		{
			m_Glide = true;
			if (m_Walks)
				Push(dt, Steer(dt));
			m_Man.SetOrientation(Vector(m_Yaw, 0, 0));
		}
	}

	//! out of the chamber, straight ahead. The feet are not trusted for longer than 6 seconds
	protected void Leave()
	{
		m_Act = WALK;
		m_Walks = true;
		m_Raise = false;
		vector left = m_Exit - m_Inst.ToLocal(m_Man.GetPosition());
		left[1] = 0;
		if (left.Length() > 0.5 && g_Game.GetTickTime() < m_LeaveBy)
			return;
		if (left.Length() > 0.5)
			m_Man.SetPosition(m_Inst.ToWorld(m_Exit));
		m_Leaving = false;
		Stand(1);
	}

	protected void Act()
	{
		switch (m_Act)
		{
			case WALK:
				if (!m_Walks || m_Timer <= 0 || (m_Sees && m_Rest <= 0 && !m_Hurries && m_Held > 0.6))
					Stand(Math.RandomFloat(2, 4));
				break;
			case WATCH:
				Watch();
				break;
			case AIM:
				Face(m_Prey);
				if (m_Timer <= 0)
				{
					if (m_WithLeash)
					{
						LeashShot();
						Finish();
					}
					else
					{
						m_Act = BURST;
						m_Shots = Math.RandomIntInclusive(3, 5);
						m_Timer = 0;
					}
				}
				break;
			case BURST:
				Face(m_Prey);
				if (m_Timer > 0)
					break;
				m_Timer = 0.14;
				Shot();
				m_Shots--;
				if (m_Shots <= 0)
					Finish();
				break;
		}
	}

	protected void Hold(bool still)
	{
		if (m_Zed)
			m_Zed.DfbHoldFor(still, 0.3);
	}

	protected void Watch()
	{
		if (!m_Prey)
		{
			m_Raise = false;
			// back and forth on the range until somebody shows up
			if (m_Timer <= 0)
				Go(false, false);
			return;
		}
		m_Raise = true;
		Face(m_Prey);
		if (m_Sees && m_Held > 0.35 && m_Rest <= 0)
		{
			TakeAim();
			return;
		}
		if (!m_Sees && m_Timer <= 0)
			Go(false, false);
	}

	protected void Stand(float seconds)
	{
		m_Act = WATCH;
		m_Walks = false;
		m_Hurries = false;
		m_Timer = seconds;
	}

	protected void Finish()
	{
		m_Rest = Math.RandomFloat(1.4, 2.6);
		m_WithLeash = false;
		if (Math.RandomFloat01() < 0.6)
			Go(true, false);
		else
			Stand(Math.RandomFloat(1.5, 3));
	}

	// ------------------------------------------------------------------ eyes
	protected vector Eye()
	{
		return Body().GetPosition() + "0 1.5 0";
	}

	static vector Chest(PlayerBase p)
	{
		float up = 1.25;
		int stance = p.m_MovementState.m_iStanceIdx;
		if (stance == DayZPlayerConstants.STANCEIDX_CROUCH || stance == DayZPlayerConstants.STANCEIDX_RAISEDCROUCH)
			up = 0.7;
		else if (stance == DayZPlayerConstants.STANCEIDX_PRONE || stance == DayZPlayerConstants.STANCEIDX_RAISEDPRONE)
			up = 0.25;
		return p.GetPosition() + Vector(0, up, 0);
	}

	bool Sees(PlayerBase p)
	{
		if (!p || !p.IsAlive() || p.DfbSpared())
			return false;
		if (vector.Distance(p.GetPosition(), Body().GetPosition()) > SIGHT || m_Inst.AreaAt(p.GetPosition()) < 0)
			return false;
		return !DFB_Util.LineBlocked(Eye(), Chest(p), Body());
	}

	//! he sees in the dark. Whom he can hit comes first, then who is closest
	protected void Look()
	{
		array<PlayerBase> people = new array<PlayerBase>;
		m_Core.PlayersInside(people);
		PlayerBase best = null;
		float least = 1000;
		bool open = false;
		vector here = Body().GetPosition();
		foreach (PlayerBase p : people)
		{
			if (p.DfbSpared())
				continue;
			float d = vector.Distance(p.GetPosition(), here);
			bool sees = Sees(p);
			int area = m_Inst.AreaAt(p.GetPosition());
			if (!sees && (area < 0 || m_Inst.Area(area).m_Tier != 5))
				continue;
			if (!sees)
				d += 60;
			if (p == m_Prey)
				d -= 6;
			if (d < least)
			{
				least = d;
				best = p;
				open = sees;
			}
		}
		if (best != m_Prey)
			m_Held = 0;
		m_Prey = best;
		m_Sees = open;
	}

	protected void Face(PlayerBase p)
	{
		if (!p)
			return;
		vector to = p.GetPosition() - Body().GetPosition();
		to[1] = 0;
		if (to.Length() < 0.2)
			return;
		m_Yaw = to.VectorToAngles()[0];
		if (m_Zed && m_Act != WATCH)
			m_Zed.SetOrientation(Vector(m_Yaw, 0, 0));
	}

	// ------------------------------------------------------------------ the rifle and the Leash
	protected vector Muzzle()
	{
		vector ahead = Vector(m_Yaw, 0, 0).AnglesToVector();
		return Body().GetPosition() + "0 1.4 0" + ahead * 0.8;
	}

	protected void TakeAim()
	{
		float far = vector.Distance(m_Prey.GetPosition(), Body().GetPosition());
		m_Act = AIM;
		m_Walks = false;
		m_Raise = true;
		// the last charge he keeps to himself
		m_WithLeash = m_Core.m_State.leash > 1 && far < 28 && g_Game.GetTickTime() > m_NextLeash;
		if (m_WithLeash)
		{
			m_Timer = LEASH_WARN;
			m_Core.VoiceAt(DFB_Cue.LEASHUP, Muzzle(), 60);
			return;
		}
		m_Timer = AIM_TIME;
		m_Core.VoiceAt(DFB_Cue.AIM, Muzzle(), 60);
	}

	protected float Chance(PlayerBase p)
	{
		float far = vector.Distance(p.GetPosition(), Body().GetPosition());
		float chance = 0.72 - far * 0.016;
		int stance = p.m_MovementState.m_iStanceIdx;
		if (p.m_MovementState.m_iMovement >= 2)
			chance -= 0.25;
		if (stance != DayZPlayerConstants.STANCEIDX_ERECT && stance != DayZPlayerConstants.STANCEIDX_RAISEDERECT)
			chance -= 0.1;
		return Math.Clamp(chance, 0.08, 0.7);
	}

	protected void Shot()
	{
		m_Core.VoiceAt(DFB_Cue.SHOT, Muzzle(), 160);
		m_Core.m_Director.Lure(Body().GetPosition(), 25);
		if (!m_Prey || !m_Prey.IsAlive())
			return;
		vector at = Chest(m_Prey);
		if (!Sees(m_Prey) || Math.RandomFloat01() > Chance(m_Prey))
		{
			DFB_Cue.Send(m_Prey, DFB_Cue.WHIZZ, at + Vector(Math.RandomFloat(-1, 1), 0.5, Math.RandomFloat(-1, 1)));
			return;
		}
		float dmg = DFB_Config.Get().colonelDamage;
		EntityAI vest = m_Prey.FindAttachmentBySlotName("Vest");
		bool armoured = vest && !vest.IsRuined();
		if (armoured)
			dmg *= 0.6;
		DFB_Cue.Send(m_Prey, DFB_Cue.WOUND, at);
		DFB_Team.Hurt(m_Prey, "Health", dmg);
		DFB_Team.Hurt(m_Prey, "Shock", dmg);
		array<string> places = {"LeftForeArmRoll", "RightForeArmRoll", "Spine2", "LeftLeg", "RightLeg"};
		if (!armoured && !m_Prey.DfbSpared() && m_Prey.GetBleedingManagerServer() && Math.RandomFloat01() < 0.25)
			m_Prey.GetBleedingManagerServer().AttemptAddBleedingSourceBySelection(places.GetRandomElement());
	}

	//! a charge less for whoever takes it from him, whether it hits or not
	protected void LeashShot()
	{
		m_NextLeash = g_Game.GetTickTime() + Math.RandomFloat(20, 30);
		m_Core.m_State.leash = m_Core.m_State.leash - 1;
		m_Core.Save();
		m_Core.VoiceAt(DFB_Cue.LEASH, Muzzle(), 110);
		if (!Sees(m_Prey))
			return;
		DFB_Leash.Jam(m_Prey);
		m_Core.m_Director.Command(m_Prey, 3, 40);
	}

	// ------------------------------------------------------------------ feet
	//! the next place to stand: out of the target's sight, or with a view of it
	protected void Go(bool cover, bool hurry)
	{
		vector here = m_Inst.ToLocal(Body().GetPosition());
		int area = m_Inst.m_Layout.AreaAt(here);
		m_Act = WALK;
		m_Timer = 9;
		m_Hurries = hurry;
		m_Raise = false;
		m_Walks = false;
		if (area < 0 || m_Zed)
		{
			// the infected body finds its own way
			Stand(1.5);
			return;
		}
		array<int> rooms = new array<int>;
		rooms.Insert(area);
		rooms.Insert(area);
		foreach (int idx : m_Inst.Area(area).m_Portals)
		{
			DFB_PortalDef door = m_Inst.m_Layout.m_Portals.Get(idx);
			int next = door.Other(area);
			if (door.m_Kind == DFB_PortalKind.OPEN && m_Inst.Area(next).m_Tier == 5)
				rooms.Insert(next);
		}
		vector prey = here;
		if (m_Prey)
			prey = m_Inst.ToLocal(m_Prey.GetPosition());
		float best = 100000;
		bool found = false;
		for (int i = 0; i < 24; i++)
		{
			int room = rooms.GetRandomElement();
			vector p = m_Inst.FreePoint(room, 0.8);
			float way = vector.Distance(p, here);
			float gap = vector.Distance(p, prey);
			if (way < 1.5)
				continue;
			float cost = way;
			if (m_Prey)
			{
				bool view = m_Inst.m_Nav.Clear(p, prey);
				if (view == cover)
					cost += 30;
				if (gap < 5)
					cost += 20;
				if (!cover)
					cost += Math.AbsFloat(gap - 12) * 0.7;
			}
			if (cost < best)
			{
				best = cost;
				m_Goal = p;
				m_GoalArea = room;
				found = true;
			}
		}
		if (!found)
		{
			Stand(1.5);
			return;
		}
		m_Walks = true;
		m_StepIn = 0;
	}

	//! how fast he should go now, 0 to 3, and m_Yaw towards the next corner
	protected float Steer(float dt)
	{
		vector here = m_Inst.ToLocal(m_Man.GetPosition());
		if (m_Leaving)
		{
			vector ahead = m_Exit - here;
			ahead[1] = 0;
			if (ahead.Length() < 0.1)
				return 0;
			m_Yaw = ahead.VectorToAngles()[0];
			return 1;
		}
		int area = m_Inst.m_Layout.AreaAt(here);
		if (area < 0 || m_GoalArea < 0)
		{
			m_Walks = false;
			return 0;
		}
		vector left = m_Goal - here;
		left[1] = 0;
		if (area == m_GoalArea && left.Length() < 0.7)
		{
			m_Walks = false;
			return 0;
		}
		DFB_Door blocker = null;
		vector aim = m_Inst.Waypoint(here, area, m_Goal, m_GoalArea, 0, blocker);
		if (blocker)
		{
			m_Walks = false;
			return 0;
		}
		m_StepIn -= dt;
		vector to = m_Step - here;
		to[1] = 0;
		if (m_StepIn <= 0 || to.Length() < 0.5)
		{
			m_StepIn = 0.6;
			m_Step = aim;
			if (!m_Inst.m_Nav.Clear(here, aim))
				m_Step = m_Inst.m_Nav.NextPoint(here, aim, m_Inst.Area(area));
			to = m_Step - here;
			to[1] = 0;
		}
		if (to.Length() > 0.05)
			m_Yaw = to.VectorToAngles()[0];
		float off = Math.AbsFloat(Math.DiffAngle(m_Yaw, m_Man.GetOrientation()[0]));
		if (off > 60)
			return 1;
		if (m_Hurries)
			return 3;
		return 2;
	}

	protected void Push(float dt, float speed)
	{
		if (speed < 1)
			return;
		vector way = Vector(m_Yaw, 0, 0).AnglesToVector();
		vector pos = m_Man.GetPosition() + way * (speed * 1.5 * dt);
		m_Man.SetPosition(pos);
	}

	//! every simulation step of his body, before the game looks at the keys
	void Drive(float dt)
	{
		float now = g_Game.GetTickTime();
		m_DrivenAt = now;
		HumanInputController hic = m_Man.GetInputController();
		if (!hic || m_Dead)
			return;
		float speed = 0;
		if (m_State == LOOSE && m_Walks)
			speed = Steer(dt);
		bool raise = m_Raise && speed == 0;
		hic.OverrideMovementAngle(HumanInputControllerOverrideType.ENABLED, 0);
		hic.OverrideMovementSpeed(HumanInputControllerOverrideType.ENABLED, speed);
		hic.OverrideRaise(HumanInputControllerOverrideType.ENABLED, raise);
		if (now - m_HeadedAt > 1)
			m_Man.SetOrientation(Vector(m_Yaw, 0, 0));
		Progress(dt, speed);
	}

	//! does he get anywhere? After two tries without a single step the server moves him itself
	protected void Progress(float dt, float speed)
	{
		vector pos = m_Man.GetPosition();
		if (speed < 1)
		{
			m_TryFor = 0;
			m_TryFrom = pos;
			return;
		}
		if (m_Glide)
		{
			Push(dt, speed);
			return;
		}
		m_TryFor += dt;
		if (m_TryFor < 1.5)
			return;
		float moved = vector.Distance(pos, m_TryFrom);
		m_TryFor = 0;
		m_TryFrom = pos;
		if (moved > 0.6)
		{
			m_Walked = true;
			m_Stuck = 0;
			return;
		}
		m_Stuck++;
		m_Walks = false;
		if (!m_Walked && m_Stuck >= 2)
		{
			m_Glide = true;
			Print("[DFB] the colonel does not walk by himself, the server pushes him");
		}
	}

	//! where the body turns, in the game's own angles
	bool Heading(float dt, SDayZPlayerHeadingModel model)
	{
		m_HeadedAt = g_Game.GetTickTime();
		float diff = -m_Yaw * Math.DEG2RAD - model.m_fOrientationAngle;
		while (diff > Math.PI)
			diff -= Math.PI2;
		while (diff < -Math.PI)
			diff += Math.PI2;
		float turned = model.m_fOrientationAngle + Math.Clamp(diff, -6 * dt, 6 * dt);
		model.m_fOrientationAngle = turned;
		model.m_fHeadingAngle = turned;
		return true;
	}

	//! "!bunker colonel"
	string Explain()
	{
		string kind = "infected body";
		if (m_Man)
			kind = "player body";
		string msg = "Colonel: " + kind + ", state " + m_State.ToString() + ", does " + m_Act.ToString() + ", health " + Math.Round(m_Pool).ToString() + " of " + Math.Round(m_Full).ToString();
		if (m_Man)
		{
			float since = g_Game.GetTickTime() - m_DrivenAt;
			msg += ", steered " + since.ToString() + " s ago";
			if (m_Walked)
				msg += ", walks by himself";
			if (m_Glide)
				msg += ", PUSHED by the server";
		}
		if (m_Prey)
			msg += ", is after somebody";
		if (m_Sees)
			msg += " and sees them";
		if (m_Dead)
			msg += ", dead";
		return msg;
	}
}
