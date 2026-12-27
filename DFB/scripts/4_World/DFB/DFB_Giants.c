// The two that are far too big for the skeleton of an infected. The hidden body underneath still hears, hunts and walks; what the
// players see has a skeleton of its own, moved here on every client: long strides with the feet planted, a torso that follows late,
// an arm that has to be lifted before it can come down. tools/rig.py does the same sums, to look at the poses without the game.
class DFB_Giant extends DFB_Mutant
{
	static ref array<DFB_Giant> s_Giants = new array<DFB_Giant>;		// client

	static const int PELVIS = 0;
	static const int CHEST = 1;
	static const int HEAD = 2;
	static const int ARM_R = 3;		// upper arm, forearm, hand
	static const int ARM_L = 6;
	static const int LEG_R = 9;		// thigh, shin, foot
	static const int LEG_L = 12;
	static const int COIL = 15;		// four pieces each

	static const float IMPACT = 1.02;	// of a swing
	static const float SWING = 2.1;
	static const float ROAR_TIME = 3;
	static const float NONE = -999;

	protected static ref array<float> s_Slam;
	protected static ref array<float> s_Swipe;
	protected static ref array<float> s_Roar;

	// both: every new number is a new swing, even = from above, odd = from the side
	protected int m_Swing;

	// server
	protected float m_SwingAt = -1;
	protected bool m_Struck;
	protected EntityAI m_Victim;

	// measurements in metres, angles in degrees
	protected float m_HipY;
	protected float m_HipX;
	protected float m_Thigh;
	protected float m_Shin;
	protected float m_Ankle;
	protected float m_Back;
	protected float m_Spine;
	protected float m_Lean;
	protected vector m_Neck;
	protected vector m_ShoulderR;
	protected vector m_ShoulderL;
	protected float m_UpperR;
	protected float m_ForeR;
	protected float m_HandR;
	protected float m_UpperL;
	protected float m_ForeL;
	protected float m_Walk;			// metres for two steps
	protected float m_Run;
	protected float m_Lift;
	protected vector m_RestR;		// arm forward, outward, elbow
	protected vector m_RestL;
	protected int m_Coils;
	protected float m_Big = 1;
	protected float m_Tall;
	protected float m_Bulk;			// radius of the trunk, for bullets

	// client
	protected int m_SwingSeen;
	protected float m_SwingFor = -1;
	protected bool m_Landed;
	protected float m_RoarFor;
	protected float m_DeadFor;
	protected bool m_Fallen;
	protected float m_Age;
	protected float m_Phase;
	protected float m_Yaw;
	protected float m_Low;
	protected float m_WantLow;
	protected float m_LowIn;
	protected vector m_Look = "0 0 1";
	protected vector m_At;			// where it stands
	protected vector m_Fr;			// its front, right and up
	protected vector m_Ri;
	protected vector m_Up = "0 1 0";
	protected vector m_ChestAt;
	protected vector m_ChestUp = "0 1 0";
	protected vector m_HeadAt;
	// one key of a movement
	protected float m_KLean;
	protected float m_KTwist;
	protected float m_KCrouch;
	protected vector m_KArm;

	void DFB_Giant()
	{
		RegisterNetSyncVariableInt("m_Swing", 0, 15);
		m_Age = Math.RandomFloat(0, 20);
		Measure();
	}

	void ~DFB_Giant()
	{
		if (s_Giants)
			s_Giants.RemoveItem(this);
	}

	protected void Measure()
	{
	}

	//! the measurements were taken from the first, smaller sculpture
	protected void Grow(float z)
	{
		m_HipY *= z;
		m_HipX *= z;
		m_Thigh *= z;
		m_Shin *= z;
		m_Ankle *= z;
		m_Back *= z;
		m_Spine *= z;
		m_Neck = m_Neck * z;
		m_ShoulderR = m_ShoulderR * z;
		m_ShoulderL = m_ShoulderL * z;
		m_UpperR *= z;
		m_ForeR *= z;
		m_HandR *= z;
		m_UpperL *= z;
		m_ForeL *= z;
		m_Walk *= z;
		m_Run *= z;
		m_Lift *= z;
		m_Big *= z;
	}

	protected string Kind()
	{
		return "";
	}

	// ------------------------------------------------------------ server: the swing

	override bool DfbOwnSwing()
	{
		return true;
	}

	override bool DfbSwinging()
	{
		return m_SwingAt >= 0;
	}

	//! fast enough to follow somebody who walks, never somebody who runs
	override float DfbTopSpeed()
	{
		return 2;
	}

