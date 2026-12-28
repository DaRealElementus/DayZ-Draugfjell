// Bunker geometry as data. DFB_LayoutData.c (generated) fills these in.
// Everything here is in bunker-local metres, y = 0 is the floor.
enum DFB_PortalKind
{
	OPEN,
	DOOR,
	AIRLOCK,
	CONTAINMENT,
	DECON,
	HORDE,
	TRAM,
	FLOODGATE
}

enum DFB_StationKind
{
	GENERATOR,
	BREAKER,
	CONSOLE,
	CENTRIFUGE,
	ENCODER,
	READER,
	VALVE,
	INCINERATOR,
	LOCKER,
	EXIT,
	HATCH,
	TRAM,
	RADIO,
	ROOF,
	BREACH,
	MASKS,
	VENT,
	CASK,
	COMMAND,
	NVG,
	DIVELOCKER,
	COMPRESSOR,
	FLOODGATE,
	CELL,
	DOSSIER
}

class DFB_Room
{
	static const int HALL = 0;
	static const int BARRACKS = 1;
	static const int ARMORY = 2;
	static const int WORKSHOP = 3;
	static const int MEDICAL = 4;
	static const int TURBINE = 5;
	static const int SECURITY = 6;
	static const int STORAGE = 7;
	static const int LAB = 8;
	static const int POWER = 9;
	static const int TRAM = 10;
	static const int COMMON = 11;
	static const int COUNT = 12;

	static string Name(int room)
	{
		switch (room)
		{
			case BARRACKS: return "Barracks";
			case ARMORY: return "Armory";
			case WORKSHOP: return "Workshop";
			case MEDICAL: return "Medical";
			case TURBINE: return "Turbine Hall";
			case SECURITY: return "Security";
			case STORAGE: return "Storage";
			case LAB: return "Labs";
			case POWER: return "Power Station";
			case TRAM: return "Tram Line";
			case COMMON: return "Commons";
		}
		return "Hallway";
	}
}

class DFB_AreaDef
{
	string m_Name;
	float m_X0;
	float m_Z0;
	float m_X1;
	float m_Z1;
	float m_H;
	int m_Room;
	int m_Tier;
	float m_Y0;
	int m_Sets;
	bool m_Sloped;
	bool m_SlopeX;
	float m_SlopeFrom;
	float m_SlopeTo;
	float m_SlopeY0;
	float m_SlopeY1;
	bool m_Off;					// a place for the tram, and no tram in it
	float m_Water = -10000;		// height of the water, far below everything where it is dry
	ref array<int> m_Portals = new array<int>;

	bool IsWet()
	{
		return m_Water > -9999;
	}

	//! floor height at a local position
	float FloorY(float x, float z)
	{
		if (!m_Sloped)
			return m_Y0;
		float along = z;
		if (m_SlopeX)
			along = x;
		float t = Math.Clamp((along - m_SlopeFrom) / (m_SlopeTo - m_SlopeFrom), 0, 1);
		return m_SlopeY0 + (m_SlopeY1 - m_SlopeY0) * t;
	}

	vector Center()
	{
		// the models carry their own floor height, so y stays 0
		return Vector((m_X0 + m_X1) * 0.5, 0, (m_Z0 + m_Z1) * 0.5);
	}

	//! middle of the room, on its floor
	vector FloorCenter()
	{
		vector c = Center();
		c[1] = FloorY(c[0], c[2]);
		return c;
	}

	bool IsCar()
	{
		return m_Name.IndexOf("car") == 0;
	}

	float Size()
	{
		return (m_X1 - m_X0) * (m_Z1 - m_Z0);
	}

	bool Contains(vector p, float margin)
	{
		if (m_Off)
			return false;
		if (p[0] < m_X0 - margin || p[0] > m_X1 + margin)
			return false;
		if (p[2] < m_Z0 - margin || p[2] > m_Z1 + margin)
			return false;
		return p[1] > m_Y0 - 0.7 && p[1] < m_Y0 + m_H + 0.5;
	}

	vector RandomPoint(float margin)
	{
		float x = Math.RandomFloat(m_X0 + margin, m_X1 - margin);
		float z = Math.RandomFloat(m_Z0 + margin, m_Z1 - margin);
		return Vector(x, FloorY(x, z) + 0.05, z);
	}
}

