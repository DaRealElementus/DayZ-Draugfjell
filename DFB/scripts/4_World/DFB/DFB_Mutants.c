// Those that are no longer people. A mummy does the walking, hearing and hitting, because all of it is one paintable part
// ("camo") and can be taken away; every client dresses it. The game ignores SetScale() on infected, so size comes from the pieces.
//   Hulk and the Growth    are in DFB_Giants.c, they have a skeleton of their own
//   Rattler  (DFB_Rattler) bare bones, hung on the skeleton of a hidden body
//   Static   (DFB_Shade)   nothing at all, only the sonar finds the hidden body
//   Crawler  (DFB_Crawler) a glowing thing on the wall, right where its hidden body stands
class DFB_Mutant extends ZombieMaleBase
{
	protected ref array<Object> m_Pieces;		// client
	protected bool m_Dressed;
	protected int m_Tries;
	protected float m_VoiceIn = 1;
	protected vector m_WasAt;
	protected float m_Speed;
	protected int m_Hidden = -1;
	protected float m_HideIn;
	protected float m_Watch;

	static ref array<DFB_Mutant> s_Dressed = new array<DFB_Mutant>;	// client

	static int s_Hide = 1;			// how the body underneath is hidden: 1 = no texture, 2 = SetInvisible, 3 = both, 0 = not (!bunker body)

