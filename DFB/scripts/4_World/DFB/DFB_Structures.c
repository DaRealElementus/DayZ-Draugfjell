enum DFB_Glow
{
	OFF,
	RED,
	GREEN,
	SCREEN,
	LAMP
}

// one-shot sounds a structure can play on every client in range
class DFB_Sfx
{
	static const int NONE = 0;
	static const int BANG = 1;
	static const int SMASH = 2;
	static const int BUZZ = 3;
	static const int CLICK = 4;
	static const int OK = 5;
	static const int ROAR = 6;
	static const int BELL = 7;
	static const int SCREAM = 8;
	static const int BRAKES = 9;

	static string SoundSet(int id)
	{
		switch (id)
		{
			case BANG: return "DFB_Bang_SoundSet";
			case SMASH: return "DFB_Break_SoundSet";
			case BUZZ: return "DFB_Buzz_SoundSet";
			case CLICK: return "DFB_Switch_SoundSet";
			case OK: return "DFB_Ok_SoundSet";
			case ROAR: return "DFB_Roar_SoundSet";
			case BELL: return "DFB_Bell_SoundSet";
			case SCREAM: return "DFB_Scream_SoundSet";
			case BRAKES: return "DFB_Brakes_SoundSet";
		}
		return "";
	}
}

class DFB_Struct extends House
{
	protected int m_SfxId;
	protected int m_SfxSeq;
	protected int m_SfxSeqLocal = -1;
	protected int m_Glow;
	protected int m_GlowLocal = -1;

	// server side links
	DFB_Instance m_Owner;
	int m_AreaIdx = -1;

	void DFB_Struct()
	{
		RegisterNetSyncVariableInt("m_SfxId", 0, 15);
		RegisterNetSyncVariableInt("m_SfxSeq", 0, 15);
		RegisterNetSyncVariableInt("m_Glow", 0, 7);
	}

	void PlaySfx(int id)
	{
		m_SfxId = id;
		m_SfxSeq = (m_SfxSeq + 1) % 16;
		SetSynchDirty();
	}

	void SetGlow(int glow)
	{
		if (glow == m_Glow)
			return;
		m_Glow = glow;
		SetSynchDirty();
	}

	int GetGlow()
	{
		return m_Glow;
	}

	vector SoundPosition()
	{
		return GetPosition() + "0 1.2 0";
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		if (g_Game.IsDedicatedServer())
			return;

		if (m_SfxSeqLocal != m_SfxSeq)
		{
			// the first sync only tells us where the counter stands
			if (m_SfxSeqLocal >= 0 && m_SfxId != DFB_Sfx.NONE)
			{
				EffectSound snd = SEffectManager.PlaySound(DFB_Sfx.SoundSet(m_SfxId), SoundPosition());
				if (snd)
					snd.SetAutodestroy(true);
			}
			m_SfxSeqLocal = m_SfxSeq;
		}

		if (m_GlowLocal != m_Glow)
		{
			m_GlowLocal = m_Glow;
			ApplyGlow();
		}
	}

	protected string GlowMaterial(int glow)
	{
		switch (glow)
		{
			case DFB_Glow.RED: return "DFB\\data\\dfb_red_on.rvmat";
			case DFB_Glow.GREEN: return "DFB\\data\\dfb_green_on.rvmat";
			case DFB_Glow.SCREEN: return "DFB\\data\\dfb_screen_on.rvmat";
			case DFB_Glow.LAMP: return "DFB\\data\\dfb_lamp_on.rvmat";
		}
		return "DFB\\data\\dfb_lamp.rvmat";
	}

	//! client side, called when the synced glow changes
	protected void ApplyGlow()
	{
		SetObjectMaterial(0, GlowMaterial(m_Glow));
	}
}

//! walls, floor and ceiling of one room
class DFB_AreaBase extends House
{
}

class DFB_Lamp extends DFB_Struct
{
	protected ScriptedLightBase m_Light;

	void ~DFB_Lamp()
	{
		RemoveLight();
	}

	protected void RemoveLight()
	{
		if (m_Light && g_Game)
			m_Light.Destroy();
		m_Light = null;
	}

	protected typename LampLightClass()
	{
		return DFB_LampLight;
	}

