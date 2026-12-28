// Light, breath and water: what the infected can make out of a player, and what the player can breathe.
// The infected are as blind in the dark as everybody else.
class DFB_Body
{
	static const int HOLDING = 1;
	static const int DEEP = 2;
	static const int LIT = 4;
	static const int SWIM = 8;
	static const int TANK = 16;
	static const int FILM = 32;
	static const int EYE = 64;		// has the Night Eye
	static const int JAM = 128;		// the Leash has hit the implant

	// client side copy of the own body, drawn by DFB_Hud
	static int s_Flags;
	static float s_Lung = 1;
	static float s_Air;
	static float s_Reach;				// metres at which an infected in front of you would notice you right now
	static float s_FlashAt = -100;		// when a shot last lit the room

	//! client: a shot went off. The Night Eye does not like that
	static void Flash(PlayerBase me, vector where)
	{
		if (me && vector.Distance(me.GetPosition(), where) < 14)
			s_FlashAt = g_Game.GetTickTime();
	}
}

modded class TransmitterBase
{
	static ref array<TransmitterBase> s_DfbAll = new array<TransmitterBase>;

	void TransmitterBase()
	{
		if (g_Game && g_Game.IsServer())
			s_DfbAll.Insert(this);
	}

	void ~TransmitterBase()
	{
		if (s_DfbAll)
			s_DfbAll.RemoveItem(this);
	}
}

class DFB_Senses
{
	static const float CALM = 4;		// seconds to get away from where you gasped
	static const float AGAIN = 20;		// a second gasp this soon after the first gets none
	static const float FRONT = 70;		// degrees to either side in which an infected notices what there is to notice
	static const float BEHIND = 0.4;	// what is left of that behind its back

	protected DFB_Instance m_Inst;
	protected DFB_Director m_Director;
	protected float m_LightTimer;

	void DFB_Senses(DFB_Instance inst, DFB_Director director)
	{
		m_Inst = inst;
		m_Director = director;
	}

	//! how far away an infected notices this player right now, in metres. 0 = not at all.
	static float Reach(PlayerBase p)
	{
		DFB_Config cfg = DFB_Config.Get();
		float reach = cfg.detectRange;
		int stance = p.m_MovementState.m_iStanceIdx;
		int move = p.m_MovementState.m_iMovement;
		if (stance == DayZPlayerConstants.STANCEIDX_CROUCH || stance == DayZPlayerConstants.STANCEIDX_RAISEDCROUCH)
			reach *= 0.6;
		else if (stance == DayZPlayerConstants.STANCEIDX_PRONE || stance == DayZPlayerConstants.STANCEIDX_RAISEDPRONE)
			reach *= 0.35;
		if (move >= 2)
			reach *= 1.4;
		else if (move == 0)
			reach *= 0.75;
		if (cfg.stealth == 0 || p.m_DfbLit)
			return reach;
		// they cannot see you. They still hear feet, and breath.
		if (move >= 2)
			return reach * 0.7;
		if (p.m_DfbHolding)
			return 0;
		// whoever stands right in front of it is noticed all the same
		float least = 1.8;
		if (move == 0 && stance != DayZPlayerConstants.STANCEIDX_ERECT && stance != DayZPlayerConstants.STANCEIDX_RAISEDERECT)
			least = 1.2;
		return Math.Max(reach * cfg.darkSight, least);
	}

	//! standing next to it, and it does not know
	static bool Unseen(PlayerBase p)
	{
		return p && Reach(p) <= 0;
	}

	static bool IsLight(EntityAI item)
	{
		if (!item || !item.GetCompEM() || !item.GetCompEM().IsWorking())
			return false;
		string type = item.GetType();
		array<string> lights = {"Flashlight", "Headtorch", "TLRLight", "UniversalLight", "Chemlight", "Roadflare", "PortableGasLamp", "Torch", "Spotlight"};
		foreach (string prefix : lights)
		{
			if (type.IndexOf(prefix) == 0)
				return true;
		}
		return false;
	}

	protected bool CarriesLight(PlayerBase p)
	{
		array<EntityAI> items = new array<EntityAI>;
		p.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		foreach (EntityAI item : items)
		{
			if (IsLight(item))
				return true;
		}
		return false;
	}