	void ~DFB_Mutant()
	{
		if (s_Dressed)
			s_Dressed.RemoveItem(this);
		if (!g_Game)
			return;
		if (m_Dressed)
			g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.OnFrame);
		else if (m_Tries > 0)
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.Dress);
		if (!m_Pieces)
			return;
		foreach (Object piece : m_Pieces)
		{
			if (piece)
				g_Game.ObjectDelete(piece);
		}
	}

	override void DeferredInit()
	{
		super.DeferredInit();
		// The server hides it too. Whenever an infected changes its mind it sends its state, and the clients would put
		// the skin of the server back on
		HideBody();
		if (g_Game.IsDedicatedServer())
			return;
		m_Pieces = new array<Object>;
		m_WasAt = GetPosition();
		Dress();
	}

	//! the skeleton may take a moment to stand up straight
	void Dress()
	{
		if (vector.Distance(BoneAt("Pelvis"), BoneAt("Head")) < 0.3 && m_Tries < 40)
		{
			m_Tries++;
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.Dress, 250, false);
			return;
		}
		m_Dressed = true;
		HideBody();
		PutOn();
		s_Dressed.Insert(this);
		g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(this.OnFrame);
	}

	//! client: what can be seen of it are pieces, not the body underneath
	bool DfbShaped()
	{
		return m_Dressed && m_Pieces && m_Pieces.Count() > 0;
	}

	//! client, for the sonar: points on the pieces that face the eye, the way they face and how big each of them is
	void DfbSkin(vector eye, array<vector> at, array<vector> face, array<float> size)
	{
		float far = vector.Distance(eye, GetPosition());
		foreach (Object piece : m_Pieces)
		{
			if (!piece)
				continue;
			DFB_Shape shape = DFB_Shape.Of(piece.GetType());
			if (!shape)
				continue;
			// far away a few of them give the same picture
			float thin = 0.009 * far / shape.m_Gap;
			thin = Math.Clamp(thin * thin, 1, 6);
			int count = Math.Min(Math.Ceil(shape.m_At.Count() / thin), shape.m_At.Count());
			float wide = shape.m_Gap * Math.Sqrt(thin) * 1.1;
			vector origin = piece.ModelToWorld(vector.Zero);
			for (int i = 0; i < count; i++)
			{
				vector p = piece.ModelToWorld(shape.m_At.Get(i));
				vector n = piece.ModelToWorld(shape.m_Face.Get(i)) - origin;
				if (vector.Dot(n, p - eye) >= 0)
					continue;
				at.Insert(p);
				face.Insert(n.Normalized());
				size.Insert(wide);
			}
		}
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		HideAgain();
	}

	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
		HideAgain();
	}

	override void EEHealthLevelChanged(int oldLevel, int newLevel, string zone)
	{
		super.EEHealthLevelChanged(oldLevel, newLevel, zone);
		HideAgain();
	}

	//! something happened that may bring the skin back: hide it now, and in every frame of the next second
	protected void HideAgain()
	{
		if (g_Game.IsDedicatedServer())
			return;
		m_Watch = 1;
		if (m_Hidden >= 0)
			HideBody();
	}

	protected void PutOn()
	{
	}

	protected string VoiceSet()
	{
		return "";
	}

	//! No texture and no material is how the game takes off a beard or an armband
	protected void HideBody()
	{
		bool bare = (s_Hide & 1) != 0;
		TStringArray parts = GetHiddenSelections();
		TStringArray textures = GetHiddenSelectionsTextures();
		TStringArray materials = GetHiddenSelectionsMaterials();
		if (parts && (bare || m_Hidden > 0))
		{
			for (int i = 0; i < parts.Count(); i++)
			{
				string texture = "";
				string material = "";
				if (!bare && textures && i < textures.Count())
					texture = textures[i];
				if (!bare && materials && i < materials.Count())
					material = materials[i];
				SetObjectTexture(i, texture);
				SetObjectMaterial(i, material);
			}
		}
		if (s_Hide >= 2)
			SetInvisible(true);
		else if (m_Hidden >= 2)
			SetInvisible(false);
		m_Hidden = s_Hide;
		m_HideIn = 0.1;
	}

	protected vector BoneAt(string bone)
	{
		int pivot = GetBoneIndexByName(bone);
		if (pivot < 0)
			return GetPosition();
		return GetBonePositionWS(pivot);
	}

	static vector Cross(vector a, vector b)
	{
		return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
	}

	//! Hangs a piece on a bone. It starts at the bone, points along `along` and turns its front as far as it can to `front`.
	//! `made` is the length it was modelled with, 0 = leave the size alone. `aside` moves it off the bone.
	protected void Hang(string type, string bone, vector along, vector front, float made = 0, vector aside = "0 0 0")
	{
		int pivot = GetBoneIndexByName(bone);
		if (pivot < 0 || along.Length() < 0.01)
			return;
		Object piece = g_Game.CreateObjectEx(type, vector.Zero, ECE_LOCAL);
		if (!piece)
			return;
		float size = 1;
		if (made > 0)
			size = Math.Clamp(along.Length() / made, 0.6, 1.6);
		vector world[4];
		world[1] = along.Normalized();
		vector side = Cross(world[1], front);
		if (side.Length() < 0.05)
			side = Cross(world[1], "0.3 0.2 1");
		world[0] = side.Normalized();
		world[2] = Cross(world[0], world[1]);
		world[3] = GetBonePositionWS(pivot) + aside;
		vector parent[4];
		vector inner[4];
		GetBoneTransformWS(pivot, parent);
		Math3D.MatrixInvMultiply4(parent, world, inner);
		Math3D.MatrixOrthogonalize4(inner);
		piece.SetTransform(inner);
		AddChild(piece, pivot);
		piece.SetScale(size);
		piece.Update();
		m_Pieces.Insert(piece);
	}

	//! from one bone to the next
	protected void HangBetween(string type, string from, string to, vector front, float made, vector aside = "0 0 0")
	{
		Hang(type, from, BoneAt(to) - BoneAt(from), front, made, aside);
	}

	protected void OnFrame(float dt)
	{
		if (dt <= 0)
			return;
		// now and then again, in case the game has dressed it for a wound
		m_HideIn -= dt;
		m_Watch -= dt;
		if (m_HideIn <= 0 || m_Watch > 0 || m_Hidden != s_Hide)
			HideBody();
		vector step = GetPosition() - m_WasAt;
		step[1] = 0;
		m_WasAt = GetPosition();
		m_Speed += (Math.Min(step.Length() / dt, 8) - m_Speed) * Math.Min(1, dt * 8);
		if (!IsAlive() || VoiceSet() == "")
			return;
		m_VoiceIn -= dt;
		if (m_VoiceIn > 0)
			return;
		m_VoiceIn = VoicePause();
		if (m_VoiceIn > 0 && MayVoice())
		{
			EffectSound snd = SEffectManager.PlaySoundOnObject(VoiceSet(), this);
			if (snd)
				snd.SetAutodestroy(true);
		}
	}

	protected bool IsWall(set<Object> hits)
	{
		for (int i = 0; i < hits.Count(); i++)
		{
			Object thing = hits.Get(i);
			if (!thing)
				continue;
			string kind = thing.GetType();
			kind.ToLower();
			if (kind.IndexOf("dfb_area") == 0)
				return true;
		}
		return false;
	}

	protected bool MayVoice()
	{
		return true;
	}

	protected float VoicePause()
	{
		return Math.RandomFloat(3, 7);
	}
}

