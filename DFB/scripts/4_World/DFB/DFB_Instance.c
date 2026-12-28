class DFB_Util
{
	static const int FLAGS_STATIC = ECE_SETUP | ECE_UPDATEPATHGRAPH | ECE_CREATEPHYSICS | ECE_NOLIFETIME;
	static const int FLAGS_ITEM = ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_CREATEPHYSICS;

	static string s_InTheWay;	// what Blocked found last

	//! is a part of the bunker between the chests of these two?
	static bool Blocked(EntityAI from, EntityAI to)
	{
		return LineBlocked(from.GetPosition() + "0 1.2 0", to.GetPosition() + "0 1.2 0", from);
	}

	static bool LineBlocked(vector a, vector b, Object from)
	{
		vector hitPos;
		vector hitDir;
		int part;
		s_InTheWay = "";
		set<Object> hits = new set<Object>;
		if (!DayZPhysics.RaycastRV(a, b, hitPos, hitDir, part, hits, null, from, false, false, ObjIntersectGeom, 0, CollisionFlags.ALLOBJECTS))
			return false;
		for (int i = 0; i < hits.Count(); i++)
		{
			Object thing = hits.Get(i);
			if (!thing || thing == from || thing.IsMan() || thing.IsDayZCreature() || ItemBase.Cast(thing))
				continue;
			string kind = thing.GetType();
			kind.ToLower();
			if (kind.IndexOf("dfb_") == 0)
			{
				s_InTheWay = kind;
				return true;
			}
		}
		return false;
	}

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

	//! how many rounds an opened box puts into this magazine: up to a quarter of what it holds, the rest is work by hand
	protected static int QuickFill(Magazine mag)
	{
		return Math.Ceil(mag.GetAmmoMax() * Math.Clamp(DFB_Config.Get().boxFillsMagazineTo, 0, 1));
	}

	//! server: one box gives one carried magazine a quick start, the emptiest. The magazine inside a gun is left alone
	static void StartMagazine(PlayerBase player, Magazine pile)
	{
		if (!player || !pile || !player.IsAlive())
			return;
		if (pile.GetHierarchyRootPlayer() != player)
		{
			Print("[DFB] magazine: the opened ammo is not on the player");
			return;
		}
		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		Magazine best = null;
		int most = 0;
		bool inGun = false;
		bool loose = false;
		foreach (EntityAI item : items)
		{
			Magazine mag = Magazine.Cast(item);
			if (!mag || mag == pile || mag.IsAmmoPile() || mag.IsRuined() || !mag.IsCompatiableAmmo(pile))
				continue;
			if (Weapon_Base.Cast(mag.GetHierarchyParent()))
			{
				inGun = true;
				continue;
			}
			loose = true;
			int room = QuickFill(mag) - mag.GetAmmoCount();
			if (room > most)
			{
				most = room;
				best = mag;
			}
		}
		if (!best)
		{
			if (loose)
				Tell(player, "Your loose magazines already hold a quarter or more.");
			else if (inGun)
				Tell(player, "The magazine is in the gun. Take it out before you open a box, and the first rounds go straight in.");
			return;
		}
		int before = best.GetAmmoCount();
		// one round always stays, an empty pile would be a thing of its own
		int left = Math.Min(most, pile.GetAmmoCount() - 1);
		for (int i = 0; i < left; i++)
		{
			float dmg;
			string round;
			if (!pile.ServerAcquireCartridge(dmg, round))
				break;
			if (!best.ServerStoreCartridgeEx(dmg, round))
			{
				pile.ServerStoreCartridge(dmg, round);
				break;
			}
		}
		int went = best.GetAmmoCount() - before;
		if (went <= 0 && left > 0)
		{
			// round by round did not take: set both counts, the way the game fills a new one
			best.ServerSetAmmoCount(before + left);
			pile.ServerSetAmmoCount(Math.Max(pile.GetAmmoCount() - left, 1));
			went = best.GetAmmoCount() - before;
		}
		best.SetSynchDirty();
		pile.SetSynchDirty();
		Print("[DFB] magazine: " + went.ToString() + " of " + left.ToString() + " into " + best.GetType());
		if (went > 0)
			Tell(player, went.ToString() + " rounds went straight into a magazine.");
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
			NotificationSystem.SendNotificationToPlayerIdentityExtended(player.GetIdentity(), Math.Clamp(text.Length() / 14, 6, 16), "DRAUGFJELL", text, "set:ccgui_enforce image:Icon40Move");
	}

	static void LightOn(EntityAI lamp)
	{
		if (lamp && lamp.GetCompEM() && lamp.GetCompEM().CanSwitchOn())
			lamp.GetCompEM().SwitchOn();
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
	ref array<float> m_PeaceUntil = new array<float>;	// per area, server time
	ref DFB_Nav m_Nav;		// null for the intro copies, their rooms are empty

	void DFB_Instance(DFB_Layout layout, vector origin)
	{
		m_Layout = layout;
		m_Origin = origin;
		m_Layout.BuildRoutes();
		for (int i = 0; i < m_Layout.m_Areas.Count(); i++)
			m_PeaceUntil.Insert(0);
	}

	//! cleared by players not long ago: nothing appears or strolls in here
	bool IsPeaceful(int area)
	{
		return area >= 0 && m_PeaceUntil.Get(area) > g_Game.GetTickTime();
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
			if (area.IsCar())
			{
				// the parked one comes and goes
				if (area.m_Name == "car0")
					m_Shell.Insert(Place("DFB_Area_car0", area.Center() + Vector(0, area.m_Y0, 0), 0));
				continue;
			}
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
			{
				// a gate in the wall of the mine and the labs. Everywhere else the tram brings its own doors: DFB_Tram.c
				if (Area(portal.m_A).m_Tier != 0)
					continue;
				doorType = "DFB_TramDoor";
			}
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

	protected bool IsOpenPortal(int idx)
	{
		if (Area(m_Layout.m_Portals.Get(idx).m_B).m_Off)
			return false;
		DFB_Door door = DoorOf(idx);
		return !door || door.IsPassable();
	}

	//! Nearest spot an infected may be, for one that belongs to `area`: walls hold, openings and open doors let through.
	//! `area` becomes the next room once it has passed the opening.
	vector KeepInside(vector p, inout int area)
	{
		if (area < 0 || Area(area).IsCar() || !Area(area).Contains(p, 3))
		{
			// inside the tram, or moved by something else than its own feet
			area = m_Layout.AreaAt(p);
			return p;
		}
		DFB_AreaDef a = Area(area);
		vector centre = a.Center();
		// 20 cm of wall and half a body
		float mx = Math.Min(0.5, (a.m_X1 - a.m_X0) * 0.5 - 0.1);
		float mz = Math.Min(0.5, (a.m_Z1 - a.m_Z0) * 0.5 - 0.1);
		if (p[0] >= a.m_X0 + mx && p[0] <= a.m_X1 - mx && p[2] >= a.m_Z0 + mz && p[2] <= a.m_Z1 - mz)
			return p;

		foreach (int idx : a.m_Portals)
		{
			DFB_PortalDef d = m_Layout.m_Portals.Get(idx);
			int axis = 2;
			int side = 0;
			if (d.AlongX())
			{
				axis = 0;
				side = 2;
			}
			float half = d.m_Width * 0.5;
			if (Math.AbsFloat(p[side] - d.m_Pos[side]) > half)
				continue;
			int other = d.Other(area);
			float past = p[axis] - d.m_Pos[axis];
			if (centre[axis] > d.m_Pos[axis])
				past = -past;
			if (past < -0.75 || (past > 0.75 && !Area(other).Contains(p, 0)) || !IsOpenPortal(idx))
				continue;
			p[side] = Math.Clamp(p[side], d.m_Pos[side] - half + 0.25, d.m_Pos[side] + half - 0.25);
			if (past > 0)
				area = other;
			return p;
		}
		p[0] = Math.Clamp(p[0], a.m_X0 + mx, a.m_X1 - mx);
		p[2] = Math.Clamp(p[2], a.m_Z0 + mz, a.m_Z1 - mz);
		return p;
	}

	//! whatever fell down the turbine pit comes back up in front of the walkway
	void OutOfPit(EntityAI e)
	{
		vector p = ToLocal(e.GetPosition());
		if (p[1] > DFB_LayoutData.PIT_Y - 0.6 || p[1] < DFB_LayoutData.PIT_Y - 9)
			return;
		if (p[0] < DFB_LayoutData.PIT_X0 || p[0] > DFB_LayoutData.PIT_X1 || p[2] < DFB_LayoutData.PIT_Z0 || p[2] > DFB_LayoutData.PIT_Z1)
			return;
		e.SetPosition(ToWorld(Vector((DFB_LayoutData.PIT_X0 + DFB_LayoutData.PIT_X1) * 0.5, DFB_LayoutData.PIT_Y + 0.1, DFB_LayoutData.PIT_Z1 + 0.8)));
	}

	//! no wall and no closed door between two spots that are close together
	bool NoWallBetween(vector from, int fromArea, vector to, int toArea)
	{
		if (fromArea < 0 || toArea < 0)
			return false;
		if (fromArea == toArea)
			return true;
		DFB_AreaDef a = Area(fromArea);
		foreach (int idx : a.m_Portals)
		{
			DFB_PortalDef d = m_Layout.m_Portals.Get(idx);
			if (d.Other(fromArea) != toArea || !IsOpenPortal(idx))
				continue;
			int axis = 2;
			int side = 0;
			if (d.AlongX())
			{
				axis = 0;
				side = 2;
			}
			float run = to[axis] - from[axis];
			float t = 0.5;
			if (Math.AbsFloat(run) > 0.01)
				t = Math.Clamp((d.m_Pos[axis] - from[axis]) / run, 0, 1);
			float cross = from[side] + (to[side] - from[side]) * t;
			if (Math.AbsFloat(cross - d.m_Pos[side]) < d.m_Width * 0.5)
				return true;
		}
		return false;
	}

	//! how many walls and closed doors a straight line goes through
	int WallsBetween(vector from, vector to)
	{
		from[1] = from[1] + 1;
		to[1] = to[1] + 1;
		int steps = Math.Ceil(vector.Distance(from, to) / 0.25);
		int walls = 0;
		vector last = from;
		int area = m_Layout.AreaAt(from);
		for (int i = 1; i <= steps; i++)
		{
			float part = i;
			part = part / steps;
			vector p = from + (to - from) * part;
			int now = m_Layout.AreaAt(p);
			if (now < 0)
				continue;
			if (now != area && !NoWallBetween(last, area, p, now))
				walls++;
			area = now;
			last = p;
		}
		return walls;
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