	protected bool StandsInLight(PlayerBase p, int area)
	{
		vector pos = p.GetPosition();
		foreach (DFB_Lamp lamp : m_Inst.m_Lamps)
		{
			if (!lamp || lamp.GetGlow() != DFB_Glow.LAMP || vector.Distance(lamp.GetPosition(), pos) > 11)
				continue;
			if (lamp.m_AreaIdx == area || m_Inst.m_Layout.AreNeighbours(lamp.m_AreaIdx, area))
				return true;
		}
		array<Object> objects = new array<Object>;
		array<CargoBase> cargos = new array<CargoBase>;
		g_Game.GetObjectsAtPosition3D(pos, 4, objects, cargos);
		foreach (Object o : objects)
		{
			if (IsLight(EntityAI.Cast(o)))
				return true;
		}
		return false;
	}

	protected void UpdateLight(array<PlayerBase> players)
	{
		foreach (PlayerBase p : players)
		{
			if (p)
				p.m_DfbTorch = CarriesLight(p);
		}
		foreach (PlayerBase q : players)
		{
			if (!q)
				continue;
			int area = m_Inst.AreaAt(q.GetPosition());
			bool lit = q.m_DfbTorch || (area >= 0 && StandsInLight(q, area));
			// daylight falls through the open roof
			if (area >= 0 && m_Inst.Area(area).m_Name == "pad" && DFB_Core.Get() && DFB_Core.Get().m_State.stage > DFB_Stage.ROOF)
				lit = true;
			foreach (PlayerBase friend : players)
			{
				if (friend && friend != q && friend.m_DfbTorch && vector.Distance(friend.GetPosition(), q.GetPosition()) < 5)
					lit = true;
			}
			q.m_DfbLit = lit;
		}
	}

	static bool WearsWetsuit(PlayerBase p)
	{
		EntityAI top = p.FindAttachmentBySlotName("Body");
		EntityAI legs = p.FindAttachmentBySlotName("Legs");
		return top && legs && top.GetType() == "DFB_WetsuitTop" && legs.GetType() == "DFB_WetsuitPants";
	}

	//! all air tanks on this player, wherever they are
	static void Tanks(PlayerBase p, array<DFB_DiveTank> list)
	{
		array<EntityAI> items = new array<EntityAI>;
		p.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		foreach (EntityAI item : items)
		{
			DFB_DiveTank tank = DFB_DiveTank.Cast(item);
			if (tank && !tank.IsRuined())
				list.Insert(tank);
		}
	}

	protected bool IsDeep(PlayerBase p, vector lpos, int area)
	{
		if (area < 0 || !m_Inst.Area(area).IsWet())
			return false;
		float head = 1.5;
		int stance = p.m_MovementState.m_iStanceIdx;
		if (stance == DayZPlayerConstants.STANCEIDX_CROUCH || stance == DayZPlayerConstants.STANCEIDX_RAISEDCROUCH)
			head = 1;
		else if (stance == DayZPlayerConstants.STANCEIDX_PRONE || stance == DayZPlayerConstants.STANCEIDX_RAISEDPRONE)
			head = 0.35;
		return lpos[1] + head < m_Inst.Area(area).m_Water;
	}

	//! ten times a second
	void Tick(float dt, array<PlayerBase> players)
	{
		m_LightTimer -= dt;
		if (m_LightTimer <= 0)
		{
			m_LightTimer = 0.5;
			UpdateLight(players);
		}
		foreach (PlayerBase p : players)
		{
			if (p && p.IsAlive() && p.GetIdentity())
			{
				TickVoice(p, dt, players);
				TickBody(p, dt);
			}
		}
	}

	//! the first radio on this player that is switched on
	protected ItemTransmitter WorkingRadio(PlayerBase p)
	{
		array<EntityAI> items = new array<EntityAI>;
		p.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		foreach (EntityAI item : items)
		{
			ItemTransmitter radio = ItemTransmitter.Cast(item);
			if (radio && radio.GetCompEM() && radio.GetCompEM().IsWorking())
				return radio;
		}
		return null;
	}

