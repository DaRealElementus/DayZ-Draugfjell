modded class PlayerBase
{
	// server
	bool m_DfbWantBreath;
	bool m_DfbHolding;
	bool m_DfbWinded;		// ran out, the key has to come up first
	bool m_DfbLit = true;
	bool m_DfbTorch;
	bool m_DfbGhost;		// film: the infected do not know this player exists
	bool m_DfbDown;			// both sides: lies there until somebody helps
	bool m_DfbFell;			// dead for good all the same, inside the bunker
	bool m_DfbLost;			// game over: nothing is kept for this one
	bool m_DfbLetGo;		// may die now
	float m_DfbSafeUntil;	// just got up
	float m_DfbLung = 1;
	float m_DfbCold;
	float m_DfbAirDebt;
	float m_DfbTalkTimer;
	float m_DfbSendTimer;
	int m_DfbFlags = -1;
	DFB_Colonel m_DfbOfficer;	// server: this is no player, this is the colonel. Belongs to DFB_Core
	bool m_DfbBoss;			// both sides: the same
	float m_DfbJamUntil;
	float m_DfbQuiet;		// server: seconds for which letting go of the breath is still quiet
	float m_DfbCalm;		// server: seconds after a gasp in which the next breaths are not heard
	float m_DfbGaspAt = -1000;
	float m_DfbTold;		// server: how far off they notice this player, as last sent
	bool m_DfbStruck;		// server: the game has dealt the damage of the last blow
	int m_DfbShots;			// fired and not yet reported as a hit on a giant
	// both sides: the head is under water
	bool m_DfbDeep;
	bool m_DfbSwim;

	override void Init()
	{
		super.Init();
		RegisterNetSyncVariableBool("m_DfbDown");
		RegisterNetSyncVariableBool("m_DfbBoss");
	}

	void DfbMakeOfficer(DFB_Colonel mind)
	{
		m_DfbOfficer = mind;
		m_DfbBoss = true;
		SetSynchDirty();
	}

	override bool ModCommandHandlerBefore(float pDt, int pCurrentCommandID, bool pCurrentCommandFinished)
	{
		if (m_DfbOfficer && IsAlive())
			m_DfbOfficer.Drive(pDt);
		return super.ModCommandHandlerBefore(pDt, pCurrentCommandID, pCurrentCommandFinished);
	}

	override bool HeadingModel(float pDt, SDayZPlayerHeadingModel pModel)
	{
		if (m_DfbOfficer && IsAlive())
			return m_DfbOfficer.Heading(pDt, pModel);
		return super.HeadingModel(pDt, pModel);
	}

	override bool CanBeRestrained()
	{
		return !m_DfbBoss && super.CanBeRestrained();
	}

	//! server: nothing hurts this one at the moment, and the infected walk past
	bool DfbSpared()
	{
		return m_DfbBoss || m_DfbGhost || m_DfbDown || g_Game.GetTickTime() < m_DfbSafeUntil;
	}

	override bool EEOnDamageCalculated(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		if (m_DfbBoss && g_Game.IsServer() && IsAlive())
		{
			if (m_DfbOfficer)
				m_DfbOfficer.Wound(damageResult, dmgZone, source);
			return false;
		}
		if (g_Game.IsServer() && IsAlive())
		{
			if (m_DfbDown || g_Game.GetTickTime() < m_DfbSafeUntil)
				return false;
			if (GetAllowDamage() && DFB_Team.WouldKill(this, damageResult, dmgZone) && DFB_Team.CanGoDown(this))
			{
				DFB_Team.GoDown(this);
				return false;
			}
		}
		return super.EEOnDamageCalculated(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}

	//! the game drowns whoever swam before passing out
	override void OnUnconsciousUpdate(float pDt, int last_command)
	{
		if (m_DfbDown)
			super.OnUnconsciousUpdate(pDt, DayZPlayerConstants.COMMANDID_MOVE);
		else
			super.OnUnconsciousUpdate(pDt, last_command);
	}

	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		m_DfbStruck = true;
		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
	}

	//! server, a moment after the hand of an infected came down: when the game made nothing of it, it hurts all the same
	void DfbFelt()
	{
		if (m_DfbStruck || !IsAlive() || !GetAllowDamage())
			return;
		m_DfbStruck = true;
		DFB_Brain.s_Silent++;
		DFB_Team.Hurt(this, "Health", 6);
		DFB_Team.Hurt(this, "Shock", 10);
		array<string> places = {"LeftForeArmRoll", "RightForeArmRoll", "Spine2", "LeftLeg", "RightLeg"};
		if (GetBleedingManagerServer() && Math.RandomFloat01() < 0.2)
			GetBleedingManagerServer().AttemptAddBleedingSourceBySelection(places.GetRandomElement());
	}

	//! nobody runs along the bottom of a lake
	void DfbSetDeep(bool deep, bool swim)
	{
		m_DfbDeep = deep;
		m_DfbSwim = swim;
		HumanInputController hic = GetInputController();
		if (!hic)
			return;
		hic.SetErectSpeedLimit(deep, DayZPlayerConstants.MOVEMENTIDX_WALK);
		hic.SetCrouchSpeedLimit(deep, DayZPlayerConstants.MOVEMENTIDX_WALK);
	}

	override void SetActions(out TInputActionMap InputActionMap)
	{
		super.SetActions(InputActionMap);
		AddAction(ActionDFBUse, InputActionMap);
		AddAction(ActionDFBCloseDoor, InputActionMap);
		AddAction(ActionDFBRevive, InputActionMap);
	}

	override void EEKilled(Object killer)
	{
		if (g_Game.IsServer() && DFB_Core.Get() && !m_DfbBoss)
		{
			m_DfbDown = false;
			m_DfbFell = !m_DfbLost && !m_DfbLetGo && DFB_Core.Get().m_Bunker.AreaAt(GetPosition()) >= 0;
			SetSynchDirty();
			DFB_Core.Get().OnPlayerDied(this);
		}
		super.EEKilled(killer);
	}

	override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
	{
		super.OnRPC(sender, rpc_type, ctx);
		if (rpc_type == DFB_Const.RPC_CHAT && g_Game.IsServer())
		{
			// only the owner of this character may talk for it
			if (!sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId())
				return;
			Param1<string> chat = new Param1<string>("");
			if (ctx.Read(chat) && DFB_Core.Get())
				DFB_Core.Get().OnChat(this, chat.param1);
			return;
		}
		if (rpc_type == DFB_Const.RPC_BREATH && g_Game.IsServer())
		{
			if (!sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId())
				return;
			Param1<bool> breath = new Param1<bool>(false);
			if (ctx.Read(breath))
				m_DfbWantBreath = breath.param1;
			return;
		}
		if (rpc_type == DFB_Const.RPC_LINKASK && g_Game.IsServer())
		{
			if (!sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId())
				return;
			Param3<int, vector, int> ask = new Param3<int, vector, int>(0, vector.Zero, 0);
			if (ctx.Read(ask) && DFB_Core.Get())
				DFB_Core.Get().m_Team.OnAsk(this, ask.param1, ask.param2, ask.param3);
			return;
		}
		if (rpc_type == DFB_Const.RPC_LINK && !g_Game.IsDedicatedServer())
		{
			if (IsControlledPlayer())
				DFB_Link.Read(this, ctx);
			return;
		}
		if (rpc_type == DFB_Const.RPC_SONAR && !g_Game.IsDedicatedServer())
		{
			if (IsControlledPlayer())
				DFB_Link.ReadSonar(this, ctx);
			return;
		}
		if (rpc_type == DFB_Const.RPC_DOSSIER && !g_Game.IsDedicatedServer())
		{
			if (IsControlledPlayer())
				DFB_Paper.Read(this, ctx);
			return;
		}
		if (rpc_type == DFB_Const.RPC_BIGHIT && g_Game.IsServer())
		{
			if (!sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId())
				return;
			Param3<vector, bool, string> big = new Param3<vector, bool, string>(vector.Zero, false, "");
			// one report for every shot the server has seen, no more
			if (ctx.Read(big) && m_DfbShots > 0)
			{
				m_DfbShots--;
				if (DFB_Core.Get())
					DFB_Core.Get().OnBigHit(this, big.param1, big.param2, big.param3);
			}
			return;
		}
		if (rpc_type == DFB_Const.RPC_BODY && !g_Game.IsDedicatedServer())
		{
			Param4<int, float, float, float> body = new Param4<int, float, float, float>(0, 1, 0, 0);
			if (!ctx.Read(body) || !IsControlledPlayer())
				return;
			DFB_Body.s_Flags = body.param1;
			DFB_Body.s_Lung = body.param2;
			DFB_Body.s_Air = body.param3;
			DFB_Body.s_Reach = body.param4;
			bool deep = (body.param1 & DFB_Body.DEEP) != 0;
			if (deep != m_DfbDeep)
				DfbSetDeep(deep, (body.param1 & DFB_Body.SWIM) != 0);
			return;
		}
		if (rpc_type == DFB_Const.RPC_CUE && !g_Game.IsDedicatedServer())
		{
			Param2<int, vector> cue = new Param2<int, vector>(0, vector.Zero);
			if (ctx.Read(cue))
				DFB_Cue.Play(this, cue.param1, cue.param2);
			return;
		}
		if (rpc_type == DFB_Const.RPC_DARK && !g_Game.IsDedicatedServer())
		{
			Param1<float> dark = new Param1<float>(-1);
			if (ctx.Read(dark) && IsControlledPlayer() && GetUndergroundHandler())
				GetUndergroundHandler().DfbDark(dark.param1);
			return;
		}
		if (rpc_type == DFB_Const.RPC_GAS && !g_Game.IsDedicatedServer())
		{
			Param1<bool> gas = new Param1<bool>(false);
			if (ctx.Read(gas))
				SetContaminatedEffectEx(gas.param1, PPERequesterBank.REQ_CONTAMINATEDAREA);
		}
	}
}

