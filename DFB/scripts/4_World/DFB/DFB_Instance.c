class DFB_Util
{
	static const int FLAGS_STATIC = ECE_SETUP | ECE_UPDATEPATHGRAPH | ECE_CREATEPHYSICS | ECE_NOLIFETIME;
	static const int FLAGS_ITEM = ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_CREATEPHYSICS;

	//! new item into the inventory, or at the feet when it does not fit
	static void GiveOrDrop(PlayerBase player, string type)
	{
		if (!player)
			return;
		EntityAI item;
		if (player.IsAlive())
			item = player.GetInventory().CreateInInventory(type);
		if (!item)
			g_Game.CreateObjectEx(type, player.GetPosition() + "0 0.1 0", FLAGS_ITEM);
	}

	static ItemBase SpawnItem(string type, vector pos, bool loot = false)
	{
		int flags = FLAGS_ITEM;
		if (loot)
			flags |= ECE_DYNAMIC_PERSISTENCY;
		return ItemBase.Cast(g_Game.CreateObjectEx(type, pos, flags));
	}

	static void Tell(PlayerBase player, string text)
	{
		if (player && player.GetIdentity())
			NotificationSystem.SendNotificationToPlayerIdentityExtended(player.GetIdentity(), 6, "DRAUGFJELL", text, "set:ccgui_enforce image:Icon40Move");
	}

	static void Teleport(PlayerBase player, vector pos)
	{
		player.SetPosition(pos);
		player.SetSynchDirty();
	}

	static EntityAI Wear(PlayerBase player, string type)
	{
		return player.GetInventory().CreateAttachment(type);
	}

	static string Uid(PlayerBase player)
	{
		if (player && player.GetIdentity())
			return player.GetIdentity().GetId();
		return "";
	}
}

// One built copy of a layout in the world: rooms, doors, lamps, machines.
class DFB_Instance
{
	ref DFB_Layout m_Layout;
	vector m_Origin;
	ref array<Object> m_Shell = new array<Object>;
	ref map<int, DFB_Door> m_Doors = new map<int, DFB_Door>;
	ref array<DFB_Station> m_Stations = new array<DFB_Station>;
	ref array<DFB_Lamp> m_Lamps = new array<DFB_Lamp>;
	ref DFB_Nav m_Nav;		// null for the intro copies, their rooms are empty

	void DFB_Instance(DFB_Layout layout, vector origin)
	{
		m_Layout = layout;
		m_Origin = origin;
		m_Layout.BuildRoutes();
	}

	vector ToWorld(vector l)
	{
		return l + m_Origin;
	}

	vector ToLocal(vector w)
	{
		return w - m_Origin;
	}

	int AreaAt(vector world)
	{
		return m_Layout.AreaAt(ToLocal(world));
	}

	DFB_AreaDef Area(int i)
	{
		return m_Layout.m_Areas.Get(i);
	}

	Object Place(string type, vector localPos, float yaw)
	{
		vector pos = ToWorld(localPos);
		Object obj = g_Game.CreateObjectEx(type, pos, DFB_Util.FLAGS_STATIC, RF_IGNORE);
		if (!obj)
		{
			ErrorEx("[DFB] could not create " + type);
			return null;
		}
		obj.SetPosition(pos);
		obj.SetOrientation(Vector(yaw, 0, 0));
		// some object types are shifted by their bounding centre: put the model origin where the layout wants it
		vector shift = pos - obj.ModelToWorld(vector.Zero);
		if (shift.Length() > 0.005)
			obj.SetPosition(obj.GetPosition() + shift);
		obj.Update();
		return obj;
	}