	override protected void ApplyGlow()
	{
		super.ApplyGlow();
		RemoveLight();
		if (m_Glow == DFB_Glow.OFF)
			return;
		m_Light = ScriptedLightBase.CreateLight(LampLightClass(), GetPosition() + "0 -0.45 0");
	}
}

class DFB_Beacon extends DFB_Lamp
{
	protected EffectSound m_Siren;

	void ~DFB_Beacon()
	{
		if (m_Siren && g_Game)
			StopSoundSet(m_Siren);
	}

	override protected typename LampLightClass()
	{
		return DFB_BeaconLight;
	}

	override protected void ApplyGlow()
	{
		super.ApplyGlow();
		if (m_Siren)
			StopSoundSet(m_Siren);
		if (m_Glow != DFB_Glow.OFF)
			PlaySoundSetLoop(m_Siren, "DFB_Siren_SoundSet", 0.5, 0.5);
	}
}

class DFB_Door extends DFB_Struct
{
	// synced
	protected bool m_Sealed;
	protected bool m_Broken;
	protected bool m_Protected;
	protected int m_Damage;

	// server
	int m_PortalIdx = -1;
	protected float m_HP;
	protected float m_SfxCooldown;
	protected float m_CloseTimer;

	// every door on this machine, for the close action
	static ref array<DFB_Door> s_Doors = new array<DFB_Door>;

	void ~DFB_Door()
	{
		if (s_Doors)
			s_Doors.RemoveItem(this);
	}

	//! The open leaf hangs in the ceiling where nobody looks, so closing goes by the doorway in front of the player.
	static DFB_Door ToClose(PlayerBase player)
	{
		if (!player || !s_Doors)
			return null;
		vector pos = player.GetPosition();
		vector facing = player.GetDirection();
		facing[1] = 0;
		facing.Normalize();
		DFB_Door best;
		float bestD = 2.6;
		foreach (DFB_Door d : s_Doors)
		{
			if (!d || vector.Distance(d.GetPosition(), pos) > 3 || !d.HandClosable())
				continue;
			vector spot = d.WorldToModel(pos);
			// not while standing right under it
			if (Math.AbsFloat(spot[2] - 0.28) < 0.45 && Math.AbsFloat(spot[0]) < 1.1)
				continue;
			vector to = d.ModelToWorld("0 0 0.28") - pos;
			to[1] = 0;
			float gap = to.Length();
			if (gap > bestD || vector.Dot(to.Normalized(), facing) < 0.6)
				continue;
			bestD = gap;
			best = d;
		}
		return best;
	}

	bool HandClosable()
	{
		return !m_Broken && IsDoorOpened(0) && CanDoorBeClosed(0);
	}

	void DFB_Door()
	{
		s_Doors.Insert(this);
		RegisterNetSyncVariableBool("m_Sealed");
		RegisterNetSyncVariableBool("m_Broken");
		RegisterNetSyncVariableBool("m_Protected");
		RegisterNetSyncVariableInt("m_Damage", 0, 10);
		m_HP = 600;
	}

	bool IsSealed()
	{
		return m_Sealed;
	}

	bool IsBroken()
	{
		return m_Broken;
	}

	bool IsDamaged()
	{
		return m_Broken || m_Damage > 0;
	}

	bool IsProtected()
	{
		return m_Protected;
	}

	bool IsPassable()
	{
		return m_Broken || IsDoorOpen(0);
	}

	void SetSealed(bool state)
	{
		m_Sealed = state;
		if (state && IsDoorOpened(0))
			CloseDoor(0);
		UpdateGlow();
	}

	void SetProtected(bool state)
	{
		if (m_Protected == state)
			return;
		m_Protected = state;
		if (state)
			Restore();
		UpdateGlow();
	}

	void Restore()
	{
		m_HP = DFB_Config.Get().doorHealth;
		m_Damage = 0;
		if (m_Broken)
		{
			m_Broken = false;
			CloseDoor(0);
		}
		SetSynchDirty();
	}

	protected void UpdateGlow()
	{
		int glow = DFB_Glow.OFF;
		if (m_Protected)
			glow = DFB_Glow.GREEN;
		if (m_Sealed)
			glow = DFB_Glow.RED;
		SetGlow(glow);
		SetSynchDirty();
	}

	void ForceOpen()
	{
		m_Sealed = false;
		OpenDoor(0);
		UpdateGlow();
	}