modded class Weapon_Base
{
	override void EEFired(int muzzleType, int mode, string ammoType)
	{
		super.EEFired(muzzleType, mode, ammoType);
		if (!g_Game.IsDedicatedServer())
		{
			DFB_Giant.Aimed(this, ammoType);
			DFB_Body.Flash(PlayerBase.Cast(g_Game.GetPlayer()), GetPosition());
		}
		if (!g_Game.IsServer() || !DFB_Core.Get())
			return;
		PlayerBase shooter = PlayerBase.Cast(GetHierarchyRootPlayer());
		if (!shooter)
			return;
		shooter.m_DfbShots = Math.Min(shooter.m_DfbShots + 1, 8);
		DFB_Core.Get().OnShot(shooter, GetAttachedSuppressor() != null);
	}
}

// military clothing stops scratches: a zombie hit on a covered body part may not open a wound
modded class BleedingSourcesManagerServer
{
	override void ProcessHit(float damage, EntityAI source, int component, string zone, string ammo, vector modelPos)
	{
		if (source && source.IsZombie() && DfbCovered(zone))
			return;
		super.ProcessHit(damage, source, component, zone, ammo, modelPos);
	}

	protected bool DfbCovered(string zone)
	{
		array<string> slots = new array<string>;
		switch (zone)
		{
			case "Head":
			case "Brain":
				slots.Insert("Headgear");
				break;
			case "Torso":
				slots.Insert("Vest");
				slots.Insert("Body");
				break;
			case "LeftArm":
			case "RightArm":
				slots.Insert("Body");
				break;
			case "LeftHand":
			case "RightHand":
				slots.Insert("Gloves");
				break;
			case "LeftLeg":
			case "RightLeg":
				slots.Insert("Legs");
				break;
			case "LeftFoot":
			case "RightFoot":
				slots.Insert("Feet");
				break;
		}
		foreach (string slot : slots)
		{
			EntityAI worn = m_Player.FindAttachmentBySlotName(slot);
			if (!worn || worn.IsRuined())
				continue;
			if (Math.RandomFloat01() < DFB_Config.Get().ProtectionFor(worn.GetType()))
				return true;
		}
		return false;
	}
}
