// The opening scene. Each slot is its own copy of the set, so several players can go through it at once.
class DFB_Intro
{
	ref DFB_Instance m_Inst;	// the only owner of this copy, without ref it is deleted right after start-up
	ref DFB_Director m_Dir;
	PlayerBase m_Player;
	string m_Uid;
	protected float m_Time;
	protected float m_DeadTimer;
	protected float m_BangTime;
	protected float m_NextWave;
	protected bool m_Alarm;
	protected bool m_Horde;
	protected bool m_Open;
	protected DFB_Door m_HordeDoor;
	protected int m_PenArea;
	protected int m_RunArea;
	protected int m_CheckArea;
	protected int m_Step;			// 0 empty the pockets, 1 clothes, 2 rifle, 3 done
	protected float m_StepAt;

	void DFB_Intro(DFB_Instance inst)
	{
		m_Inst = inst;
		m_Dir = new DFB_Director(inst, false);
		m_PenArea = inst.m_Layout.AreaIndex("i_pen");
		m_RunArea = inst.m_Layout.AreaIndex("i_run");
		m_CheckArea = inst.m_Layout.AreaIndex("i_check");
		for (int i = 0; i < inst.m_Layout.m_Portals.Count(); i++)
		{
			if (inst.m_Layout.m_Portals.Get(i).m_Kind == DFB_PortalKind.HORDE)
				m_HordeDoor = inst.DoorOf(i);
		}
		Reset();
	}

	bool IsFree()
	{
		return m_Uid == "";
	}

	vector StartPosition()
	{
		return m_Inst.ToWorld(m_Inst.m_Layout.m_Starts.Get(0));
	}

	protected void SetLights(int lamps, int beacons)
	{
		foreach (DFB_Lamp l : m_Inst.m_Lamps)
		{
			if (DFB_Beacon.Cast(l))
				l.SetGlow(beacons);
			else
				l.SetGlow(lamps);
		}
	}

	void Reset()
	{
		m_Dir.Clear();
		m_Player = null;
		m_Uid = "";
		m_Time = 0;
		m_DeadTimer = 0;
		m_BangTime = 0;
		m_NextWave = 0;
		m_Alarm = false;
		m_Horde = false;
		m_Open = false;
		foreach (int idx, DFB_Door d : m_Inst.m_Doors)
			d.Restore();
		if (m_HordeDoor)
			m_HordeDoor.SetSealed(true);
		SetLights(DFB_Glow.LAMP, DFB_Glow.OFF);
	}

	void Reserve(string uid)
	{
		Reset();
		m_Uid = uid;
	}

	//! `wait`: time for things the player has just dropped to leave the hands
	void Begin(PlayerBase player, float wait = 0)
	{
		m_Player = player;
		m_Time = 0;
		m_Step = 0;
		m_StepAt = wait;
		if (wait <= 0)
			TickGear();
	}

	//! Items that are dropped or deleted keep their slot for a moment, and nothing new fits in there. So one thing after the other.
	protected void TickGear()
	{
		if (m_Step > 2 || m_Time < m_StepAt)
			return;
		if (m_Step == 0)
		{
			m_Player.RemoveAllItems();
			DFB_Util.Teleport(m_Player, StartPosition());
			m_Step = 1;
			m_StepAt = m_Time + 0.6;
			return;
		}
		if (m_Step == 1)
		{
			Dress(m_Player);
			m_Step = 2;
			m_StepAt = m_Time + 0.3;
			return;
		}
		if (GiveGun(m_Player))
		{
			m_Step = 3;
			return;
		}
		m_StepAt = m_Time + 0.5;
		if (m_Time > 7)
		{
			DFB_Util.GiveOrDrop(m_Player, "M4A1");
			m_Step = 3;
		}
	}

	protected void Dress(PlayerBase player)
	{
		DFB_Util.Wear(player, "GorkaEJacket_Autumn");
		DFB_Util.Wear(player, "GorkaPants_Autumn");
		DFB_Util.Wear(player, "CombatBoots_Black");
		DFB_Util.Wear(player, "OMNOGloves_Gray");
		DFB_Util.Wear(player, "Mich2001Helmet");
		EntityAI vest = DFB_Util.Wear(player, "PlateCarrierVest");
		if (vest)
			vest.GetInventory().CreateAttachment("PlateCarrierPouches");
		for (int i = 0; i < 4; i++)
			DFB_Util.GiveOrDrop(player, "Mag_STANAG_60Rnd");
		DFB_Util.GiveOrDrop(player, "BandageDressing");
	}