	//! zombie hit. Powered and sealed doors shrug it off, but still make the noise.
	void Bash(float damage)
	{
		if (IsPassable())
			return;
		float now = g_Game.GetTickTime();
		if (now > m_SfxCooldown)
		{
			m_SfxCooldown = now + 0.35;
			PlaySfx(DFB_Sfx.BANG);
		}
		if (m_Protected || m_Sealed)
			return;
		m_HP -= damage;
		if (m_HP <= 0)
		{
			BreakOpen();
			return;
		}
		int dmg = Math.Clamp(Math.Ceil(10 - 10 * m_HP / DFB_Config.Get().doorHealth), 0, 10);
		if (dmg != m_Damage)
		{
			m_Damage = dmg;
			SetSynchDirty();
		}
	}

	void BreakOpen()
	{
		m_HP = 0;
		m_Damage = 10;
		m_Broken = true;
		m_Sealed = false;
		OpenDoor(0);
		PlaySfx(DFB_Sfx.SMASH);
		UpdateGlow();
	}

	//! powered doors close themselves behind people
	void TickServer(float dt)
	{
		if (!m_Protected || m_Broken || !IsDoorOpened(0))
		{
			m_CloseTimer = 0;
			return;
		}
		m_CloseTimer += dt;
		if (m_CloseTimer < 7)
			return;
		if (DFB_Core.Get() && DFB_Core.Get().AnyoneNear(GetPosition(), 1.6))
			return;
		m_CloseTimer = 0;
		CloseDoor(0);
	}

	override bool CanDoorBeOpened(notnull DoorManipulationParams params)
	{
		if (m_Sealed || m_Broken)
			return false;
		return super.CanDoorBeOpened(params);
	}

	override bool CanDoorBeClosed(int doorIndex)
	{
		if (m_Broken)
			return false;
		return super.CanDoorBeClosed(doorIndex);
	}
}

//! sliding door of the tram, and the gate behind it at the mine and the labs
class DFB_TramDoor extends DFB_Door
{
	override bool HandClosable()
	{
		return false;
	}

	override void TickServer(float dt)
	{
	}
}

//! furniture of one room
class DFB_SetBase extends House
{
}

// ---------------------------------------------------------------------------------------------
enum DFB_StationState
{
	IDLE,		// nothing inserted / switched off
	READY,		// usable
	BUSY,		// working
	BROKEN
}

class DFB_Station extends DFB_Struct
{
	// synced
	protected int m_Index;
	protected int m_State;
	protected int m_Percent;

	// server
	float m_Timer;
	float m_Duration;

	// client
	protected EffectSound m_Loop;
	protected string m_LoopSet;
	protected ScriptedLightBase m_Panel;

	void DFB_Station()
	{
		RegisterNetSyncVariableInt("m_Index", 0, 15);
		RegisterNetSyncVariableInt("m_State", 0, 3);
		RegisterNetSyncVariableInt("m_Percent", 0, 100);
	}

	void ~DFB_Station()
	{
		if (!g_Game)
			return;
		if (m_Loop)
			StopSoundSet(m_Loop);
		if (m_Panel)
			m_Panel.Destroy();
	}

	int Kind()
	{
		return -1;
	}

	int GetIndex()
	{
		return m_Index;
	}

	void SetIndex(int i)
	{
		m_Index = i;
		SetSynchDirty();
	}

	int GetState()
	{
		return m_State;
	}

	void SetState(int s)
	{
		if (m_State == s)
			return;
		m_State = s;
		SetSynchDirty();
	}

	int GetPercent()
	{
		return m_Percent;
	}

	void SetPercent(float p)
	{
		int v = Math.Clamp(Math.Round(p), 0, 100);
		if (v == m_Percent)
			return;
		m_Percent = v;
		SetSynchDirty();
	}

	//! where finished products drop out
	vector OutputPosition()
	{
		return GetPosition() + GetDirection() * 1.1 + "0 0.1 0";
	}

	//! text for the interact prompt, "" when there is nothing to do by hand. Runs on client and server.
	string UseText(PlayerBase player)
	{
		return "";
	}

	//! text for inserting the held item, "" when the item does not belong here. Runs on client and server.
	string InsertText(PlayerBase player, ItemBase item)
	{
		return "";
	}

	protected string LoopSoundSet()
	{
		return "";
	}