	override void DfbSwing(EntityAI thing)
	{
		m_Victim = thing;
		m_SwingAt = 0;
		m_Struck = false;
		bool side = !thing && Math.RandomFloat01() < 0.5;
		int next = m_Swing + 1;
		if ((next % 2 == 1) != side)
			next++;
		m_Swing = next % 16;
		SetSynchDirty();
	}

	protected float SwingRange()
	{
		return 3;
	}

	protected float SwingDamage()
	{
		return 40;
	}

	override bool ModCommandHandlerBefore(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
	{
		if (m_SwingAt >= 0 && g_Game.IsServer())
		{
			m_SwingAt += pDt;
			if (!m_Struck && m_SwingAt >= IMPACT && IsAlive())
			{
				m_Struck = true;
				if (m_Victim && m_DfbBrain)
					m_DfbBrain.Smash(m_Victim);
				if (DFB_Core.Get())
					DFB_Core.Get().Slam(this, SwingRange(), SwingDamage());
			}
			if (m_SwingAt >= SWING)
				m_SwingAt = -1;
		}
		return super.ModCommandHandlerBefore(pDt, pCurrentCommandID, pCurrentCommandFinished);
	}

	//! bullets sink into all that flesh, a grenade does not
	override float DfbWound(string zone, string ammo, string weapon, int damageType)
	{
		if (damageType == DamageType.EXPLOSION)
			return 4;
		return super.DfbWound(zone, ammo, weapon, damageType);
	}

	//! server: a bullet went into the part of it that the game does not know about
	void BigHit(PlayerBase shooter, bool head, string ammo)
	{
		// the game has counted this one itself
		if (!IsAlive() || m_DfbPool <= 0 || g_Game.GetTickTime() - m_DfbLastHit < 0.4)
			return;
		float dmg = g_Game.ConfigGetFloat("CfgAmmo " + ammo + " DamageApplied Health damage");
		if (ammo.IndexOf("Pellet") >= 0)
			dmg *= 6;
		dmg = Math.Clamp(dmg, 15, 200);
		if (head)
			dmg *= DfbHeadFactor();
		DfbHurt(dmg, shooter);
	}

	// ------------------------------------------------------------ client

	//! the player of this client has fired: did it go into one of them?
	static void Aimed(Weapon_Base gun, string ammo)
	{
		PlayerBase me = PlayerBase.Cast(g_Game.GetPlayer());
		if (!me || PlayerBase.Cast(gun.GetHierarchyRootPlayer()) != me)
			return;
		vector tip = gun.ModelToWorld(gun.GetSelectionPositionLS("usti hlavne"));
		vector tail = gun.ModelToWorld(gun.GetSelectionPositionLS("konec hlavne"));
		vector way = tip - tail;
		if (way.Length() < 0.01)
			return;
		way.Normalize();
		foreach (DFB_Giant giant : s_Giants)
		{
			if (!giant || !giant.m_Dressed || !giant.IsAlive())
				continue;
			bool head = Through(tail, way, giant.m_HeadAt, 0.2 * giant.m_Big);
			bool body = Through(tail, way, giant.m_ChestAt + giant.m_ChestUp * (0.55 * giant.m_Big), giant.m_Bulk);
			if (!body)
				body = Through(tail, way, giant.m_ChestAt + giant.m_ChestUp * (0.1 * giant.m_Big), giant.m_Bulk * 0.65);
			if (!head && !body)
				continue;
			Param3<vector, bool, string> report = new Param3<vector, bool, string>(giant.GetPosition(), head, ammo);
			g_Game.RPCSingleParam(me, DFB_Const.RPC_BIGHIT, report, true);
			return;
		}
	}

	protected static bool Through(vector from, vector way, vector middle, float radius)
	{
		vector to = middle - from;
		float along = vector.Dot(to, way);
		if (along < 0 || along > 80)
			return false;
		return vector.Distance(from + way * along, middle) < radius;
	}

	override protected void PutOn()
	{
		s_Giants.Insert(this);
		m_Yaw = GetOrientation()[0];
		m_At = GetPosition();
		m_Look = GetDirection();
		m_SwingSeen = m_Swing;
		if (!IsAlive())
		{
			m_DeadFor = 2;
			m_Fallen = true;
		}
		array<string> names = {"Pelvis", "Chest", "Head", "ArmR", "ForeR", "HandR", "ArmL", "ForeL", "HandL", "Thigh", "Shin", "Foot", "Thigh", "Shin", "Foot"};
		foreach (string part : names)
			Make(part);
		for (int i = 0; i < m_Coils; i++)
		{
			Make("Coil1");
			Make("Coil2");
			Make("Coil3");
			Make("Sting");
		}
		Animate(0.01);
	}

	protected void Make(string part)
	{
		// even an empty place counts
		m_Pieces.Insert(g_Game.CreateObjectEx("DFB_" + Kind() + part, GetPosition(), ECE_LOCAL));
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		if (g_Game.IsDedicatedServer() || !m_Dressed || m_Swing == m_SwingSeen)
			return;
		m_SwingSeen = m_Swing;
		if (!IsAlive())
			return;
		// the server is a moment ahead
		m_SwingFor = 0.1;
		m_Landed = false;
		Sound("DFB_Heave_SoundSet", m_ChestAt);
	}

	// none of the noises of a small body
	override void OnStepEvent(int event_id, string event_user_string)
	{
	}

	override void OnSoundVoiceEvent(int event_id, string event_user_string)
	{
	}

	override protected void HandleSoundEvents()
	{
	}

	override protected string VoiceSet()
	{
		return "DFB_Growl_SoundSet";
	}

	override protected float VoicePause()
	{
		return Math.RandomFloat(4, 8);
	}

	override protected bool MayVoice()
	{
		return m_SwingFor < 0 && m_RoarFor <= 0;
	}

	protected void Sound(string setName, vector where)
	{
		EffectSound snd = SEffectManager.PlaySound(setName, where);
		if (snd)
			snd.SetAutodestroy(true);
	}

	protected void Shake(float strength, float reach, float time)
	{
		DayZPlayer me = g_Game.GetPlayer();
		if (!me || !me.GetCurrentCamera())
			return;
		float d = vector.Distance(me.GetPosition(), GetPosition());
		if (d < reach)
			me.GetCurrentCamera().SpawnCameraShake(strength * (1 - d / reach), 2, 5, time);
	}

	override protected void OnFrame(float dt)
	{
		super.OnFrame(dt);
		if (dt <= 0 || m_Pieces.Count() < COIL)
			return;
		Animate(Math.Min(dt, 0.1));
	}

	static float Ease(float t)
	{
		t = Math.Clamp(t, 0, 1);
		return t * t * (3 - 2 * t);
	}

	static vector Turn(vector v, vector axis, float degrees)
	{
		float a = degrees * Math.DEG2RAD;
		float c = Math.Cos(a);
		vector along = axis * (vector.Dot(axis, v) * (1 - c));
		return v * c + Cross(axis, v) * Math.Sin(a) + along;
	}

	protected static void Key(array<float> keys, float time, float lean, float twist, float crouch, float forward = -999, float outward = 0, float elbow = 0)
	{
		keys.Insert(time);
		keys.Insert(lean);
		keys.Insert(twist);
		keys.Insert(crouch);
		keys.Insert(forward);
		keys.Insert(outward);
		keys.Insert(elbow);
	}

	protected static void Learn()
	{
		// up and back, a moment at the top, and down with all of its weight
		s_Slam = new array<float>;
		Key(s_Slam, 0, 0, 0, 0);
		Key(s_Slam, 0.55, -26, 14, 0.02, 150, 34, 60);
		Key(s_Slam, 0.85, -30, 18, 0, 168, 30, 70);
		Key(s_Slam, 1.02, 34, -10, 0.2, 72, 4, 6);
		Key(s_Slam, 1.35, 36, -10, 0.22, 66, 4, 4);
		Key(s_Slam, 2.1, 0, 0, 0);
		// wide out to its right, and across
		s_Swipe = new array<float>;
		Key(s_Swipe, 0, 0, 0, 0);
		Key(s_Swipe, 0.5, -4, 40, 0.06, 62, 92, 40);
		Key(s_Swipe, 0.82, -6, 50, 0.08, 66, 104, 46);
		Key(s_Swipe, 1.04, 14, -34, 0.12, 72, -8, 14);
		Key(s_Swipe, 1.25, 14, -48, 0.12, 66, -30, 26);
		Key(s_Swipe, 2.1, 0, 0, 0);
		// curls up, then opens its chest
		s_Roar = new array<float>;
		Key(s_Roar, 0, 0, 0, 0);
		Key(s_Roar, 0.45, 16, 0, 0.16, 20, 30, 40);
		Key(s_Roar, 0.9, -30, 0, 0.02, 24, 62, 44);
		Key(s_Roar, 2.5, -26, 0, 0.04, 20, 66, 40);
		Key(s_Roar, 3, 0, 0, 0);
	}

	protected void Play(array<float> keys, float time, vector rest)
	{
		m_KLean = 0;
		m_KTwist = 0;
		m_KCrouch = 0;
		m_KArm = rest;
		for (int i = 7; i < keys.Count(); i += 7)
		{
			if (time > keys[i])
				continue;
			float span = keys[i] - keys[i - 7];
			float part = Math.Clamp((time - keys[i - 7]) / span, 0, 1);
			// a short stretch is a blow, it only gets faster
			if (span < 0.25)
				part = part * part;
			else
				part = Ease(part);
			m_KLean = Math.Lerp(keys[i - 6], keys[i + 1], part);
			m_KTwist = Math.Lerp(keys[i - 5], keys[i + 2], part);
			m_KCrouch = Math.Lerp(keys[i - 4], keys[i + 3], part);
			vector from = rest;
			vector to = rest;
			if (keys[i - 3] > NONE)
				from = Vector(keys[i - 3], keys[i - 2], keys[i - 1]);
			if (keys[i + 4] > NONE)
				to = Vector(keys[i + 4], keys[i + 5], keys[i + 6]);
			m_KArm = from + (to - from) * part;
			return;
		}
	}

	//! a piece starts at its joint, points along its limb and has a front
	protected void Put(int idx, vector joint, vector along, vector front)
	{
		Object piece = m_Pieces.Get(idx);
		if (!piece)
			return;
		vector mat[4];
		mat[1] = along.Normalized();
		vector side = Cross(mat[1], front);
		if (side.Length() < 0.05)
			side = Cross(mat[1], "0.3 0.2 1");
		mat[0] = side.Normalized();
		mat[2] = Cross(mat[0], mat[1]);
		mat[3] = joint;
		piece.SetTransform(mat);
		piece.Update();
	}

	//! how far it has to duck under a ceiling or a door
	protected void LookUp(float dt)
	{
		m_LowIn -= dt;
		if (m_LowIn <= 0)
		{
			m_LowIn = 0.15;
			float room = m_Tall;
			for (int i = 0; i < 2; i++)
			{
				vector start = m_At + "0 1.2 0" + m_Fr * (i * 0.9 - 0.4);
				vector at;
				vector normal;
				int part;
				set<Object> hits = new set<Object>;
				if (DayZPhysics.RaycastRV(start, start + "0 3 0", at, normal, part, hits, null, this, false, false, ObjIntersectGeom) && IsWall(hits))
					room = Math.Min(room, at[1] - m_At[1] - 0.05);
			}
			m_WantLow = Math.Clamp((m_Tall - room) * 0.85, 0, 0.5 * m_Big);
		}
		m_Low += (m_WantLow - m_Low) * Math.Min(1, dt * 5);
	}

	//! it watches you, whatever the rest of it does
	protected void LookAtMe(float dt)
	{
		vector want = m_Fr;
		DayZPlayer me = g_Game.GetPlayer();
		if (me && me.IsAlive())
		{
			vector to = me.GetPosition() + "0 1.5 0" - m_HeadAt;
			if (to.Length() < 18 && vector.Dot(to.Normalized(), m_Fr) > 0.25)
				want = to.Normalized();
		}
		m_Look = m_Look + (want - m_Look) * Math.Min(1, dt * 3);
		if (m_Look.Length() < 0.1)
			m_Look = m_Fr;
	}

	protected void Animate(float dt)
	{
		if (!s_Slam)
			Learn();
		m_Age += dt;
		if (IsAlive())
		{
			m_At = GetPosition();
			float turn = Math.DiffAngle(GetOrientation()[0], m_Yaw);
			// something this heavy does not spin on its heel
			float most = 170 * dt;
			turn = Math.Clamp(turn * Math.Min(1, dt * 6), -most, most);
			m_Yaw += turn;
			if (m_Speed < 0.5)
				m_Phase += Math.AbsFloat(turn) / 200;
			float yaw = m_Yaw * Math.DEG2RAD;
			m_Fr = Vector(Math.Sin(yaw), 0, Math.Cos(yaw));
			m_Ri = Cross(m_Up, m_Fr);
			LookUp(dt);
			LookAtMe(dt);
		}
		else
		{
			if (m_Fr.Length() < 0.5)
			{
				m_Fr = GetDirection();
				m_Fr[1] = 0;
				m_Fr.Normalize();
				m_Ri = Cross(m_Up, m_Fr);
			}
			// it lies still, nothing left to do
			if (m_DeadFor > 2.5)
				return;
			m_DeadFor += dt;
			m_SwingFor = -1;
			m_RoarFor = 0;
			if (!m_Fallen && m_DeadFor > 1.2)
			{
				m_Fallen = true;
				Sound("DFB_Slam_SoundSet", m_At);
				Shake(1.4, 18, 0.8);
			}
		}

		float pace = m_Speed;
		if (m_DeadFor > 0)
			pace = 0;
		float w = Math.Clamp(pace / 0.8, 0, 1);
		float fast = Math.Clamp((pace - 1) / 1.8, 0, 1);
		float cycle = Math.Lerp(m_Walk, m_Run, fast);
		float duty = 0.64 - 0.14 * fast;
		float stride = cycle * duty * w;
		float before = m_Phase;
		m_Phase += pace * dt / cycle;
		if (w > 0.3 && Math.Floor(before * 2) != Math.Floor(m_Phase * 2))
		{
			Sound("DFB_Stomp_SoundSet", m_At);
			Shake((0.25 + 0.3 * fast) * m_Big, 11, 0.35);
		}
		if (m_Phase > 1000)
			m_Phase -= 1000;
		float beat = m_Phase * Math.PI2;

		float breath = Math.Sin(m_Age * 1.25);
		float lean = m_Lean + breath * 1.6 + fast * 8 + m_Low * 42;
		float twist = 9 * Math.Cos(beat) * w;
		float roll = 4.5 * Math.Sin(beat + 0.5) * w;
		float crouch = 0.03 + 0.008 * breath + (0.055 + 0.03 * fast) * w * (0.5 + 0.5 * Math.Cos(2 * beat - 0.7)) + m_Low + 0.085 * fast * m_Big;
		vector armR = m_RestR + Vector(2 * breath - (20 + 10 * fast) * Math.Cos(beat - 0.55) * w, 3 * breath, (8 + 10 * Math.Cos(beat - 1.1)) * w);
		vector armL = m_RestL + Vector((26 + 16 * fast) * Math.Cos(beat - 0.2) * w - 2 * breath, 2 * breath, 16 * fast * w);

		if (m_SwingFor >= 0)
		{
			m_SwingFor += dt;
			if (m_SwingSeen % 2 == 1)
				Play(s_Swipe, m_SwingFor, armR);
			else
				Play(s_Slam, m_SwingFor, armR);
			lean += m_KLean;
			twist += m_KTwist;
			crouch += m_KCrouch * m_Big;
			armR = m_KArm;
			float brace = Ease(Math.Min(m_SwingFor / 0.5, (SWING - 0.1 - m_SwingFor) / 0.6));
			armL = armL + Vector(-40, 22, 20) * brace;
			if (!m_Landed && m_SwingFor >= IMPACT)
			{
				m_Landed = true;
				if (m_SwingSeen % 2 == 0)
				{
					Sound("DFB_Slam_SoundSet", m_At + m_Fr * 1.6);
					Shake(2 * m_Big, 16, 0.7);
				}
				else
					Shake(0.5, 6, 0.4);
			}
			if (m_SwingFor >= SWING)
				m_SwingFor = -1;
		}
		else if (m_RoarFor > 0)
		{
			m_RoarFor += dt;
			Play(s_Roar, m_RoarFor, armR);
			float shiver = Ease((m_RoarFor - 0.8) / 0.3) * Ease((2.7 - m_RoarFor) / 0.4);
			lean += m_KLean + 2.2 * shiver * Math.Sin(m_Age * 41);
			twist += m_KTwist + 2.5 * shiver * Math.Sin(m_Age * 33);
			crouch += m_KCrouch;
			armR = m_KArm;
			armL = armL + Vector(10, 44, 20) * shiver;
			if (m_RoarFor > ROAR_TIME)
				m_RoarFor = 0;
		}
		if (m_DeadFor > 0)
		{
			// the knees go first, then all of it comes down forward
			float k = Ease(m_DeadFor / 0.75);
			float f = Math.Clamp((m_DeadFor - 0.55) / 0.75, 0, 1);
			f = f * f;
			crouch += (0.5 * k + 0.2 * f) * m_HipY;
			lean = (lean - 12 * k) * (1 - f) + 76 * f;
			twist = twist * (1 - k) + 14 * f;
			armR = Vector(armR[0] * (1 - f) + 80 * f, armR[1] * (1 - k) + 34 * k, 18);
			armL = Vector(armL[0] * (1 - f) + 60 * f, armL[1] * (1 - k) + 30 * k, 30);
		}

		vector pelvis = m_At + m_Up * (m_HipY - crouch) + m_Fr * m_Back + m_Ri * (0.05 * m_Big * Math.Sin(beat) * w);
		vector pFront = Turn(m_Fr, m_Up, twist * 0.25 - 5 * Math.Cos(beat) * w);
		vector pUp = Turn(Turn(m_Up, Cross(m_Up, pFront), lean * 0.22), pFront, roll * 0.5);
		Put(PELVIS, pelvis, pUp, pFront);

		vector sFront = Turn(m_Fr, m_Up, twist);
		vector sSide = Cross(m_Up, sFront);
		vector cUp = Turn(Turn(m_Up, sSide, lean), sFront, -roll);
		vector cFront = Turn(sFront, sSide, lean);
		vector cSide = Cross(cUp, cFront);
		cSide.Normalize();
		cFront = Cross(cSide, cUp);
		vector chest = pelvis + pUp * m_Spine;
		m_ChestAt = chest;
		m_ChestUp = cUp;
		Put(CHEST, chest, cUp, cFront);

		vector neck = chest + cSide * m_Neck[0] + cUp * m_Neck[1] + cFront * m_Neck[2];
		vector hFront = cFront;
		vector hUp = cUp;
		if (m_DeadFor <= 0)
		{
			hFront = cFront * 0.25 + m_Look * 0.75;
			hFront.Normalize();
			hUp = m_Up * 0.8 + cUp * 0.2;
			hUp = hUp - hFront * vector.Dot(hUp, hFront);
		}
		m_HeadAt = neck + hUp.Normalized() * (0.13 * m_Big);
		Put(HEAD, neck, hUp, hFront);

		// the arms hang down, however far it leans
		vector aUp = Turn(cUp, cSide, lean * -0.8);
		vector aFront = Cross(cSide, aUp);
		Arm(ARM_R, 1, armR, chest + cSide * m_ShoulderR[0] + cUp * m_ShoulderR[1] + cFront * m_ShoulderR[2], aUp, aFront, cSide, m_UpperR, m_ForeR, m_HandR);
		Arm(ARM_L, -1, armL, chest + cSide * m_ShoulderL[0] + cUp * m_ShoulderL[1] + cFront * m_ShoulderL[2], aUp, aFront, cSide, m_UpperL, m_ForeL, 0.3 * m_Big);

		Leg(LEG_R, 1, m_Phase, pelvis, pUp, pFront, stride, duty, w, fast);
		Leg(LEG_L, -1, m_Phase + 0.5, pelvis, pUp, pFront, stride, duty, w, fast);

		for (int i = 0; i < m_Coils; i++)
			Coil(i, chest, cUp, cFront, cSide);
	}

	protected vector Way(float forward, float outward, float hand, vector aUp, vector aFront, vector side)
	{
		float p = forward * Math.DEG2RAD;
		float o = outward * Math.DEG2RAD;
		vector v = aFront * (Math.Sin(p) * Math.Cos(o)) - aUp * (Math.Cos(p) * Math.Cos(o)) + side * (hand * Math.Sin(o));
		return v.Normalized();
	}

	protected void Arm(int idx, float hand, vector pose, vector shoulder, vector aUp, vector aFront, vector side, float upper, float fore, float reach)
	{
		vector d1 = Way(pose[0], pose[1], hand, aUp, aFront, side);
		vector d2 = Way(pose[0] + pose[2], pose[1] * 0.45, hand, aUp, aFront, side);
		vector d3 = Way(pose[0] + pose[2] * 1.25, pose[1] * 0.3, hand, aUp, aFront, side);
		vector elbow = shoulder + d1 * upper;
		vector wrist = elbow + d2 * fore;
		// nothing goes through the floor
		float ground = m_At[1];
		if (wrist[1] < ground + 0.12 * m_Big)
		{
			wrist[1] = ground + 0.12 * m_Big;
			d2 = wrist - elbow;
		}
		float least = (ground + 0.05 - wrist[1]) / reach;
		if (d3[1] < least)
		{
			d3[1] = 0;
			d3 = d3.Normalized() * Math.Sqrt(Math.Max(0, 1 - least * least));
			d3[1] = least;
		}
		vector front = Way(pose[0] + pose[2] + 90, 0, hand, aUp, aFront, side);
		Put(idx, shoulder, d1, Way(pose[0] + 90, 0, hand, aUp, aFront, side));
		Put(idx + 1, elbow, d2, front);
		Put(idx + 2, wrist, d3, front);
	}

	protected void Leg(int idx, float side, float phase, vector pelvis, vector pUp, vector pFront, float stride, float duty, float w, float fast)
	{
		float ph = phase - Math.Floor(phase);
		float z;
		float y = 0;
		float pitch;
		if (ph < duty)
		{
			// on the ground: it stays where it was put down while the body moves on
			z = stride * (0.5 - ph / duty);
			pitch = -14 * w * Ease((ph / duty - 0.72) / 0.28);
		}
		else
		{
			float t = (ph - duty) / (1 - duty);
			z = stride * (Ease(t) - 0.5);
			y = m_Lift * (1 + 0.5 * fast) * Math.Sin(Math.PI * t) * w;
			pitch = w * (16 * t * Math.Sin(Math.PI * t) - 34 * (1 - t) * Math.Sin(Math.PI * Math.Min(1, t * 1.6)));
		}
		if (pitch < 0)
			y -= pitch * 0.0022;
		z += 0.14 * m_Big * side * (1 - w);
		vector ankle = m_At + m_Ri * (side * (m_HipX + 0.05 * m_Big) * 1.15) + m_Up * (m_Ankle + y) + m_Fr * (m_Back + 0.12 * m_Big + z);
		vector hip = pelvis + Cross(pUp, pFront) * (side * m_HipX);
		vector way = ankle - hip;
		float len = way.Length();
		float most = m_Thigh + m_Shin - 0.004;
		way.Normalize();
		if (len > most)
		{
			len = most;
			ankle = hip + way * most;
		}
		len = Math.Max(len, Math.AbsFloat(m_Thigh - m_Shin) + 0.05);
		float bend = Math.Acos(Math.Clamp((m_Thigh * m_Thigh + len * len - m_Shin * m_Shin) / (2 * m_Thigh * len), -1, 1)) * Math.RAD2DEG;
		vector toKnee = m_Fr + m_Ri * (side * 0.28);
		vector hinge = Cross(way, toKnee.Normalized());
		hinge.Normalize();
		vector knee = hip + Turn(way, hinge, bend) * m_Thigh;
		Put(idx, hip, knee - hip, m_Fr);
		Put(idx + 1, knee, ankle - knee, m_Fr);
		vector toe = Turn(m_Fr, m_Up, side * 9);
		vector across = Cross(m_Up, toe);
		Put(idx + 2, ankle, Turn(toe, across, pitch * -1), Turn(m_Up, across, pitch * -1));
	}

	//! the things on its back never rest
	protected void Coil(int i, vector chest, vector cUp, vector cFront, vector cSide)
	{
		vector root = "0.391 0.92 -0.483";
		float out1 = 0.75;
		float drift = 0.12;
		if (i == 1)
		{
			root = "-0.345 0.828 -0.414";
			out1 = -0.8;
			drift = -0.12;
		}
		else if (i == 2)
		{
			root = "0.0345 0.598 -0.575";
			out1 = -0.1;
			drift = 0.05;
		}
		vector at = chest + cSide * root[0] + cUp * root[1] + cFront * root[2];
		vector d = cSide * out1 + cUp * 0.25 - cFront * 0.8;
		d.Normalize();
		float size = 1.3225;
		for (int j = 0; j < 4; j++)
		{
			vector wave = Vector(Math.Sin(m_Age * 1.1 + i * 2.1 - j * 0.8), 0.55 * Math.Cos(m_Age * 0.8 + i * 1.3 - j * 0.7), Math.Cos(m_Age * 1.3 + i * 1.7 - j * 0.9));
			d = d + wave * 0.33;
			if (m_DeadFor > 0)
				d = d - m_Up * 0.5;
			else
				d = d + m_Up * (0.42 - 0.36 * j) + cSide * (drift * j);
			d.Normalize();
			Put(COIL + i * 4 + j, at, d, cFront);
			at = at + d * (0.34 * size);
			size *= 0.8;
		}
	}

	protected void Glow(string material)
	{
		foreach (Object piece : m_Pieces)
		{
			EntityAI skin = EntityAI.Cast(piece);
			if (skin && skin.GetHiddenSelectionIndex("glow") >= 0)
				skin.SetObjectMaterial(skin.GetHiddenSelectionIndex("glow"), material);
		}
	}
}

//! "Hulk": one arm never stopped growing. Slow, breaks doors, hits everybody in front of it.
class DFB_Brute extends DFB_Giant
{
	void DFB_Brute()
	{
		if (g_Game && g_Game.IsServer())
			m_DfbPool = DFB_Config.Get().bruteHealth;
	}

