// The tram. DayZ has no way to carry people who walk about on something that moves, so there are two of it during a ride:
// - outside, every client moves an empty copy along the track. Whoever stands in its way on the server is hit.
// - the passengers are moved over to "car0", the same car right below the tunnel. It stands still, and their own client pulls a
//   copy of the whole line past its windows, so that everything they see is where it would be if the car had moved.
// Parked, it is one solid car with doors, lamp and five buttons.

//! what server and clients agree on
class DFB_Rail
{
	static const int STOPS = 5;
	static const int CALL = 10;			// index of the call posts: this + stop
	static const float Z = 81.55;		// middle of the track
	static const float CAR_X = 160;		// car0
	static const float CAR_Y = -13.5;
	static const float SHUT = 1.6;		// seconds: the doors are closed, the passengers change over
	static const float GONE = 2.4;		// the solid car is taken away, its copy has its place
	static const float GO = 3.2;
	static const float RAMP = 4;		// seconds to full speed, and back to a stop
	static const float BACK = 1.0;		// after the stop: the passengers change back
	static const float OPEN = 2.0;		// after the stop: doors

	static string Name(int stop)
	{
		switch (stop)
		{
			case 0: return "Hearth";
			case 1: return "Old Mine and helipad";
			case 2: return "Works";
			case 3: return "Labs and cave";
		}
		return "Citadel";
	}

	static string CarName(int stop)
	{
		return "car" + (stop + 1).ToString();
	}

	static float StopX(DFB_Layout l, int stop)
	{
		return l.m_Areas.Get(l.AreaIndex(CarName(stop))).Center()[0];
	}

	//! how long the car moves
	static float Seconds(float metres)
	{
		return RAMP + metres / Math.Max(DFB_Config.Get().tramSpeed, 1);
	}

	//! metres done after t seconds of `total`
	static float Along(float metres, float total, float t)
	{
		t = Math.Clamp(t, 0, total);
		float top = metres / (total - RAMP);
		if (t < RAMP)
			return top * t * t / (2 * RAMP);
		if (t > total - RAMP)
			return metres - top * (total - t) * (total - t) / (2 * RAMP);
		return top * (t - RAMP * 0.5);
	}
}

//! server
class DFB_Tram
{
	protected DFB_Core m_Core;
	protected DFB_Instance m_Inst;
	protected DFB_Layout m_L;
	protected int m_Stop = -1;			// where it stands, or comes from
	protected int m_To = -1;			// -1: it stands
	protected float m_Time;
	protected float m_Total;
	protected float m_FromX;
	protected float m_ToX;
	protected bool m_Boarded;
	protected bool m_Gone;
	protected bool m_Parked;
	protected bool m_Left;
	protected float m_Check;
	protected ref array<Object> m_Parts = new array<Object>;
	protected ref array<DFB_Door> m_CarDoors = new array<DFB_Door>;
	protected ref map<EntityAI, float> m_Hit = new map<EntityAI, float>;

	void DFB_Tram(DFB_Core core, DFB_Instance inst)
	{
		m_Core = core;
		m_Inst = inst;
		m_L = inst.m_Layout;
		for (int i = 0; i < DFB_Rail.STOPS; i++)
			m_L.m_Areas.Get(AreaOf(i)).m_Off = true;
		for (int g = 0; g < DFB_Rail.STOPS; g++)
		{
			DFB_Door gate = m_Inst.DoorOf(PortalOf(g));
			if (gate)
				gate.SetSealed(true);
		}
		// the car of the ride is always there, with its doors shut
		int ride = m_L.AreaIndex("car0");
		vector c = m_L.m_Areas.Get(ride).Center();
		c[1] = m_L.m_Areas.Get(ride).m_Y0;
		m_Inst.Place("DFB_TramDoor", c - Vector(0, 0, 1.3), 0);
		m_Inst.Place("DFB_TramDoor", c + Vector(0, 0, 1.3), 180);
		Buttons(ride, c, null);
		Park(0);
		OpenDoors();
	}

	protected int AreaOf(int stop)
	{
		return m_L.AreaIndex(DFB_Rail.CarName(stop));
	}