	protected bool HasPanelLight()
	{
		return true;
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		if (g_Game.IsDedicatedServer())
			return;
		string want = LoopSoundSet();
		if (want != m_LoopSet)
		{
			if (m_Loop)
				StopSoundSet(m_Loop);
			m_LoopSet = want;
			if (want != "")
				PlaySoundSetLoop(m_Loop, want, 0.5, 0.5);
		}
	}

	override protected void ApplyGlow()
	{
		super.ApplyGlow();
		if (m_Panel)
			m_Panel.Destroy();
		m_Panel = null;
		if (m_Glow == DFB_Glow.OFF || !HasPanelLight())
			return;
		m_Panel = ScriptedLightBase.CreateLight(DFB_PanelLight, GetPosition() + GetDirection() * 0.9 + "0 1.4 0");
		if (!m_Panel)
			return;
		vector c = "0.2 1 0.3";
		if (m_Glow == DFB_Glow.RED)
			c = "1 0.1 0.05";
		if (m_Glow == DFB_Glow.SCREEN)
			c = "0.3 0.8 1";
		m_Panel.SetAmbientColor(c[0], c[1], c[2]);
		m_Panel.SetDiffuseColor(c[0], c[1], c[2]);
	}
}

class DFB_GeneratorBase extends DFB_Station
{
	float m_HP;

	override int Kind()
	{
		return DFB_StationKind.GENERATOR;
	}

	bool IsRunning()
	{
		return m_State == DFB_StationState.BUSY;
	}

	string NeededPart()
	{
		switch (m_Index)
		{
			case 0: return "DFB_TurbineRotor";
			case 1: return "DFB_IgnitionCoil";
		}
		return "DFB_CableSpool";
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (m_State != DFB_StationState.IDLE || item.GetType() != NeededPart())
			return "";
		switch (m_Index)
		{
			case 0: return "Seat the rotor";
			case 1: return "Fit the ignition coil";
		}
		return "Rewire the generator";
	}

	override protected string LoopSoundSet()
	{
		if (IsRunning())
			return "DFB_Hum_SoundSet";
		return "";
	}
}

class DFB_Turbine extends DFB_GeneratorBase
{
	override protected string LoopSoundSet()
	{
		if (IsRunning())
			return "DFB_Turbine_SoundSet";
		return "";
	}

}

class DFB_Generator extends DFB_GeneratorBase
{
}

//! One circuit on the touch screen in the power station. All of them stand in the same place, each has the shape of its rooms on the map.
class DFB_Breaker extends DFB_Station
{
	static const int LAMPS = 12;	// from here on: the line lamps in the corner

	override int Kind()
	{
		return DFB_StationKind.BREAKER;
	}

	bool IsSwitch()
	{
		return m_Index < LAMPS && m_Index != DFB_Room.POWER && m_Index != DFB_Room.TRAM;
	}

	override string UseText(PlayerBase player)
	{
		if (!IsSwitch())
			return "";
		// tens: lines in use, ones: lines there are
		int used = m_Percent / 10;
		int lines = m_Percent % 10;
		string load = " (" + used.ToString() + " of " + lines.ToString() + " lines in use)";
		if (m_State == DFB_StationState.READY)
			return "Cut power: " + DFB_Room.Name(m_Index) + load;
		return "Route power: " + DFB_Room.Name(m_Index) + load;
	}

	override protected string GlowMaterial(int glow)
	{
		if (glow == DFB_Glow.GREEN)
			return "DFB\\data\\dfb_board_on.rvmat";
		if (glow == DFB_Glow.OFF)
			return "DFB\\data\\dfb_board.rvmat";
		return "DFB\\data\\dfb_board_idle.rvmat";
	}

	// one light for the whole screen
	override protected bool HasPanelLight()
	{
		return m_Index == DFB_Room.POWER;
	}
}

class DFB_Zone1 extends DFB_Breaker {}
class DFB_Zone2 extends DFB_Breaker {}
class DFB_Zone3 extends DFB_Breaker {}
class DFB_Zone4 extends DFB_Breaker {}
class DFB_Zone5 extends DFB_Breaker {}
class DFB_Zone6 extends DFB_Breaker {}
class DFB_Zone7 extends DFB_Breaker {}
class DFB_Zone8 extends DFB_Breaker {}
class DFB_Zone9 extends DFB_Breaker {}
class DFB_Zone10 extends DFB_Breaker {}
class DFB_Zone11 extends DFB_Breaker {}
class DFB_Gridslot1 extends DFB_Breaker {}
class DFB_Gridslot2 extends DFB_Breaker {}
class DFB_Gridslot3 extends DFB_Breaker {}
class DFB_Gridslot4 extends DFB_Breaker {}