	override protected string Kind()
	{
		return "Brute";
	}

	override protected void Measure()
	{
		m_HipY = 1.1;
		m_HipX = 0.13;
		m_Thigh = 0.56;
		m_Shin = 0.54;
		m_Ankle = 0.148;
		m_Back = -0.38;
		m_Spine = 0.1;
		m_Lean = 24;
		m_Neck = "0 0.56 0.33";
		m_ShoulderR = "0.5 0.55 0.02";
		m_ShoulderL = "-0.45 0.5 0.02";
		m_UpperR = 0.62;
		m_ForeR = 0.6;
		m_HandR = 0.8;
		m_UpperL = 0.33;
		m_ForeL = 0.3;
		m_Walk = 1.9;
		m_Run = 2.7;
		m_Lift = 0.17;
		m_RestR = "4 19 20";
		m_RestL = "8 16 30";
		m_Tall = 2.5;
		m_Bulk = 0.55;
		Grow(1.12);
	}

	override float DfbReach()
	{
		return 2.3;
	}

	override float DfbBashPower()
	{
		return 8;
	}

	override protected float DfbHeadFactor()
	{
		return 2;
	}
}

//! the thing in the last lab
class DFB_Hulk extends DFB_Giant
{
	protected ScriptedLightBase m_Heat;
	protected bool m_Lit;