	bool IsMoving()
	{
		return m_To >= 0;
	}

	int Stop()
	{
		return m_Stop;
	}

	//! for whatever wants to know which rooms are near: people on a ride count as already there
	int Seat(int area)
	{
		if (area < 0 || m_L.m_Areas.Get(area).m_Name != "car0")
			return area;
		if (m_To >= 0)
			return AreaOf(m_To);
		return AreaOf(m_Stop);
	}

	//! the opening between platform and car
	protected int PortalOf(int stop)
	{
		int car = AreaOf(stop);
		for (int i = 0; i < m_L.m_Portals.Count(); i++)
		{
			if (m_L.m_Portals.Get(i).m_B == car)
				return i;
		}
		return -1;
	}

	//! the mine and the labs have a gate in the wall as well, and their platform on the other side
	static bool IsNorth(int stop)
	{
		return stop == 1 || stop == 3;
	}

	// ------------------------------------------------------------------ the parked car
	protected void Park(int stop)
	{
		m_Stop = stop;
		int area = AreaOf(stop);
		DFB_AreaDef def = m_L.m_Areas.Get(area);
		def.m_Off = false;
		vector c = def.Center();
		m_Parts.Insert(m_Inst.Place("DFB_Area_" + def.m_Name, c, 0));
		AddDoor(stop, c - Vector(0, 0, 1.3), 0, !IsNorth(stop));
		AddDoor(stop, c + Vector(0, 0, 1.3), 180, IsNorth(stop));

		DFB_Lamp lamp = DFB_Lamp.Cast(m_Inst.Place("DFB_Lamp", c + Vector(0, def.m_H - 0.02, 0), 0));
		if (lamp)
		{
			lamp.m_AreaIdx = area;
			m_Inst.m_Lamps.Insert(lamp);
			m_Parts.Insert(lamp);
		}
		Buttons(area, c, m_Parts);
		m_Core.Refresh();
	}

	protected void Buttons(int area, vector c, array<Object> list)
	{
		array<float> at = {-1.65, -1.1, 1.1, 1.65, 2.2};
		for (int i = 0; i < DFB_Rail.STOPS; i++)
		{
			DFB_StationDef b = new DFB_StationDef();
			b.m_Type = "DFB_Trampanel";
			b.m_Area = area;
			b.m_Pos = c + Vector(at.Get(i), 0, 1.05);
			b.m_Yaw = 180;
			b.m_Kind = DFB_StationKind.TRAM;
			b.m_Index = i;
			DFB_Station st = m_Inst.PlaceStation(b);
			if (list)
				list.Insert(st);
		}
	}

	protected void AddDoor(int stop, vector pos, float yaw, bool used)
	{
		DFB_TramDoor door = DFB_TramDoor.Cast(m_Inst.Place("DFB_TramDoor", pos, yaw));
		if (!door)
			return;
		door.m_Owner = m_Inst;
		m_Parts.Insert(door);
		if (!used)
			return;
		m_CarDoors.Insert(door);
		// in front of the mine and the labs the gate counts, it is always there
		if (!IsNorth(stop))
		{
			door.m_PortalIdx = PortalOf(stop);
			m_Inst.m_Doors.Set(door.m_PortalIdx, door);
		}
	}

	protected void Unpark()
	{
		m_L.m_Areas.Get(AreaOf(m_Stop)).m_Off = true;
		if (!IsNorth(m_Stop))
			m_Inst.m_Doors.Remove(PortalOf(m_Stop));
		foreach (Object part : m_Parts)
		{
			DFB_Station st = DFB_Station.Cast(part);
			if (st)
				m_Inst.m_Stations.RemoveItem(st);
			DFB_Lamp lamp = DFB_Lamp.Cast(part);
			if (lamp)
				m_Inst.m_Lamps.RemoveItem(lamp);
			if (part)
				g_Game.ObjectDelete(part);
		}
		m_Parts.Clear();
		m_CarDoors.Clear();
	}