class DFB_Console extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.CONSOLE;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Start the lockdown override";
		return "";
	}

	override protected string LoopSoundSet()
	{
		if (m_State == DFB_StationState.BUSY)
			return "DFB_Siren_SoundSet";
		return "";
	}
}

class DFB_Centrifuge extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.CENTRIFUGE;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (m_State == DFB_StationState.READY && item.GetType() == "DFB_SampleVialFull")
			return "Load the tissue sample";
		return "";
	}

	override protected string LoopSoundSet()
	{
		if (m_State == DFB_StationState.BUSY)
			return "DFB_Hum_SoundSet";
		return "";
	}
}

class DFB_Encoder extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.ENCODER;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (m_State == DFB_StationState.READY && item.GetType() == "DFB_KeycardRaw")
			return "Encode the keycard";
		return "";
	}

	override protected string LoopSoundSet()
	{
		if (m_State == DFB_StationState.BUSY)
			return "DFB_Hum_SoundSet";
		return "";
	}
}

class DFB_Reader extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.READER;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (m_State != DFB_StationState.BUSY && item.GetType() == "DFB_LabKeycard")
			return "Swipe the lab keycard";
		return "";
	}
}

class DFB_Valve extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.VALVE;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Purge the containment line";
		return "";
	}
}

class DFB_Incinerator extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.INCINERATOR;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (m_State == DFB_StationState.READY && item.GetType() == "DFB_FleshCore")
			return "Burn the core";
		return "";
	}

	override protected string LoopSoundSet()
	{
		if (m_State == DFB_StationState.BUSY)
			return "DFB_Drone_SoundSet";
		return "";
	}
}

//! destination button in the tram
class DFB_Trampanel extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.TRAM;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State != DFB_StationState.READY)
			return "";
		if (m_Index >= DFB_Rail.CALL)
			return "Call the tram";
		return "Ride to " + DFB_Rail.Name(m_Index);
	}
}

//! the post on a platform
class DFB_Tramcall extends DFB_Trampanel
{
}

class DFB_Locker extends DFB_Station
{
	static const int RADIATION = 10;	// from this index on: suits for the canister, open from the roof step to the end of the breach

	override int Kind()
	{
		return DFB_StationKind.LOCKER;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
		{
			if (m_Index >= RADIATION)
				return "Put on a radiation suit";
			return "Take an NBC suit";
		}
		return "";
	}
}

class DFB_Lever extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.EXIT;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Leave the bunker";
		return "";
	}
}

class DFB_Hatch extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.HATCH;
	}

	override string UseText(PlayerBase player)
	{
		return "Enter the bunker";
	}
}

// --------------------------------------------------------------------------------------------- helipad
class DFB_Radioset extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.RADIO;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (item.GetType() == "DFB_RadioTube")
			return "Fit the radio tube";
		return "";
	}
}

class DFB_Roofswitch extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.ROOF;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.BUSY)
			return "";
		return "Open the helipad roof";
	}

	override protected string LoopSoundSet()
	{
		if (m_State == DFB_StationState.BUSY)
			return "DFB_Siren_SoundSet";
		return "";
	}
}

class DFB_Vent extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.VENT;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.BUSY)
			return "";
		return "Start the ventilation";
	}

	override protected string LoopSoundSet()
	{
		if (m_State == DFB_StationState.BUSY)
			return "DFB_Vent_SoundSet";
		return "";
	}
}

class DFB_Cask extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.CASK;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (item.GetType() == "DFB_Isotope")
			return "Seal the canister in the cask";
		return "";
	}
}

class DFB_Maskbox extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.MASKS;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Take an emergency gas mask";
		return "";
	}
}

//! IDLE = open, BUSY = plate is on but loose, READY = bolted
class DFB_Breach extends DFB_Station
{
	protected Particle m_Gas;

	void ~DFB_Breach()
	{
		if (m_Gas && g_Game)
			m_Gas.Stop();
	}