	void Build()
	{
		int i;
		foreach (DFB_AreaDef area : m_Layout.m_Areas)
		{
			m_Shell.Insert(Place("DFB_Area_" + area.m_Name, area.Center(), 0));
			for (int part = 0; part < area.m_Sets; part++)
				m_Shell.Insert(Place("DFB_Set_" + area.m_Name + "_" + part.ToString(), area.Center(), 0));
		}

		for (i = 0; i < m_Layout.m_Portals.Count(); i++)
		{
			DFB_PortalDef portal = m_Layout.m_Portals.Get(i);
			if (portal.m_Kind == DFB_PortalKind.OPEN)
				continue;
			string doorType = "DFB_Door";
			if (portal.m_Kind == DFB_PortalKind.TRAM)
				doorType = "DFB_TramDoor";
			DFB_Door door = DFB_Door.Cast(Place(doorType, portal.m_Pos, portal.m_Yaw));
			if (!door)
				continue;
			door.m_Owner = this;
			door.m_PortalIdx = i;
			door.Restore();
			m_Doors.Insert(i, door);
		}

		foreach (DFB_LampDef lamp : m_Layout.m_Lamps)
		{
			string lampType = "DFB_Lamp";
			if (lamp.m_Beacon)
				lampType = "DFB_Beacon";
			DFB_Lamp lampObj = DFB_Lamp.Cast(Place(lampType, lamp.m_Pos, 0));
			if (!lampObj)
				continue;
			lampObj.m_AreaIdx = lamp.m_Area;
			m_Lamps.Insert(lampObj);
		}

		foreach (DFB_StationDef def : m_Layout.m_Stations)
		{
			// the ruptures only exist after the crash
			if (def.m_Kind != DFB_StationKind.BREACH)
				PlaceStation(def);
		}
	}

	DFB_Station PlaceStation(DFB_StationDef def)
	{
		DFB_Station st = DFB_Station.Cast(Place(def.m_Type, def.m_Pos, def.m_Yaw));
		if (!st)
			return null;
		st.m_Owner = this;
		st.m_AreaIdx = def.m_Area;
		st.SetIndex(def.m_Index);
		m_Stations.Insert(st);
		return st;
	}

	DFB_Door DoorOf(int portal)
	{
		DFB_Door d;
		m_Doors.Find(portal, d);
		return d;
	}

	DFB_Station Station(int kind, int index)
	{
		foreach (DFB_Station s : m_Stations)
		{
			if (s && s.Kind() == kind && s.GetIndex() == index)
				return s;
		}
		return null;
	}

	//! a spot in the area where something can stand
	vector FreePoint(int area, float margin)
	{
		vector p;
		for (int i = 0; i < 12; i++)
		{
			p = Area(area).RandomPoint(margin);
			if (!m_Nav || m_Nav.Free(p))
				return p;
		}
		return p;
	}

	bool IsRoomOf(int area, int room)
	{
		return area >= 0 && Area(area).m_Room == room;
	}

	//! Next point to walk to for getting from local position `from` to `goal`.
	//! `lane` spreads a crowd over the width of a doorway. `blocker` is set when a closed door is in the way.
	vector Waypoint(vector from, int fromArea, vector goal, int goalArea, float lane, out DFB_Door blocker)
	{
		blocker = null;
		if (fromArea == goalArea || fromArea < 0 || goalArea < 0)
			return goal;
		int portalIdx = m_Layout.NextPortal(fromArea, goalArea);
		if (portalIdx < 0)
			return goal;

		DFB_PortalDef p = m_Layout.m_Portals.Get(portalIdx);
		vector centre = Area(fromArea).Center();
		int axis = 2;
		int side = 0;
		if (p.AlongX())
		{
			axis = 0;
			side = 2;
		}

		float travel = 1;
		if (centre[axis] > p.m_Pos[axis])
			travel = -1;
		float along = Math.AbsFloat(from[axis] - p.m_Pos[axis]);
		float lateral = from[side] - p.m_Pos[side];
		float half = p.m_Width * 0.5 - 0.35;

		if (along < 2.6 && Math.AbsFloat(lateral) < 1.8)
		{
			DFB_Door door = DoorOf(portalIdx);
			if (door && !door.IsPassable())
				blocker = door;
		}

		vector wp = p.m_Pos;
		if (along < 1.4 && Math.AbsFloat(lateral) <= half)
		{
			wp[axis] = p.m_Pos[axis] + travel * 1.5;
			wp[side] = from[side];
		}
		else
		{
			wp[axis] = p.m_Pos[axis] - travel * 0.9;
			wp[side] = p.m_Pos[side] + lane * half * 0.9;
		}
		return wp;
	}
}