	protected void OpenDoors()
	{
		foreach (DFB_Door door : m_CarDoors)
			door.ForceOpen();
		DFB_Door gate = Gate();
		if (gate)
			gate.ForceOpen();
	}

	protected void ShutDoors()
	{
		foreach (DFB_Door door : m_CarDoors)
			door.SetSealed(true);
		DFB_Door gate = Gate();
		if (gate)
			gate.SetSealed(true);
	}

	protected DFB_Door Gate()
	{
		if (!IsNorth(m_Stop))
			return null;
		return m_Inst.DoorOf(PortalOf(m_Stop));
	}

	// ------------------------------------------------------------------ the ride
	//! one of the buttons in the car, or a call post
	void Press(DFB_Station st, PlayerBase player)
	{
		bool call = st.GetIndex() >= DFB_Rail.CALL;
		int to = st.GetIndex() % DFB_Rail.CALL;
		if (IsMoving())
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			if (m_To == to)
				DFB_Util.Tell(player, "The tram is on its way here.");
			else
				DFB_Util.Tell(player, "The tram is on its way to " + DFB_Rail.Name(m_To) + ". Call it again when it has stopped.");
			return;
		}
		if (to == m_Stop)
		{
			st.PlaySfx(DFB_Sfx.BUZZ);
			if (call)
				DFB_Util.Tell(player, "The tram is standing here.");
			else
				DFB_Util.Tell(player, "This is " + DFB_Rail.Name(to) + ".");
			return;
		}
		Go(to);
		if (call)
			DFB_Util.Tell(player, "The tram comes from " + DFB_Rail.Name(m_Stop) + ". Stay off the track.");
	}

	void Go(int to)
	{
		if (IsMoving() || to == m_Stop)
			return;
		m_To = to;
		m_Time = 0;
		m_Boarded = false;
		m_Gone = false;
		m_Parked = false;
		m_Left = false;
		m_FromX = DFB_Rail.StopX(m_L, m_Stop);
		m_ToX = DFB_Rail.StopX(m_L, m_To);
		m_Total = DFB_Rail.Seconds(Math.AbsFloat(m_ToX - m_FromX));
		Bell();
		ShutDoors();
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (DFB_Config.Get().tramPicture == 0)
				break;
			DFB_Cue.Send(p, DFB_Cue.LINE, m_Inst.m_Origin);
			DFB_Cue.Send(p, DFB_Cue.TRAM, Vector(m_Stop, m_To, m_Total));
		}
		m_Core.Refresh();
	}

	protected void Bell()
	{
		foreach (Object part : m_Parts)
		{
			DFB_Station st = DFB_Station.Cast(part);
			if (st)
			{
				st.PlaySfx(DFB_Sfx.BELL);
				return;
			}
		}
	}

	void Tick(float dt)
	{
		if (!IsMoving())
		{
			m_Check -= dt;
			if (m_Check > 0)
				return;
			// somebody woke up in the car of a ride that is long over
			m_Check = 2;
			ChangeOver(m_L.AreaIndex("car0"), AreaOf(m_Stop));
			return;
		}
		m_Time += dt;
		if (!m_Boarded && m_Time >= DFB_Rail.SHUT)
		{
			m_Boarded = true;
			ChangeOver(AreaOf(m_Stop), m_L.AreaIndex("car0"));
		}
		if (!m_Gone && m_Time >= DFB_Rail.GONE)
		{
			m_Gone = true;
			// slipped in while the doors closed
			ChangeOver(AreaOf(m_Stop), m_L.AreaIndex("car0"));
			Unpark();
		}
		float ride = m_Time - DFB_Rail.GO;
		if (ride > 0 && ride < m_Total)
			RunOver(ride, dt);
		if (!m_Parked && ride >= m_Total + 0.1)
		{
			m_Parked = true;
			// nobody ends up inside its walls
			m_Hit.Clear();
			RunOver(m_Total, 0);
			Park(m_To);
		}
		if (!m_Left && ride >= m_Total + DFB_Rail.BACK)
		{
			m_Left = true;
			ChangeOver(m_L.AreaIndex("car0"), AreaOf(m_Stop));
		}
		if (ride >= m_Total + DFB_Rail.OPEN)
			Arrive();
	}

	//! the passengers stand still in car0 during a ride: where they would be if the car had really moved
	vector TruePlace(vector l)
	{
		if (!IsMoving() || m_L.AreaAt(l) != m_L.AreaIndex("car0"))
			return l;
		float done = DFB_Rail.Along(Math.AbsFloat(m_ToX - m_FromX), m_Total, m_Time - DFB_Rail.GO);
		float x = m_FromX + done;
		if (m_ToX < m_FromX)
			x = m_FromX - done;
		l[0] = l[0] - DFB_Rail.CAR_X + x;
		l[1] = l[1] - DFB_Rail.CAR_Y;
		return l;
	}

	protected void Arrive()
	{
		m_To = -1;
		m_Hit.Clear();
		OpenDoors();
		m_Core.Refresh();
		// the bell carries down the platform
		Bell();
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (p && p.IsAlive() && m_Inst.AreaAt(p.GetPosition()) == AreaOf(m_Stop))
			{
				m_Core.m_Director.Noise(p, 30);
				return;
			}
		}
	}

	//! no ride any more, right now: the quest starts over, or a film scene is set up
	void Reset(int stop = -1)
	{
		if (IsMoving())
		{
			foreach (PlayerBase p : m_Core.m_All)
				DFB_Cue.Send(p, DFB_Cue.TRAM, Vector(-1, -1, 0));
			if (!m_Gone)
				Unpark();
			if (!m_Parked)
				Park(m_To);
			ChangeOver(m_L.AreaIndex("car0"), AreaOf(m_Stop));
			m_To = -1;
			m_Hit.Clear();
		}
		if (stop >= 0 && stop != m_Stop)
		{
			ShutDoors();
			Unpark();
			Park(stop);
		}
		OpenDoors();
		m_Core.Refresh();
	}

	//! everything that is alive, dead or lying about in one car goes to the same spot of another
	protected void ChangeOver(int from, int to)
	{
		DFB_AreaDef a = m_L.m_Areas.Get(from);
		DFB_AreaDef b = m_L.m_Areas.Get(to);
		vector shift = b.Center() - a.Center();
		shift[1] = b.m_Y0 - a.m_Y0 + 0.03;

		array<EntityAI> who = new array<EntityAI>;
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (p && m_Inst.AreaAt(p.GetPosition()) == from)
				who.Insert(p);
		}
		foreach (DFB_Brain brain : m_Core.m_Director.m_Brains)
		{
			if (brain && brain.m_Z && m_Inst.AreaAt(brain.m_Z.GetPosition()) == from)
				who.Insert(brain.m_Z);
		}
		vector mid = m_Inst.ToWorld(a.Center());
		mid[1] = m_Inst.m_Origin[1] + a.m_Y0 + 1;
		array<Object> things = new array<Object>;
		array<CargoBase> cargo = new array<CargoBase>;
		g_Game.GetObjectsAtPosition3D(mid, 6.5, things, cargo);
		foreach (Object thing : things)
		{
			EntityAI e = EntityAI.Cast(thing);
			if (!e || e.GetHierarchyParent() || who.Find(e) >= 0 || m_Inst.AreaAt(e.GetPosition()) != from)
				continue;
			if (ItemBase.Cast(e) || ((PlayerBase.Cast(e) || ZombieBase.Cast(e)) && !e.IsAlive()))
				who.Insert(e);
		}

		foreach (EntityAI one : who)
		{
			vector pos = one.GetPosition() + shift;
			PlayerBase rider = PlayerBase.Cast(one);
			if (rider)
				DFB_Util.Teleport(rider, pos);
			else
				one.SetPosition(pos);
		}
	}

	//! nobody stands on the track and lives
	protected void RunOver(float ride, float dt)
	{
		float metres = Math.AbsFloat(m_ToX - m_FromX);
		float done = DFB_Rail.Along(metres, m_Total, ride);
		float speed = (DFB_Rail.Along(metres, m_Total, ride + 0.1) - done) * 10;
		float x = m_FromX + done;
		if (m_ToX < m_FromX)
			x = m_FromX - done;

		array<EntityAI> hit = new array<EntityAI>;
		foreach (PlayerBase p : m_Core.m_All)
		{
			if (p && p.IsAlive() && !p.DfbSpared() && InTheWay(p, x, speed * dt))
				hit.Insert(p);
		}
		foreach (DFB_Brain brain : m_Core.m_Director.m_Brains)
		{
			if (brain && brain.m_Z && brain.m_Z.IsAlive() && InTheWay(brain.m_Z, x, speed * dt))
				hit.Insert(brain.m_Z);
		}
		float now = g_Game.GetTickTime();
		foreach (EntityAI e : hit)
		{
			float last;
			if (m_Hit.Find(e, last) && now - last < 2)
				continue;
			m_Hit.Set(e, now);
			ZombieBase z = ZombieBase.Cast(e);
			PlayerBase body = PlayerBase.Cast(e);
			if (z && !DFB_Giant.Cast(z))
			{
				z.SetHealth("", "", 0);
				continue;
			}
			// thrown clear, to the side where there is room
			vector side = m_Inst.ToLocal(e.GetPosition());
			side[2] = 84.2;
			for (int lonely = 1; lonely <= 3; lonely += 2)
			{
				if (Math.AbsFloat(side[0] - DFB_Rail.StopX(m_L, lonely)) < 9)
					side[2] = 78.7;
			}
			side[1] = m_L.m_Areas.Get(m_L.AreaIndex("s1")).m_Y0 + 0.1;
			if (z)
			{
				z.SetPosition(m_Inst.ToWorld(side));
				z.DfbHurt(600, null);
				continue;
			}
			DFB_Team.Hurt(body, "Shock", speed * 12);
			DFB_Team.Hurt(body, "Health", 10 + speed * 7);
			if (body.IsAlive())
				DFB_Util.Teleport(body, m_Inst.ToWorld(side));
		}
	}

	protected bool InTheWay(EntityAI e, float x, float ahead)
	{
		vector p = m_Inst.ToLocal(e.GetPosition());
		if (Math.AbsFloat(p[0] - x) > 5.6 + ahead || Math.AbsFloat(p[2] - DFB_Rail.Z) > 1.45)
			return false;
		return p[1] > -1.6 && p[1] < 2;
	}
}