	protected bool GiveGun(PlayerBase player)
	{
		if (player.GetHumanInventory().GetEntityInHands())
			return false;
		Weapon_Base gun = Weapon_Base.Cast(player.GetHumanInventory().CreateInHands("M4A1"));
		if (!gun)
			return false;
		gun.GetInventory().CreateAttachment("M4_RISHndgrd");
		gun.GetInventory().CreateAttachment("M4_OEBttstck");
		gun.GetInventory().CreateAttachment("M68Optic");
		gun.SpawnAttachedMagazine("Mag_STANAG_60Rnd");
		return true;
	}

	protected void Wave(int count, bool pen)
	{
		for (int i = 0; i < count; i++)
		{
			int area = m_PenArea;
			if (!pen && Math.RandomFloat01() < 0.3)
				area = m_RunArea;
			DFB_SpawnJob job = m_Dir.Enqueue(DFB_Config.Get().hallZombies.GetRandomElement(), m_Inst.FreePoint(area, 0.7));
			job.m_Fixed = true;
			job.m_Target = m_Player;
		}
	}

	void Tick(float dt)
	{
		if (m_Uid == "")
			return;
		m_Time += dt;

		if (!m_Player)
		{
			// reserved, but the character never arrived or has left
			if (m_Time > 40)
				Reset();
			return;
		}

		array<PlayerBase> one = new array<PlayerBase>;
		one.Insert(m_Player);
		m_Dir.Tick(dt, one);

		if (!m_Player.IsAlive())
		{
			m_DeadTimer += dt;
			if (m_DeadTimer > 25)
				Reset();
			return;
		}

		TickGear();
		if (m_Step == 0)
			return;
		vector lpos = m_Inst.ToLocal(m_Player.GetPosition());
		if (!m_Alarm && m_Time > 3)
		{
			m_Alarm = true;
			SetLights(DFB_Glow.LAMP, DFB_Glow.RED);
			DFB_Cue.Send(m_Player, DFB_Cue.ALARM);
			DFB_Util.Tell(m_Player, "CONTAINMENT BREACH. All hands to the inner checkpoint.");
		}
		// passing the start of the security window, or dawdling
		if (!m_Horde && m_Alarm && (lpos[0] > 16 || m_Time > 45))
		{
			m_Horde = true;
			Wave(DFB_Config.Get().introHordeSize, true);
			m_NextWave = m_Time + 20;
			if (m_HordeDoor)
				m_HordeDoor.PlaySfx(DFB_Sfx.SCREAM);
			DFB_Cue.Send(m_Player, DFB_Cue.HOWL);
			DFB_Cue.Send(m_Player, DFB_Cue.HORDE);
		}
		if (!m_Horde)
			return;

		if (!m_Open && m_HordeDoor)
		{
			int atDoor = 0;
			foreach (DFB_Brain b : m_Dir.m_Brains)
			{
				if (b && b.m_Z && vector.Distance(b.m_Z.GetPosition(), m_HordeDoor.GetPosition()) < 3)
					atDoor++;
			}
			if (atDoor > 0 && m_BangTime == 0)
				m_BangTime = m_Time;
			if (m_BangTime > 0 && m_Time - m_BangTime > 14)
			{
				m_Open = true;
				m_HordeDoor.BreakOpen();
			}
		}

		// there is always more of them than ammunition
		if (m_Time > m_NextWave && m_Dir.Living() < DFB_Config.Get().introHordeSize)
		{
			m_NextWave = m_Time + 3;
			Wave(5, !m_Open);
		}
		if (m_Time > DFB_Config.Get().introForceDeathSeconds)
			m_Player.DecreaseHealth("", "Health", 9 * dt);
		if (m_Inst.AreaAt(m_Player.GetPosition()) < 0 && m_Time > 5)
			DFB_Util.Teleport(m_Player, StartPosition());
	}
}