//! Bones, and nothing much for a bullet to hit: the body shrugs off shots and blades like plate armour.
//! The skull does not, and neither does any of it like a wrench.
class DFB_Rattler extends DFB_Mutant
{
	void DFB_Rattler()
	{
		if (g_Game && g_Game.IsServer())
			m_DfbPool = DFB_Config.Get().rattlerHealth;
	}

	override protected void PutOn()
	{
		vector front = GetDirection();
		HangBetween("DFB_BonePelvis", "Pelvis", "Spine1", front, 0.2);
		HangBetween("DFB_BoneRibs", "Spine1", "Neck", front, 0.42);
		Hang("DFB_BoneSkull", "Head", vector.Up, front);
		Limbs("Left", front);
		Limbs("Right", front);
	}

	protected void Limbs(string side, vector front)
	{
		HangBetween("DFB_BoneArm", side + "Arm", side + "ForeArm", front, 0.28);
		HangBetween("DFB_BoneFore", side + "ForeArm", side + "Hand", front, 0.26);
		Hang("DFB_BoneHand", side + "Hand", BoneAt(side + "Hand") - BoneAt(side + "ForeArm"), front);
		HangBetween("DFB_BoneThigh", side + "UpLeg", side + "Leg", front, 0.42);
		HangBetween("DFB_BoneShin", side + "Leg", side + "Foot", front, 0.42);
		Hang("DFB_BoneFoot", side + "Foot", front, vector.Up);
	}

	override float DfbWound(string zone, string ammo, string weapon, int damageType)
	{
		if (damageType == DamageType.EXPLOSION)
			return 1.5;
		if (damageType == DamageType.CLOSE_COMBAT)
		{
			string kind = ammo + weapon;
			kind.ToLower();
			array<string> light = {"fist", "soft", "knife", "blade", "sword", "machete", "bayonet", "sickle", "saw", "razor", "scalpel", "cleaver"};
			foreach (string word : light)
			{
				if (kind.IndexOf(word) >= 0)
					return 0.5;
			}
			return 3;
		}
		if (zone == "Head")
			return 3;
		if (zone == "Torso")
			return 0.2;
		return 0.45;
	}

	override protected string VoiceSet()
	{
		return "DFB_Rattle_SoundSet";
	}

	//! only when it moves: a rattler that has stopped cannot be heard
	override protected bool MayVoice()
	{
		return m_Speed > 0.4;
	}

	override protected float VoicePause()
	{
		if (m_Speed > 2.5)
			return Math.RandomFloat(0.5, 0.9);
		return Math.RandomFloat(0.9, 1.7);
	}
}

//! Keeps to the walls, jumps down when it has reached somebody. Fast and fragile, and its glow gives it away.
class DFB_Crawler extends DFB_Mutant
{
	static const float OFF = 0.3;		// from the wall to the middle of the body
	static const int LIMBS = 6;