//! headlights
class DFB_HeadLight extends SpotLightBase
{
	void DFB_HeadLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(34);
		SetSpotLightAngle(105);
		SetBrightnessTo(8);
		SetAmbientColor(1, 0.93, 0.78);
		SetDiffuseColor(1, 0.93, 0.78);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetFadeOutTime(0.3);
	}
}

//! one piece of a client's own picture
class DFB_TramPiece
{
	Object m_Obj;
	string m_Type;
	vector m_Home;			// where the layout has it
	vector m_Shift;			// the game moves some objects off their origin
	float m_Half;			// half its length along the track
	float m_Yaw;
	bool m_Lit;
	bool m_Away;
}

//! client: the car that drives by, or the line that rushes past
class DFB_TramShow
{
	static const float SIGHT = 60;

	protected static ref DFB_TramShow s_Show;
	protected static ref DFB_Layout s_Layout;
	protected static vector s_Origin;

	protected ref array<ref DFB_TramPiece> m_Car = new array<ref DFB_TramPiece>;
	protected ref array<ref DFB_TramPiece> m_Line = new array<ref DFB_TramPiece>;
	protected ref array<ref DFB_TramPiece> m_LineLamps = new array<ref DFB_TramPiece>;
	protected ref array<ScriptedLightBase> m_LineLights = new array<ScriptedLightBase>;
	protected ScriptedLightBase m_Head;
	protected ScriptedLightBase m_Lamp;
	protected EffectSound m_Rumble;
	protected float m_FromX;
	protected float m_ToX;
	protected float m_Total;
	protected float m_Time;
	protected float m_Shake;
	protected bool m_Braked;
	protected bool m_Riding;
	protected bool m_WithLine;
	protected bool m_Done;