	//! voice chat is a noise like any other, and it comes out of every radio on the same frequency
	protected void TickVoice(PlayerBase p, float dt, array<PlayerBase> players)
	{
		p.m_DfbTalkTimer -= dt;
		if (p.m_DfbDeep || p.IsPlayerSpeaking() <= 0.1)
			return;
		// nobody talks and holds the breath
		if (p.m_DfbHolding)
			p.m_DfbWinded = true;
		if (p.m_DfbTalkTimer > 0)
			return;
		p.m_DfbTalkTimer = 1;
		DFB_Config cfg = DFB_Config.Get();
		float range = cfg.talkRange;
		int level = g_Game.GetVoiceLevel(p);	// 0 whisper, 1 talk, 2 shout
		if (level == 0)
			range = cfg.whisperRange;
		else if (level == 2)
			range = cfg.shoutRange;
		if (range > 0)
			m_Director.Noise(p, range, false);

		ItemTransmitter mine = WorkingRadio(p);
		if (!mine)
			return;
		foreach (TransmitterBase radio : TransmitterBase.s_DfbAll)
		{
			if (!radio || radio == mine || !radio.GetCompEM() || !radio.GetCompEM().IsWorking())
				continue;
			if (radio.GetTunedFrequencyIndex() != mine.GetTunedFrequencyIndex())
				continue;
			PlayerBase other = PlayerBase.Cast(radio.GetHierarchyRootPlayer());
			if (!other || !other.IsAlive())
			{
				// left behind on purpose: the voice is there, the player is not
				if (cfg.decoyRange > 0)
					m_Director.Lure(radio.GetPosition(), cfg.decoyRange);
			}
			else if (other != p && !other.m_DfbDeep && cfg.radioRange > 0)
				m_Director.Noise(other, cfg.radioRange, false);
		}
	}

	//! out of the bunker by any way but walking: nothing of the water may stick
	static void Release(PlayerBase p)
	{
		if (p.m_DfbFlags == DFB_Body.LIT || !p.GetIdentity())
			return;
		p.m_DfbLit = true;
		p.m_DfbHolding = false;
		p.m_DfbLung = 1;
		p.m_DfbFlags = DFB_Body.LIT;
		if (p.m_DfbDeep)
			p.DfbSetDeep(false, false);
		Param4<int, float, float, float> data = new Param4<int, float, float, float>(DFB_Body.LIT, 1, 0, 0);
		g_Game.RPCSingleParam(p, DFB_Const.RPC_BODY, data, true, p.GetIdentity());
	}

	protected void TickBody(PlayerBase p, float dt)
	{
		DFB_Config cfg = DFB_Config.Get();
		vector lpos = m_Inst.ToLocal(p.GetPosition());
		int area = m_Inst.m_Layout.AreaAt(lpos);
		bool deep = IsDeep(p, lpos, area);
		// the game's own key works too, but only while aiming
		bool want = p.m_DfbWantBreath || p.IsHoldingBreath();
		if (!want)
			p.m_DfbWinded = false;
		bool holding = want && !p.m_DfbWinded && !p.IsUnconscious();

		float air = 0;
		array<DFB_DiveTank> tanks = new array<DFB_DiveTank>;
		if (deep || area < 0 || m_Inst.Area(area).IsWet())
			Tanks(p, tanks);
		foreach (DFB_DiveTank tank : tanks)
			air += tank.GetQuantity();

		bool choking = false;
		if (deep && !holding)
		{
			if (air > 0)
			{
				p.m_DfbAirDebt += 100 * dt / cfg.tankSeconds;
				if (p.m_DfbAirDebt >= 0.5)
				{
					Breathe(p, tanks, p.m_DfbAirDebt);
					p.m_DfbAirDebt = 0;
				}
			}
			else
				choking = true;
		}

		if (holding || choking)
		{
			float strain = 1;
			// who does not move needs half as much, but not in cold water
			if (!deep && p.m_MovementState.m_iMovement == 0)
				strain = 0.5;
			p.m_DfbLung -= strain * dt / cfg.breathSeconds;
			if (p.m_DfbLung <= 0)
			{
				p.m_DfbLung = 0;
				if (deep && air <= 0)
					DFB_Team.Hurt(p, "Health", cfg.drownPerSecond * dt);
				else if (!p.m_DfbWinded)
				{
					// it comes out louder than it should: whatever stands next to you turns round and has a look
					p.m_DfbWinded = true;
					holding = false;
					p.RequestSoundEventEx(EPlayerSoundEventID.EXHAUSTED_BREATH, true);
					m_Director.Gasp(p, 3, true);
					float clock = g_Game.GetTickTime();
					if (clock - p.m_DfbGaspAt > AGAIN)
						p.m_DfbCalm = CALM;
					p.m_DfbGaspAt = clock;
				}
			}
		}
		else
		{
			float refill = dt / (cfg.breathSeconds * 0.2);
			// quiet breaths are shallow ones
			if (p.m_DfbCalm > 0)
				refill *= 0.5;
			p.m_DfbLung = Math.Min(1, p.m_DfbLung + refill);
		}
		if (p.m_DfbCalm > 0)
			p.m_DfbCalm -= dt;
		// letting go is quiet for a moment, enough for the next step
		if (holding)
			p.m_DfbQuiet = 1.2;
		else if (p.m_DfbQuiet > 0)
			p.m_DfbQuiet -= dt;
		p.m_DfbHolding = holding || (p.m_DfbQuiet > 0 && !p.m_DfbWinded) || p.m_DfbCalm > 0;

		if (deep && !WearsWetsuit(p))
		{
			p.m_DfbCold += dt;
			if (p.m_DfbCold > 8)
			{
				if (p.m_DfbCold - dt <= 8)
					DFB_Util.Tell(p, "The cold goes straight through your clothes. You will not last long in here without a wetsuit.");
				DFB_Team.Hurt(p, "Health", cfg.coldWaterPerSecond * dt);
			}
		}
		else if (!deep)
			p.m_DfbCold = 0;

		if (deep && !p.m_DfbDeep && tanks.Count() == 0)
			DFB_Util.Tell(p, "No air tank. What is in your lungs is all you have.");
		if (deep != p.m_DfbDeep)
			p.DfbSetDeep(deep, cfg.swimPose == 1);

		int flags = 0;
		if (holding)
			flags |= DFB_Body.HOLDING;
		if (deep)
			flags |= DFB_Body.DEEP;
		if (p.m_DfbLit)
			flags |= DFB_Body.LIT;
		if (cfg.swimPose == 1)
			flags |= DFB_Body.SWIM;
		if (tanks.Count() > 0)
			flags |= DFB_Body.TANK;
		if (DFB_Film.IsOn())
			flags |= DFB_Body.FILM;
		if (DFB_Core.Get() && DFB_Core.Get().m_Team.HasEye(p))
			flags |= DFB_Body.EYE;
		if (g_Game.GetTickTime() < p.m_DfbJamUntil)
			flags |= DFB_Body.JAM;
		float reach = Reach(p);
		p.m_DfbSendTimer -= dt;
		if (flags != p.m_DfbFlags || (p.m_DfbSendTimer <= 0 && Math.AbsFloat(reach - p.m_DfbTold) > 0.2) || (p.m_DfbSendTimer <= 0 && (deep || p.m_DfbLung < 1)) || p.m_DfbSendTimer < -5)
		{
			bool must = flags != p.m_DfbFlags;
			p.m_DfbFlags = flags;
			p.m_DfbSendTimer = 0.3;
			p.m_DfbTold = reach;
			Param4<int, float, float, float> data = new Param4<int, float, float, float>(flags, p.m_DfbLung, air, reach);
			g_Game.RPCSingleParam(p, DFB_Const.RPC_BODY, data, must, p.GetIdentity());
		}
	}