class DFB_PortalDef
{
	int m_A;
	int m_B;
	vector m_Pos;
	float m_Yaw;
	float m_Width;
	int m_Kind;

	//! passage runs along X (true) or along Z (false)
	bool AlongX()
	{
		return m_Yaw == 90 || m_Yaw == 270;
	}

	int Other(int area)
	{
		if (area == m_A)
			return m_B;
		return m_A;
	}
}

class DFB_StationDef
{
	string m_Type;
	int m_Area;
	vector m_Pos;
	float m_Yaw;
	int m_Kind;
	int m_Index;
}

class DFB_LampDef
{
	int m_Area;
	vector m_Pos;
	bool m_Beacon;
}

class DFB_LootDef
{
	int m_Area;
	vector m_Pos;
}

class DFB_SpotDef
{
	string m_Item;
	vector m_Pos;
}

class DFB_Layout
{
	ref array<ref DFB_AreaDef> m_Areas = new array<ref DFB_AreaDef>;
	ref array<ref DFB_PortalDef> m_Portals = new array<ref DFB_PortalDef>;
	ref array<ref DFB_StationDef> m_Stations = new array<ref DFB_StationDef>;
	ref array<ref DFB_LampDef> m_Lamps = new array<ref DFB_LampDef>;
	ref array<ref DFB_LootDef> m_Loot = new array<ref DFB_LootDef>;
	ref array<ref DFB_SpotDef> m_Spots = new array<ref DFB_SpotDef>;
	ref array<vector> m_Starts = new array<vector>;
	//! m_Next[from * areaCount + to] = portal to walk through first, -1 when none
	ref array<int> m_Next = new array<int>;
	ref array<float> m_Dist = new array<float>;

	void AddArea(string areaName, float x0, float z0, float x1, float z1, float h, int room, int tier, float y0, int sets)
	{
		DFB_AreaDef a = new DFB_AreaDef();
		a.m_Name = areaName;
		a.m_X0 = x0;
		a.m_Z0 = z0;
		a.m_X1 = x1;
		a.m_Z1 = z1;
		a.m_H = h;
		a.m_Room = room;
		a.m_Tier = tier;
		a.m_Y0 = y0;
		a.m_Sets = sets;
		m_Areas.Insert(a);
	}

	void AddWater(int area, float level)
	{
		m_Areas.Get(area).m_Water = level;
	}

	void AddSlope(int area, bool alongX, float from, float to, float y0, float y1)
	{
		DFB_AreaDef a = m_Areas.Get(area);
		a.m_Sloped = true;
		a.m_SlopeX = alongX;
		a.m_SlopeFrom = from;
		a.m_SlopeTo = to;
		a.m_SlopeY0 = y0;
		a.m_SlopeY1 = y1;
	}

	void AddPortal(int areaA, int areaB, float x, float y, float z, float yaw, float width, int kind)
	{
		DFB_PortalDef p = new DFB_PortalDef();
		p.m_A = areaA;
		p.m_B = areaB;
		p.m_Pos = Vector(x, y, z);
		p.m_Yaw = yaw;
		p.m_Width = width;
		p.m_Kind = kind;
		int idx = m_Portals.Insert(p);
		m_Areas.Get(areaA).m_Portals.Insert(idx);
		m_Areas.Get(areaB).m_Portals.Insert(idx);
	}

	void AddStation(string type, int area, float x, float y, float z, float yaw, int kind, int index)
	{
		DFB_StationDef s = new DFB_StationDef();
		s.m_Type = type;
		s.m_Area = area;
		s.m_Pos = Vector(x, y, z);
		s.m_Yaw = yaw;
		s.m_Kind = kind;
		s.m_Index = index;
		m_Stations.Insert(s);
	}

	void AddLamp(int area, float x, float y, float z, bool beacon)
	{
		DFB_LampDef l = new DFB_LampDef();
		l.m_Area = area;
		l.m_Pos = Vector(x, y, z);
		l.m_Beacon = beacon;
		m_Lamps.Insert(l);
	}

	void AddLoot(int area, float x, float y, float z)
	{
		DFB_LootDef d = new DFB_LootDef();
		d.m_Area = area;
		d.m_Pos = Vector(x, y, z);
		m_Loot.Insert(d);
	}

	void AddQuestSpot(string item, float x, float y, float z)
	{
		DFB_SpotDef q = new DFB_SpotDef();
		q.m_Item = item;
		q.m_Pos = Vector(x, y, z);
		m_Spots.Insert(q);
	}