	static void Line(vector origin)
	{
		s_Origin = origin;
		if (!s_Layout)
			s_Layout = DFB_LayoutData.Main();
	}

	static void Begin(PlayerBase player, vector ride)
	{
		if (s_Show)
			s_Show.Clear();
		s_Show = null;
		if (ride[0] < 0 || !s_Layout || !player)
			return;
		s_Show = new DFB_TramShow();
		s_Show.Start(player, Math.Round(ride[0]), Math.Round(ride[1]), ride[2]);
	}

	protected void Start(PlayerBase player, int from, int to, float total)
	{
		m_FromX = DFB_Rail.StopX(s_Layout, from);
		m_ToX = DFB_Rail.StopX(s_Layout, to);
		m_Total = total;
		vector car = Vector(0, 0, DFB_Rail.Z);
		Piece(m_Car, "DFB_Area_car0", car, 5.5, 0, false);
		Piece(m_Car, "DFB_TramDoor", car - Vector(0, 0, 1.3), 5.5, 0, false);
		Piece(m_Car, "DFB_TramDoor", car + Vector(0, 0, 1.3), 5.5, 180, false);
		Piece(m_Car, "DFB_Lamp", car + Vector(0, 2.68, 0), 5.5, 0, true);
		foreach (DFB_TramPiece p : m_Car)
			Create(p);
		// whoever is in the car now will need the view from its windows
		vector me = player.GetPosition() - s_Origin;
		if (Math.AbsFloat(me[0] - m_FromX) < 6.5 && Math.AbsFloat(me[2] - DFB_Rail.Z) < 2 && Math.AbsFloat(me[1]) < 3)
			WantLine();
		Frame(0);
		g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(this.Frame);
	}