	protected ScriptedLightBase m_Glow;
	protected vector m_Offset = "0 0.36 0";
	protected vector m_Up = "0 1 0";
	protected vector m_Front = "0 0 1";
	protected vector m_WallNormal;
	protected vector m_WallOffset;
	protected bool m_OnWall;
	protected float m_LookIn;
	protected float m_Phase;
	protected float m_Age;
	protected float m_Curl;
	protected bool m_Out;

	void DFB_Crawler()
	{
		if (g_Game && g_Game.IsServer())
			m_DfbPool = DFB_Config.Get().crawlerHealth;
	}

	void ~DFB_Crawler()
	{
		if (m_Glow && g_Game)
			m_Glow.Destroy();
	}

	override bool DfbHugsWalls()
	{
		return true;
	}

	override protected float DfbHeadFactor()
	{
		return 1.5;
	}

	override protected string VoiceSet()
	{
		return "DFB_Chitter_SoundSet";
	}

	override protected void PutOn()
	{
		m_Front = GetDirection();
		Place("DFB_CrawlerBody");
		for (int i = 0; i < LIMBS; i++)
			Place("DFB_CrawlerLimb");
		m_Glow = ScriptedLightBase.CreateLight(DFB_CrawlLight, GetPosition() + m_Offset);
	}

	protected void Place(string type)
	{
		// even an empty place counts, or the limbs would change places
		m_Pieces.Insert(g_Game.CreateObjectEx(type, GetPosition() + m_Offset, ECE_LOCAL));
	}

	//! the nearest wall within reach, a few times a second
	protected void LookForWall(vector heading)
	{
		m_OnWall = false;
		PlayerBase me = PlayerBase.Cast(g_Game.GetPlayer());
		if (me && me.IsAlive() && vector.Distance(me.GetPosition(), GetPosition()) < 2)
			return;		// down from the wall and at somebody's throat
		float best = 1.1;
		vector start = GetPosition() + "0 1.35 0";
		vector side = Cross(vector.Up, heading);
		array<vector> ways = new array<vector>;
		ways.Insert(side);
		ways.Insert(side * -1);
		ways.Insert(heading);
		ways.Insert(heading * -1);
		foreach (vector way : ways)
		{
			vector at;
			vector normal;
			int part;
			set<Object> hits = new set<Object>;
			if (!DayZPhysics.RaycastRV(start, start + way * 1.1, at, normal, part, hits, null, this, false, false, ObjIntersectGeom))
				continue;
			float gap = vector.Distance(start, at);
			if (gap >= best || !IsWall(hits))
				continue;
			best = gap;
			normal[1] = 0;
			if (vector.Dot(normal.Normalized(), way) > -0.5)
				normal = way * -1;
			m_WallNormal = normal.Normalized();
			m_WallOffset = at + m_WallNormal * OFF - GetPosition();
			m_OnWall = true;
		}
	}

	override protected void OnFrame(float dt)
	{
		vector before = m_WasAt;
		super.OnFrame(dt);
		if (dt <= 0 || m_Pieces.Count() <= LIMBS)
			return;
		m_Age += dt;
		vector heading = GetPosition() - before;
		heading[1] = 0;
		if (heading.Length() < 0.4 * dt)
			heading = GetDirection();
		heading[1] = 0;
		heading.Normalize();

		vector wantOffset = "0 0.36 0";
		vector wantUp = vector.Up;
		vector wantFront = heading;
		if (IsAlive())
		{
			m_LookIn -= dt;
			if (m_LookIn <= 0)
			{
				m_LookIn = 0.12;
				LookForWall(heading);
			}
			if (m_OnWall)
			{
				wantOffset = m_WallOffset;
				wantOffset[1] = 1.4 + 0.25 * Math.Sin(m_Age * 0.8);
				wantUp = m_WallNormal;
				wantFront = heading - m_WallNormal * vector.Dot(heading, m_WallNormal);
				if (wantFront.Length() < 0.2)
					wantFront = vector.Up;
			}
		}
		else
		{
			// falls off, on its back, with its legs drawn in
			wantOffset = "0 0.16 0";
			wantUp = "0.05 -1 0.05";
			m_Curl = Math.Min(1, m_Curl + dt * 1.5);
			if (!m_Out)
				GoOut();
		}
		float part = Math.Min(1, dt * 7);
		m_Offset = m_Offset + (wantOffset - m_Offset) * part;
		m_Up = m_Up + (wantUp - m_Up) * part + "0.001 0 0.002";
		m_Up.Normalize();
		m_Front = m_Front + (wantFront - m_Front) * part;
		m_Phase += m_Speed * dt * 4.5;
		Pose(GetPosition() + m_Offset);
	}