	void AddStart(float x, float z)
	{
		m_Starts.Insert(Vector(x, 0.05, z));
	}

	int AreaIndex(string areaName)
	{
		for (int i = 0; i < m_Areas.Count(); i++)
		{
			if (m_Areas.Get(i).m_Name == areaName)
				return i;
		}
		return -1;
	}

	//! area under a local position, -1 when outside the bunker
	int AreaAt(vector p)
	{
		for (int i = 0; i < m_Areas.Count(); i++)
		{
			if (m_Areas.Get(i).Contains(p, 0))
				return i;
		}
		for (int j = 0; j < m_Areas.Count(); j++)
		{
			if (m_Areas.Get(j).Contains(p, 0.6))
				return j;
		}
		return -1;
	}

	//! all-pairs shortest routes over the room graph (Floyd-Warshall, about 70 nodes, once at server start)
	void BuildRoutes()
	{
		int n = m_Areas.Count();
		m_Next.Clear();
		m_Dist.Clear();
		for (int i = 0; i < n * n; i++)
		{
			m_Next.Insert(-1);
			m_Dist.Insert(100000);
		}
		for (int d = 0; d < n; d++)
			m_Dist.Set(d * n + d, 0);

		for (int p = 0; p < m_Portals.Count(); p++)
		{
			DFB_PortalDef def = m_Portals.Get(p);
			float len = vector.Distance(m_Areas.Get(def.m_A).FloorCenter(), def.m_Pos);
			len += vector.Distance(m_Areas.Get(def.m_B).FloorCenter(), def.m_Pos);
			// through a door costs a little extra, so hallways are preferred
			if (def.m_Kind != DFB_PortalKind.OPEN)
				len += 6;
			if (len < m_Dist.Get(def.m_A * n + def.m_B))
			{
				m_Dist.Set(def.m_A * n + def.m_B, len);
				m_Dist.Set(def.m_B * n + def.m_A, len);
				m_Next.Set(def.m_A * n + def.m_B, p);
				m_Next.Set(def.m_B * n + def.m_A, p);
			}
		}

		for (int k = 0; k < n; k++)
		{
			for (int a = 0; a < n; a++)
			{
				if (a == k)
					continue;
				for (int b = 0; b < n; b++)
				{
					if (b == a || b == k)
						continue;
					float via = m_Dist.Get(a * n + k) + m_Dist.Get(k * n + b);
					if (via < m_Dist.Get(a * n + b))
					{
						m_Dist.Set(a * n + b, via);
						m_Next.Set(a * n + b, m_Next.Get(a * n + k));
					}
				}
			}
		}
	}

	float RouteLength(int from, int to)
	{
		if (from < 0 || to < 0)
			return 100000;
		return m_Dist.Get(from * m_Areas.Count() + to);
	}

	int NextPortal(int from, int to)
	{
		if (from < 0 || to < 0)
			return -1;
		return m_Next.Get(from * m_Areas.Count() + to);
	}

	bool AreNeighbours(int a, int b)
	{
		if (a < 0 || b < 0)
			return false;
		if (a == b)
			return true;
		int p = NextPortal(a, b);
		if (p < 0)
			return false;
		return m_Portals.Get(p).Other(a) == b;
	}
}

// Where an infected physically fits, in half-metre cells. Baked by tools/build_assets.py from the collision geometry.
class DFB_Nav
{
	static const float CELL = 0.5;

	float m_X0;
	float m_Z0;
	int m_W;
	int m_H;
	ref array<int> m_Cells = new array<int>;

	// scratch memory for the local search
	protected ref array<int> m_Seen = new array<int>;
	protected ref array<int> m_From = new array<int>;
	protected ref array<int> m_Queue = new array<int>;
	protected int m_Run;

	void Setup(float x0, float z0, int w, int h)
	{
		m_X0 = x0;
		m_Z0 = z0;
		m_W = w;
		m_H = h;
		m_Cells.Clear();
	}

	void Row(string hex)
	{
		string digits = "0123456789abcdef";
		int n = 0;
		for (int i = 0; i < hex.Length(); i++)
		{
			int v = digits.IndexOf(hex.Get(i));
			for (int bit = 8; bit > 0; bit = bit / 2)
			{
				if (n >= m_W)
					break;
				if (v & bit)
					m_Cells.Insert(1);
				else
					m_Cells.Insert(0);
				m_Seen.Insert(0);
				m_From.Insert(-1);
				n++;
			}
		}
	}