	protected DFB_TramPiece Piece(array<ref DFB_TramPiece> list, string type, vector home, float half, float yaw, bool lit)
	{
		DFB_TramPiece p = new DFB_TramPiece();
		p.m_Type = type;
		p.m_Home = home;
		p.m_Half = half;
		p.m_Yaw = yaw;
		p.m_Lit = lit;
		list.Insert(p);
		return p;
	}

	protected void WantLine()
	{
		if (m_WithLine)
			return;
		m_WithLine = true;
		foreach (DFB_PortalDef gate : s_Layout.m_Portals)
		{
			if (gate.m_Kind == DFB_PortalKind.TRAM && s_Layout.m_Areas.Get(gate.m_A).m_Tier == 0)
				Piece(m_Line, "DFB_TramDoor", gate.m_Pos, 1, 180, false);
		}
		for (int i = 0; i < s_Layout.m_Areas.Count(); i++)
		{
			DFB_AreaDef a = s_Layout.m_Areas.Get(i);
			// the track and its platforms, nothing else can be seen from the car
			if (a.IsCar() || a.m_Z1 < 79 || a.m_Z0 > 84 || a.m_Z1 > 87)
				continue;
			float half = (a.m_X1 - a.m_X0) * 0.5;
			Piece(m_Line, "DFB_Area_" + a.m_Name, a.Center(), half, 0, false);
			for (int s = 0; s < a.m_Sets; s++)
				Piece(m_Line, "DFB_Set_" + a.m_Name + "_" + s.ToString(), a.Center(), half, 0, false);
			foreach (DFB_LampDef l : s_Layout.m_Lamps)
			{
				if (l.m_Area == i && a.m_Room == DFB_Room.TRAM)
					Piece(m_LineLamps, "DFB_Lamp", l.m_Pos, 1, 0, true);
			}
		}
	}

	protected void Create(DFB_TramPiece p)
	{
		vector at = s_Origin + "0 -60 0" + p.m_Home;
		p.m_Obj = g_Game.CreateObjectEx(p.m_Type, at, ECE_LOCAL);
		p.m_Away = true;
		if (!p.m_Obj)
			return;
		p.m_Obj.SetPosition(at);
		p.m_Obj.SetOrientation(Vector(p.m_Yaw, 0, 0));
		p.m_Shift = at - p.m_Obj.ModelToWorld(vector.Zero);
		// a picture only: nobody walks into it
		EntityAI lamp = EntityAI.Cast(p.m_Obj);
		Physics phx = null;
		if (lamp)
			phx = lamp.GetPhysics();
		// the way the game does it with parts of a base. Destroying the body of something that goes on moving may crash
		if (phx)
		{
			for (int i = 0; i < phx.GetNumGeoms(); i++)
				phx.SetGeomInteractionLayer(i, PhxInteractionLayers.NOCOLLISION);
		}
		if (p.m_Lit && lamp)
			lamp.SetObjectMaterial(0, "DFB\\data\\dfb_lamp_on.rvmat");
	}