	void DFB_Hulk()
	{
		if (g_Game && g_Game.IsServer())
			m_DfbPool = DFB_Config.Get().hulkHealth;
	}

	void ~DFB_Hulk()
	{
		if (m_Heat && g_Game)
			m_Heat.Destroy();
	}

	override protected string Kind()
	{
		return "Growth";
	}

	override protected void Measure()
	{
		m_HipY = 1.33;
		m_HipX = 0.17;
		m_Thigh = 0.68;
		m_Shin = 0.64;
		m_Ankle = 0.187;
		m_Back = -0.5;
		m_Spine = 0.13;
		m_Lean = 30;
		m_Neck = "-0.1 0.66 0.42";
		m_ShoulderR = "0.68 0.72 0";
		m_ShoulderL = "-0.6 0.6 0";
		m_UpperR = 0.72;
		m_ForeR = 0.68;
		m_HandR = 1;
		m_UpperL = 0.5;
		m_ForeL = 0.46;
		m_Walk = 2.3;
		m_Run = 3.3;
		m_Lift = 0.21;
		m_RestR = "2 23 24";
		m_RestL = "10 16 34";
		m_Coils = 3;
		m_Big = 1.2;
		m_Tall = 3.2;
		m_Bulk = 0.72;
		Grow(1.15);
	}