	protected int CellAt(float x, float z)
	{
		int i = Math.Floor((x - m_X0) / CELL);
		int j = Math.Floor((z - m_Z0) / CELL);
		if (i < 0 || j < 0 || i >= m_W || j >= m_H)
			return -1;
		return j * m_W + i;
	}

	protected vector CellPos(int c, float y)
	{
		int j = c / m_W;
		int i = c - j * m_W;
		return Vector(m_X0 + (i + 0.5) * CELL, y, m_Z0 + (j + 0.5) * CELL);
	}

	bool Free(vector p)
	{
		int c = CellAt(p[0], p[2]);
		return c >= 0 && m_Cells.Get(c) == 1;
	}

	//! can an infected walk straight from a to b
	bool Clear(vector a, vector b)
	{
		float dx = b[0] - a[0];
		float dz = b[2] - a[2];
		int steps = Math.Ceil(Math.Sqrt(dx * dx + dz * dz) / 0.3);
		for (int s = 1; s <= steps; s++)
		{
			float t = s;
			t = t / steps;
			int c = CellAt(a[0] + dx * t, a[2] + dz * t);
			if (c < 0 || m_Cells.Get(c) == 0)
				return false;
		}
		return true;
	}

	//! Breadth-first search inside one room. Returns the farthest point of the way that can be reached in a straight line.
	vector NextPoint(vector from, vector goal, DFB_AreaDef area)
	{
		int start = CellAt(from[0], from[2]);
		int target = CellAt(goal[0], goal[2]);
		if (start < 0 || target < 0 || start == target)
			return goal;
		int iMin = Math.Floor((area.m_X0 - m_X0) / CELL);
		int iMax = Math.Ceil((area.m_X1 - m_X0) / CELL) - 1;
		int jMin = Math.Floor((area.m_Z0 - m_Z0) / CELL);
		int jMax = Math.Ceil((area.m_Z1 - m_Z0) / CELL) - 1;

		m_Run++;
		m_Queue.Clear();
		m_Queue.Insert(start);
		m_Seen.Set(start, m_Run);
		m_From.Set(start, -1);
		int targetJ = target / m_W;
		int targetI = target - targetJ * m_W;
		int best = start;
		float bestDist = 1000000;
		int head = 0;
		while (head < m_Queue.Count())
		{
			int c = m_Queue.Get(head);
			head++;
			int j = c / m_W;
			int i = c - j * m_W;
			float d = (i - targetI) * (i - targetI) + (j - targetJ) * (j - targetJ);
			if (d < bestDist)
			{
				bestDist = d;
				best = c;
				if (d == 0)
					break;
			}
			for (int k = 0; k < 8; k++)
			{
				int di = 0;
				int dj = 0;
				switch (k)
				{
					case 0: di = 1; break;
					case 1: di = -1; break;
					case 2: dj = 1; break;
					case 3: dj = -1; break;
					case 4: di = 1; dj = 1; break;
					case 5: di = -1; dj = 1; break;
					case 6: di = 1; dj = -1; break;
					case 7: di = -1; dj = -1; break;
				}
				int ni = i + di;
				int nj = j + dj;
				if (ni < iMin || ni > iMax || nj < jMin || nj > jMax || ni < 0 || nj < 0 || ni >= m_W || nj >= m_H)
					continue;
				int nc = nj * m_W + ni;
				if (m_Seen.Get(nc) == m_Run || m_Cells.Get(nc) == 0)
					continue;
				// no squeezing through between two corners
				if (k > 3 && (m_Cells.Get(j * m_W + ni) == 0 || m_Cells.Get(nj * m_W + i) == 0))
					continue;
				m_Seen.Set(nc, m_Run);
				m_From.Set(nc, c);
				m_Queue.Insert(nc);
			}
		}

		if (best == start)
			return goal;
		// walk back from the goal until the point is in plain sight
		int node = best;
		vector p = CellPos(node, from[1]);
		int guard = 0;
		while (guard < 400 && m_From.Get(node) != start && m_From.Get(node) >= 0 && !Clear(from, p))
		{
			node = m_From.Get(node);
			p = CellPos(node, from[1]);
			guard++;
		}
		return p;
	}
}