	protected void Show(DFB_TramPiece p, vector offset)
	{
		if (!p.m_Obj)
			return;
		p.m_Obj.SetPosition(s_Origin + p.m_Home + offset + p.m_Shift);
		p.m_Obj.Update();
	}

	//! one new object a frame, the nearest first, so that the picture never stops
	protected void Load(float x)
	{
		DFB_TramPiece next = null;
		float best = 100000;
		foreach (DFB_TramPiece p : m_Line)
		{
			float d = Math.AbsFloat(p.m_Home[0] - x) - p.m_Half;
			if (!p.m_Obj && d < best)
			{
				best = d;
				next = p;
			}
		}
		foreach (DFB_TramPiece q : m_LineLamps)
		{
			float e = Math.AbsFloat(q.m_Home[0] - x) + 5;
			if (!q.m_Obj && e < best)
			{
				best = e;
				next = q;
			}
		}
		if (next)
			Create(next);
	}

	protected void Frame(float dt)
	{
		if (m_Done)
			return;
		PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
		m_Time += dt;
		float ride = m_Time - DFB_Rail.GO;
		if (!player || ride > m_Total + 3.5)
		{
			// not from in here: it would take itself apart while it is still running
			m_Done = true;
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Call(DFB_TramShow.Finish);
			return;
		}
		float metres = Math.AbsFloat(m_ToX - m_FromX);
		float way = 1;
		if (m_ToX < m_FromX)
			way = -1;
		float x = m_FromX + way * DFB_Rail.Along(metres, m_Total, ride);
		vector me = player.GetPosition() - s_Origin;
		bool riding = Math.AbsFloat(me[0] - DFB_Rail.CAR_X) < 6.5 && Math.AbsFloat(me[2] - DFB_Rail.Z) < 2 && Math.AbsFloat(me[1] - DFB_Rail.CAR_Y) < 3.5;
		if (riding != m_Riding)
		{
			m_Riding = riding;
			StopRumble();
		}
		if (riding)
			WantLine();

		// the car outside. After the stop the real one stands there
		vector place = Vector(x, 0, 0);
		foreach (DFB_TramPiece c : m_Car)
		{
			if (ride > m_Total + 0.9)
				Show(c, Vector(x, -60, 0));
			else
				Show(c, place);
		}
		if (m_WithLine)
		{
			Load(x);
			MoveLine(x, riding);
		}
		Lights(x, way, riding, ride);
		if (ride > 0 && ride < m_Total)
			Sounds(player, riding, ride, dt);
		else if (ride >= m_Total)
			StopRumble();
	}

	//! everything the length of the line is behind or ahead of the car, but seen from a car that stands still
	protected void MoveLine(float x, bool riding)
	{
		vector offset = Vector(DFB_Rail.CAR_X - x, DFB_Rail.CAR_Y, 0);
		foreach (DFB_TramPiece p : m_Line)
			Pull(p, x, offset, riding);
		int lit = 0;
		foreach (DFB_TramPiece q : m_LineLamps)
		{
			Pull(q, x, offset, riding);
			if (!q.m_Obj || q.m_Away || Math.AbsFloat(q.m_Home[0] - x) > 34)
				continue;
			if (lit >= m_LineLights.Count())
				m_LineLights.Insert(ScriptedLightBase.CreateLight(DFB_LampLight, q.m_Obj.GetPosition() + "0 -0.45 0"));
			else if (m_LineLights.Get(lit))
				m_LineLights.Get(lit).SetPosition(q.m_Obj.GetPosition() + "0 -0.45 0");
			lit++;
		}
		for (int i = m_LineLights.Count() - 1; i >= lit; i--)
		{
			if (m_LineLights.Get(i))
				m_LineLights.Get(i).Destroy();
			m_LineLights.Remove(i);
		}
	}