	override int Kind()
	{
		return DFB_StationKind.BREACH;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (m_State == DFB_StationState.IDLE && item.GetType() == "DFB_SteelPlate")
			return "Put the plate over the hole";
		return "";
	}

	//! something is always moaning on the other side
	override protected string LoopSoundSet()
	{
		if (m_State == DFB_StationState.IDLE)
			return "DFB_Moans_SoundSet";
		return "";
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		if (g_Game.IsDedicatedServer())
			return;
		if (m_State == DFB_StationState.IDLE && !m_Gas)
			m_Gas = Particle.PlayOnObject(ParticleList.CONTAMINATED_AREA_GAS_TINY, this, "0 1.2 0.6");
		else if (m_State != DFB_StationState.IDLE && m_Gas)
		{
			m_Gas.Stop();
			m_Gas = null;
		}
	}
}

//! what lies round the wreck. It burns for as long as the wreck is there, also for players who come later.
class DFB_Padrubble extends DFB_Struct
{
	protected ref array<Particle> m_Fires = new array<Particle>;
	protected ScriptedLightBase m_FireLight;

	override void EEInit()
	{
		super.EEInit();
		if (!g_Game.IsDedicatedServer())
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(this.Ignite, 200, false);
	}

	void Ignite()
	{
		vector at = GetPosition();
		Burn(ParticleList.BONFIRE_FIRE, at + "2.4 0.3 1.7");
		Burn(ParticleList.BONFIRE_FIRE, at + "-3.2 0.2 -1.9");
		Burn(ParticleList.BONFIRE_SMOKE, at + "0 1.5 0");
		Burn(ParticleList.LEVER_SPARKS, at + "4.6 1.6 0");
		m_FireLight = ScriptedLightBase.CreateLight(DFB_FireLight, at + "0 2.6 2");
	}

	protected void Burn(int id, vector pos)
	{
		Particle fire = Particle.PlayInWorld(id, pos);
		if (fire)
			m_Fires.Insert(fire);
	}

	override void EEDelete(EntityAI parent)
	{
		super.EEDelete(parent);
		foreach (Particle fire : m_Fires)
		{
			if (fire)
				fire.Stop();
		}
		m_Fires.Clear();
		if (m_FireLight)
			m_FireLight.Destroy();
	}
}

//! grey daylight at the top of the silo
class DFB_Padsky extends DFB_Lamp
{
	override protected typename LampLightClass()
	{
		return DFB_SkyLight;
	}
}

// --------------------------------------------------------------------------------------------- garrison and cave
//! the colonel's key opens the shaft from here
class DFB_Commander extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.COMMAND;
	}

	override string InsertText(PlayerBase player, ItemBase item)
	{
		if (item.GetType() == "DFB_CommandKey")
		{
			switch (m_Index + 1)
			{
				case 1: return "Turn the key for RESERVE POWER: one more room";
				case 2: return "Turn the key for LOCKDOWN: half the infected";
				case 3: return "Turn the key for the ARMS LOCKER: launcher and grenades";
			}
		}
		return "";
	}
}

class DFB_Nvgcase extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.NVG;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Take a dose of Night Eye";
		return "Open the Night Eye locker (no power)";
	}
}

//! next to the chamber at the end of the range
class DFB_Cellpanel extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.CELL;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Open the chamber";
		if (m_State == DFB_StationState.BUSY)
			return "";
		return "Open the chamber (sealed)";
	}
}

//! a paper on the wall, see DFB_Files.c
class DFB_Dossier extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.DOSSIER;
	}

	override string UseText(PlayerBase player)
	{
		return "Read";
	}

	override protected bool HasPanelLight()
	{
		return false;
	}
}

class DFB_Divelocker extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.DIVELOCKER;
	}

	override string UseText(PlayerBase player)
	{
		return "Take a wetsuit and an air tank";
	}
}

class DFB_Compressor extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.COMPRESSOR;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Fill your air tanks";
		return "Fill your air tanks (no power)";
	}
}

class DFB_Floodlever extends DFB_Station
{
	override int Kind()
	{
		return DFB_StationKind.FLOODGATE;
	}

	override string UseText(PlayerBase player)
	{
		if (m_State == DFB_StationState.READY)
			return "Open the flood door";
		return "";
	}
}