	override float DfbReach()
	{
		return 2.8;
	}

	override protected float SwingRange()
	{
		return 3.6;
	}

	override protected float SwingDamage()
	{
		return 55;
	}

	override float DfbBashPower()
	{
		return 15;
	}

	override protected float DfbHeadFactor()
	{
		return 1.5;
	}

	//! client: the roar came from here
	static void ShudderAt(vector where, PlayerBase player)
	{
		foreach (DFB_Giant giant : s_Giants)
		{
			DFB_Hulk hulk = DFB_Hulk.Cast(giant);
			if (hulk && hulk.IsAlive() && vector.Distance(hulk.GetPosition(), where) < 6)
				hulk.Shudder();
		}
	}

	protected void Shudder()
	{
		m_RoarFor = 0.01;
		if (!m_Heat)
			m_Heat = ScriptedLightBase.CreateLight(DFB_HeatLight, m_ChestAt);
		Shake(1.4, 25, 2.4);
	}

	//! what glows in it burns brighter while it roars
	override protected void Animate(float dt)
	{
		super.Animate(dt);
		float force = 0;
		if (m_RoarFor > 0)
			force = Math.Sin(Math.Clamp(m_RoarFor / ROAR_TIME, 0, 1) * Math.PI);
		bool lit = force > 0.25;
		if (lit != m_Lit)
		{
			m_Lit = lit;
			if (lit)
				Glow("DFB\\data\\dfb_growth_hot.rvmat");
			else
				Glow("DFB\\data\\dfb_growth_glow.rvmat");
		}
		if (!m_Heat)
			return;
		m_Heat.SetPosition(m_ChestAt + m_ChestUp * 0.7 + m_Fr * 0.9);
		m_Heat.SetBrightnessTo(2.2 * force * Math.RandomFloat(0.75, 1));
		if (m_RoarFor > 0)
			return;
		m_Heat.Destroy();
		m_Heat = null;
	}
}