	//! empties one tank after the other
	protected void Breathe(PlayerBase p, array<DFB_DiveTank> tanks, float amount)
	{
		foreach (DFB_DiveTank tank : tanks)
		{
			float before = tank.GetQuantity();
			if (before <= 0)
				continue;
			tank.AddQuantity(-amount, false);
			float after = tank.GetQuantity();
			if (before > 25 && after <= 25)
				DFB_Util.Tell(p, "The needle is in the red. A quarter of this tank is left.");
			if (after <= 0)
				DFB_Util.Tell(p, "This tank is empty.");
			return;
		}
	}
}

class DFB_DiveTank extends ItemBase
{
}

// Under water the player walks the bottom like a diver with weights on: the game itself can only swim on the sea.
modded class DayZPlayerImplementSwimming
{
	override bool HandleSwimming(int pCurrentCommandID, HumanCommandMove pCMove, HumanMovementState pState)
	{
		PlayerBase diver = PlayerBase.Cast(m_pPlayer);
		if (!diver || !diver.m_DfbDeep)
			return super.HandleSwimming(pCurrentCommandID, pCMove, pState);
		if (!diver.m_DfbSwim)
		{
			bool handled = super.HandleSwimming(pCurrentCommandID, pCMove, pState);
			if (!handled && pCMove && pCurrentCommandID == DayZPlayerConstants.COMMANDID_MOVE)
				pCMove.SetCurrentWaterLevel(1);
			return handled;
		}
		// swimPose = 1 in config.json: the game's swimming animation, on trial
		if (pCurrentCommandID == DayZPlayerConstants.COMMANDID_UNCONSCIOUS || pCurrentCommandID == DayZPlayerConstants.COMMANDID_DAMAGE)
			return false;
		if (pCurrentCommandID != DayZPlayerConstants.COMMANDID_SWIM)
			m_pPlayer.StartCommand_Swim();
		m_bWasSwimming = true;
		return true;
	}
}