	protected void Pull(DFB_TramPiece p, float x, vector offset, bool riding)
	{
		if (!p.m_Obj)
			return;
		bool near = riding && Math.AbsFloat(p.m_Home[0] - x) - p.m_Half < SIGHT;
		if (near)
			Show(p, offset);
		else if (!p.m_Away)
			Show(p, "0 -60 0");
		p.m_Away = !near;
	}

	protected void Lights(float x, float way, bool riding, float ride)
	{
		vector at = s_Origin + Vector(x, 0.3, DFB_Rail.Z);
		if (riding)
			at = s_Origin + Vector(DFB_Rail.CAR_X, DFB_Rail.CAR_Y + 0.3, DFB_Rail.Z);
		if (ride > m_Total + 0.9)
		{
			PutOut();
			return;
		}
		if (!m_Head)
		{
			m_Head = ScriptedLightBase.CreateLight(DFB_HeadLight, at);
			m_Head.SetOrientation(Vector(90 * way, 0, 0));
		}
		m_Head.SetPosition(at + Vector(way * 5.8, 0, 0));
		// the solid car has a lamp of its own as long as it is there
		if (riding || ride < DFB_Rail.GONE - DFB_Rail.GO)
		{
			if (m_Lamp)
				m_Lamp.Destroy();
			m_Lamp = null;
			return;
		}
		if (!m_Lamp)
			m_Lamp = ScriptedLightBase.CreateLight(DFB_LampLight, at + "0 1.9 0");
		m_Lamp.SetPosition(at + "0 1.9 0");
	}

	protected void PutOut()
	{
		if (m_Head)
			m_Head.Destroy();
		if (m_Lamp)
			m_Lamp.Destroy();
		m_Head = null;
		m_Lamp = null;
	}

	protected void Sounds(PlayerBase player, bool riding, float ride, float dt)
	{
		Object from = player;
		if (!riding && m_Car.Count() > 0)
			from = m_Car.Get(0).m_Obj;
		if (!from)
			return;
		if (!m_Rumble)
			m_Rumble = SEffectManager.PlaySoundOnObject("DFB_Tram_SoundSet", from, 1.5, 1.5, true);
		if (m_Rumble)
			m_Rumble.SetAutodestroy(true);
		if (!m_Braked && ride > m_Total - DFB_Rail.RAMP - 1)
		{
			m_Braked = true;
			EffectSound brakes = SEffectManager.PlaySoundOnObject("DFB_Brakes_SoundSet", from);
			if (brakes)
				brakes.SetAutodestroy(true);
		}
		if (!riding || !player.GetCurrentCamera())
			return;
		m_Shake -= dt;
		if (m_Shake > 0)
			return;
		m_Shake = 0.9;
		player.GetCurrentCamera().SpawnCameraShake(0.12, 1.5, 4, 0.8);
	}

	protected void StopRumble()
	{
		if (m_Rumble)
			m_Rumble.SoundStop();
		m_Rumble = null;
	}

	protected void Remove(array<ref DFB_TramPiece> list)
	{
		foreach (DFB_TramPiece p : list)
		{
			if (p.m_Obj)
				g_Game.ObjectDelete(p.m_Obj);
			p.m_Obj = null;
		}
		list.Clear();
	}

	static void Finish()
	{
		if (s_Show && s_Show.m_Done)
			Stop();
	}

	void Clear()
	{
		if (!g_Game)
			return;
		g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(this.Frame);
		StopRumble();
		PutOut();
		foreach (ScriptedLightBase light : m_LineLights)
		{
			if (light)
				light.Destroy();
		}
		m_LineLights.Clear();
		Remove(m_Car);
		Remove(m_Line);
		Remove(m_LineLamps);
	}

	//! logged out on the way
	static void Stop()
	{
		if (s_Show)
			s_Show.Clear();
		s_Show = null;
	}
}