	protected void Pose(vector at)
	{
		vector mat[4];
		vector side = Cross(m_Up, m_Front);
		if (side.Length() < 0.05)
			side = Cross(m_Up, "0.3 0.2 1");
		side.Normalize();
		vector front = Cross(side, m_Up);
		mat[0] = side;
		mat[1] = m_Up;
		mat[2] = front;
		mat[3] = at;
		Move(0, mat);
		for (int i = 0; i < LIMBS; i++)
		{
			int row = i / 2;
			float hand = -1;
			float turn = 180;
			float beat = m_Phase + row * Math.PI;
			if (i == row * 2 + 1)
			{
				hand = 1;
				turn = 0;
				beat += Math.PI;
			}
			float yaw = (turn - hand * ((1 - row) * 38 + 16 * Math.Sin(beat) * Math.Min(1, m_Speed))) * Math.DEG2RAD;
			float lift = 0.12 * Math.Max(0, Math.Cos(beat)) * Math.Min(1, m_Speed) + m_Curl * 0.9;
			vector out1 = side * Math.Cos(yaw) - front * Math.Sin(yaw);
			vector reach = out1 * Math.Cos(lift) + m_Up * Math.Sin(lift);
			reach.Normalize();
			vector flat = Cross(reach, m_Up);
			flat.Normalize();
			mat[0] = reach;
			mat[1] = Cross(flat, reach);
			mat[2] = flat;
			mat[3] = at + side * hand * 0.09 + front * (0.2 - row * 0.19);
			Move(i + 1, mat);
		}
		if (m_Glow)
			m_Glow.SetPosition(at + m_Up * 0.25);
	}

	protected void Move(int idx, vector mat[4])
	{
		Object piece = m_Pieces.Get(idx);
		if (!piece)
			return;
		piece.SetTransform(mat);
		piece.Update();
	}

	protected void GoOut()
	{
		m_Out = true;
		if (m_Glow)
			m_Glow.Destroy();
		m_Glow = null;
		foreach (Object piece : m_Pieces)
		{
			EntityAI skin = EntityAI.Cast(piece);
			if (!skin)
				continue;
			skin.SetObjectMaterial(0, "DFB\\data\\dfb_crawl_off.rvmat");
			skin.SetObjectMaterial(1, "DFB\\data\\dfb_crawl_off.rvmat");
		}
	}
}

//! The Static: a soldier whose implant never stopped sending. Nobody can see it, only the sonar. Its noise drowns every other
//! implant around it. It hardly moves and wants nothing from anybody, until a pulse or a bullet hits it. Dead, it can be seen.
class DFB_Shade extends DFB_Mutant
{
	static const float RANGE = 14;		// metres its noise carries, through walls too
	static ref array<DFB_Shade> s_All = new array<DFB_Shade>;	// client

	static float s_Woken = -1000;		// client: when one was last heard angry

	protected float m_AngryUntil = -1000;	// server
	protected bool m_Found;
	protected float m_StepIn;
	protected bool m_Stands;
	protected bool m_Seen;

	void DFB_Shade()
	{
		if (g_Game && g_Game.IsServer())
			m_DfbPool = DFB_Config.Get().staticHealth;
	}

	void ~DFB_Shade()
	{
		if (s_All)
			s_All.RemoveItem(this);
	}

	override protected void PutOn()
	{
		s_All.Insert(this);
	}

	//! client: how much of the implant is lost at this place, 0 to 1
	static float Jam(vector at)
	{
		float worst = 0;
		foreach (DFB_Shade shade : s_All)
		{
			if (shade && shade.IsAlive())
				worst = Math.Max(worst, 1 - vector.Distance(shade.GetPosition(), at) / RANGE);
		}
		return worst;
	}

	//! server: a pulse has found it
	void Enrage(PlayerBase who)
	{
		if (!m_DfbBrain || !who || who.DfbSpared())
			return;
		float now = g_Game.GetTickTime();
		bool woken = DfbCalm();
		m_AngryUntil = now + DFB_Config.Get().staticAngrySeconds;
		m_DfbBrain.Hunt(who, DFB_Config.Get().staticAngrySeconds);
		if (!woken)
			return;
		m_Found = false;
		Say(DFB_Cue.SHRIEK, 60);
	}

	protected void Say(int cue, float range)
	{
		if (!DFB_Core.Get())
			return;
		foreach (PlayerBase p : DFB_Core.Get().m_All)
		{
			if (p && vector.Distance(p.GetPosition(), GetPosition()) < range)
				DFB_Cue.Send(p, cue, GetPosition() + "0 1.6 0");
		}
	}

	//! once each time it is woken, when it has got to whom it wants
	protected void Greet()
	{
		if (m_Found || !m_DfbBrain || m_DfbBrain.m_Mode != DFB_Mode.HUNT || !m_DfbBrain.m_Target || m_DfbBrain.HasLost())
			return;
		if (vector.Distance(m_DfbBrain.m_Target.GetPosition(), GetPosition()) > 4.5 || !m_DfbBrain.CanTouch(m_DfbBrain.m_Target))
			return;
		m_Found = true;
		Say(DFB_Cue.FOUND, 45);
	}

	override void DfbHurt(float dmg, PlayerBase shooter)
	{
		if (shooter)
			Enrage(shooter);
		super.DfbHurt(dmg, shooter);
	}

	override bool DfbCalm()
	{
		return g_Game.GetTickTime() > m_AngryUntil;
	}

	//! one or two steps, then it stands there again
	override bool DfbRests(float dt)
	{
		if (!DfbCalm())
		{
			Greet();
			return false;
		}
		m_StepIn -= dt;
		if (m_StepIn <= 0)
		{
			m_Stands = !m_Stands;
			if (m_Stands)
				m_StepIn = Math.RandomFloat(2.5, 4);
			else
				m_StepIn = Math.RandomFloat(1.2, 1.6);
		}
		return m_Stands;
	}

	override float DfbTopSpeed()
	{
		if (DfbCalm())
			return 1;
		return 2;
	}

	override protected float DfbHeadFactor()
	{
		return 2;
	}

	//! its implant dies with it, and there it lies
	override protected void HideBody()
	{
		if (IsAlive())
		{
			super.HideBody();
			return;
		}
		if (m_Seen)
			return;
		m_Seen = true;
		TStringArray textures = new TStringArray;
		TStringArray materials = new TStringArray;
		g_Game.ConfigGetTextArray("CfgVehicles ZmbM_Mummy hiddenSelectionsTextures", textures);
		g_Game.ConfigGetTextArray("CfgVehicles ZmbM_Mummy hiddenSelectionsMaterials", materials);
		int i;
		for (i = 0; i < textures.Count(); i++)
			SetObjectTexture(i, textures[i]);
		for (i = 0; i < materials.Count(); i++)
			SetObjectMaterial(i, materials[i]);
		if (m_Hidden >= 2)
			SetInvisible(false);
		m_Hidden = s_Hide;
	}
}
