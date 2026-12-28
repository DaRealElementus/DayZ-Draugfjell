// What the tracker implant shows: friends, pings and waypoints through the walls, the echo of the sonar, and the map.

//! draws lines and words in pixels on one canvas
class DFB_Pen
{
	Widget m_Root;
	CanvasWidget m_Canvas;
	float m_W;
	float m_H;
	protected ref array<TextWidget> m_Labels = new array<TextWidget>;
	protected int m_Used;

	void DFB_Pen(Widget root, string canvas)
	{
		m_Root = root;
		if (root)
			m_Canvas = CanvasWidget.Cast(root.FindAnyWidget(canvas));
	}

	bool Begin()
	{
		if (!m_Root || !m_Canvas)
			return false;
		int w;
		int h;
		GetScreenSize(w, h);
		m_W = w;
		m_H = h;
		m_Canvas.Clear();
		m_Used = 0;
		return true;
	}

	//! hides the words nobody asked for this time
	void End()
	{
		for (int i = m_Used; i < m_Labels.Count(); i++)
			m_Labels.Get(i).Show(false);
	}

	void Line(float x0, float y0, float x1, float y1, float width, int color)
	{
		m_Canvas.DrawLine(x0, y0, x1, y1, width, color);
	}

	void Diamond(float x, float y, float r, float width, int color)
	{
		Line(x - r, y, x, y - r, width, color);
		Line(x, y - r, x + r, y, width, color);
		Line(x + r, y, x, y + r, width, color);
		Line(x, y + r, x - r, y, width, color);
	}

	//! x, y: middle of the words
	void Word(string text, float x, float y, int color, int size = 18)
	{
		TextWidget label;
		if (m_Used < m_Labels.Count())
			label = m_Labels.Get(m_Used);
		else
		{
			label = TextWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DFB/scripts/gui/dfb_label.layout", m_Root));
			if (!label)
				return;
			m_Labels.Insert(label);
		}
		m_Used++;
		label.SetTextExactSize(size);
		label.SetText(text);
		label.SetColor(color);
		label.SetPos(x - 150, y - 12);
		label.Show(true);
	}
}

class DFB_Ink
{
	static const int MATE = 0xE678DCE6;
	static const int DOWN = 0xFFFF3C2D;
	static const int WAY = 0xF0FFD746;
	static const int LOOK = 0xF0F0F0F0;
	static const int DANGER = 0xFAFF8228;
	static const int THING = 0xF082EB78;

	static int Of(DFB_Mark mark)
	{
		switch (mark.m_Kind)
		{
			case DFB_Mark.DANGER: return DANGER;
			case DFB_Mark.THING: return THING;
			case DFB_Mark.WAYPOINT: return WAY;
		}
		return LOOK;
	}

	static string Text(DFB_Mark mark)
	{
		string who = mark.m_Name;
		if (mark.m_Mine)
			who = "you";
		switch (mark.m_Kind)
		{
			case DFB_Mark.DANGER: return "INFECTED (" + who + ")";
			case DFB_Mark.THING: return "item (" + who + ")";
			case DFB_Mark.WAYPOINT: return "waypoint (" + who + ")";
		}
		return who;
	}
}

class DFB_LinkHud
{
	static const float WAVE = 20;		// metres a second
	static const float LASTS = 5;		// seconds an echo can be seen

	protected Widget m_Root;
	protected ref DFB_Pen m_Pen;
	protected TextWidget m_Big;
	protected TextWidget m_Small;
	protected bool m_Tried;
	protected float m_WaitNote;
	protected vector m_Eye;
	protected vector m_Look;
	protected vector m_Right;
	protected vector m_Up;
	// edges of the rooms around the last sonar, cut into short pieces, in places inside the bunker
	protected ref array<vector> m_From = new array<vector>;
	protected ref array<vector> m_To = new array<vector>;

	void ~DFB_LinkHud()
	{
		if (m_Root)
			m_Root.Unlink();
	}

	protected bool Ready()
	{
		if (m_Root)
			return true;
		if (m_Tried)
			return false;
		m_Tried = true;
		m_Root = g_Game.GetWorkspace().CreateWidgets("DFB/scripts/gui/dfb_link.layout");
		if (!m_Root)
			return false;
		m_Pen = new DFB_Pen(m_Root, "DfbCanvas");
		m_Big = TextWidget.Cast(m_Root.FindAnyWidget("DfbBig"));
		m_Small = TextWidget.Cast(m_Root.FindAnyWidget("DfbSmall"));
		return true;
	}

	protected bool Pressed(string input)
	{
		UAInput key = GetUApi().GetInputByName(input);
		return key && key.LocalPress();
	}

	void Update(PlayerBase player, float dt)
	{
		if (!Ready())
			return;
		bool film = (DFB_Body.s_Flags & DFB_Body.FILM) != 0;
		bool alive = player && player.IsAlive();
		UIScriptedMenu menu = g_Game.GetUIManager().GetMenu();
		DFB_MapMenu plan = DFB_MapMenu.Cast(menu);
		if (alive && DFB_Link.s_On && !DFB_Link.s_Down && !player.IsUnconscious())
		{
			if (plan)
			{
				if (Pressed("UADfbMap") || Pressed("UAUIBack") || Pressed("UAUIMenu"))
					plan.Close();
			}
			else if (!menu)
				Keys(player);
		}
		else if (plan)
			plan.Close();
		m_WaitNote -= dt;

		foreach (DFB_Mate mate : DFB_Link.s_Mates)
			mate.m_Shown = mate.m_Shown + (mate.m_Pos - mate.m_Shown) * Math.Min(1, dt * 5);

		bool show = alive && !film && !menu;
		m_Root.Show(show);
		if (!show || !m_Pen.Begin())
			return;
		Notes();
		m_Eye = g_Game.GetCurrentCameraPosition();
		m_Look = g_Game.GetCurrentCameraDirection();
		m_Right = Vector(m_Look[2], 0, -m_Look[0]);
		m_Right.Normalize();
		m_Up = Vector(0, 1, 0) - m_Look * m_Look[1];
		m_Up.Normalize();
		Echo();
		if (!DFB_Link.s_Down)
			Markers();
		m_Pen.End();
	}

	protected void Notes()
	{
		string big = "";
		string small = "";
		if (DFB_Link.s_Down)
		{
			big = "YOU ARE DOWN";
			small = "A friend has to help you up. They see where you are.";
		}
		if (DFB_Link.s_Left >= 0)
		{
			big = "NOBODY IS LEFT STANDING";
			small = "The bunker starts over in " + DFB_Link.s_Left.ToString();
		}
		else if (big == "" && m_WaitNote > 0)
			small = "Sonar is still charging";
		if (m_Big)
		{
			m_Big.SetText(big);
			m_Big.Show(big != "");
		}
		if (m_Small)
		{
			m_Small.SetText(small);
			m_Small.Show(small != "");
		}
	}

	// ------------------------------------------------------------------ keys
	protected void Keys(PlayerBase player)
	{
		if (Pressed("UADfbMap"))
		{
			g_Game.GetUIManager().ShowScriptedMenu(new DFB_MapMenu(), null);
			return;
		}
		if (Pressed("UADfbSonar"))
		{
			if (g_Game.GetTickTime() < DFB_Link.s_SonarReady)
				m_WaitNote = 1.5;
			else
				DFB_Link.Ask(player, DFB_Link.SONAR, vector.Zero);
		}
		if (Pressed("UADfbPing"))
			Ping(player);
	}

	protected void Ping(PlayerBase player)
	{
		vector from = g_Game.GetCurrentCameraPosition();
		vector to = from + g_Game.GetCurrentCameraDirection() * 100;
		vector hit;
		vector normal;
		int part;
		set<Object> things = new set<Object>;
		if (!DayZPhysics.RaycastRV(from, to, hit, normal, part, things, null, player, false, false, ObjIntersectView, 0.05))
			return;
		int kind = DFB_Mark.LOOK;
		foreach (Object thing : things)
		{
			ZombieBase z = ZombieBase.Cast(thing);
			if (z && z.IsAlive())
				kind = DFB_Mark.DANGER;
			else if (kind == DFB_Mark.LOOK && ItemBase.Cast(thing))
				kind = DFB_Mark.THING;
		}
		DFB_Link.Ask(player, DFB_Link.PING, DFB_Link.ToLocal(hit), kind);
	}

	// ------------------------------------------------------------------ friends, pings, waypoints
	protected void Markers()
	{
		foreach (DFB_Mate mate : DFB_Link.s_Mates)
		{
			if (mate.m_Down)
				Marker(DFB_Link.ToWorld(mate.m_Shown) + "0 0.7 0", mate.m_Name + " IS DOWN", DFB_Ink.DOWN, 11, 3, 0);
			else
				Marker(DFB_Link.ToWorld(mate.m_Shown) + "0 2 0", mate.m_Name, DFB_Ink.MATE, 5, 2, 4);
		}
		foreach (DFB_Mark mark : DFB_Link.s_Marks)
		{
			float up = 0;
			if (mark.m_Kind == DFB_Mark.WAYPOINT)
				up = 1.2;
			Marker(DFB_Link.ToWorld(mark.m_Pos) + Vector(0, up, 0), DFB_Ink.Text(mark), DFB_Ink.Of(mark), 8, 2, 0);
		}
	}

	//! one thing in the world. Out of sight it sits at the edge of the screen, on the side to turn to.
	protected void Marker(vector w, string text, int color, float size, float width, float hideWithin)
	{
		float metres = vector.Distance(w, m_Eye);
		if (metres < hideWithin)
			return;
		vector to = w - m_Eye;
		float x = 0;
		float y = 0;
		bool seen = false;
		if (vector.Dot(to, m_Look) > 0.2)
		{
			vector s = g_Game.GetScreenPos(w);
			x = s[0];
			y = s[1];
			seen = x > 60 && x < m_Pen.m_W - 60 && y > 50 && y < m_Pen.m_H - 70;
		}
		if (!seen)
		{
			float dx = vector.Dot(to, m_Right);
			float dy = -vector.Dot(to, m_Up);
			float len = Math.Sqrt(dx * dx + dy * dy);
			if (len < 0.01)
			{
				dx = 0;
				dy = 1;
				len = 1;
			}
			x = m_Pen.m_W * 0.5 + dx / len * m_Pen.m_W * 0.44;
			y = m_Pen.m_H * 0.48 + dy / len * m_Pen.m_H * 0.4;
		}
		m_Pen.Diamond(x, y, size, width, color);
		m_Pen.Word(text + "  " + Math.Round(metres).ToString() + " m", x, y + size + 12, color);
	}

	// ------------------------------------------------------------------ sonar
	protected void Echo()
	{
		if (DFB_Link.s_NewSonar)
		{
			DFB_Link.s_NewSonar = false;
			Trace();
		}
		float age = g_Game.GetTickTime() - DFB_Link.s_SonarAt;
		if (age > LASTS + DFB_Link.s_SonarRange / WAVE)
			return;
		vector mid = DFB_Link.s_SonarFrom + "0 1 0";
		for (int i = 0; i < m_From.Count(); i++)
		{
			float a = Glow(age, vector.Distance((m_From.Get(i) + m_To.Get(i)) * 0.5, mid));
			if (a > 0.02)
				Stroke(m_From.Get(i) + DFB_Link.s_Origin, m_To.Get(i) + DFB_Link.s_Origin, 1.5, ARGB(Math.Round(a * 150), 70, 220, 200));
		}
		foreach (vector e : DFB_Link.s_Echoes)
		{
			float b = Glow(age, vector.Distance(e, mid));
			if (b <= 0.02)
				continue;
			vector chest = DFB_Link.ToWorld(e) + "0 1.1 0";
			if (vector.Dot(chest - m_Eye, m_Look) < 0.3)
				continue;
			vector s = g_Game.GetScreenPos(chest);
			float r = Math.Clamp(m_Pen.m_H * 0.35 / Math.Max(vector.Distance(chest, m_Eye), 1), 5, 60);
			int red = ARGB(Math.Round(b * 255), 255, 70, 50);
			m_Pen.Diamond(s[0], s[1], r, 2.5, red);
			Stroke(chest - Vector(0, 1.1, 0), chest + Vector(0, 0.7, 0), 2.5, red);
		}
	}

	//! 0 before the wave is there, then bright, then gone
	protected float Glow(float age, float distance)
	{
		float since = age - distance / WAVE;
		if (since < 0)
			return 0;
		return Math.Clamp(1.2 - since / LASTS * 1.2, 0, 1);
	}

	//! a line in the world, cut off where it runs behind the eye
	protected void Stroke(vector a, vector b, float width, int color)
	{
		float da = vector.Dot(a - m_Eye, m_Look) - 0.2;
		float db = vector.Dot(b - m_Eye, m_Look) - 0.2;
		if (da <= 0 && db <= 0)
			return;
		if (da <= 0)
			a = a + (b - a) * ((0.01 - da) / (db - da));
		else if (db <= 0)
			b = b + (a - b) * ((0.01 - db) / (da - db));
		vector sa = g_Game.GetScreenPos(a);
		vector sb = g_Game.GetScreenPos(b);
		// far off the screen the numbers get huge
		if (Math.Max(sa[0], sb[0]) < 0 || Math.Min(sa[0], sb[0]) > m_Pen.m_W || Math.Max(sa[1], sb[1]) < 0 || Math.Min(sa[1], sb[1]) > m_Pen.m_H)
			return;
		m_Pen.Line(sa[0], sa[1], sb[0], sb[1], width, color);
	}

	//! the shape of this room and the ones next to it
	protected void Trace()
	{
		m_From.Clear();
		m_To.Clear();
		DFB_Layout l = DFB_Link.Layout();
		// the empty places of the tram are rooms in this copy of the layout: look past them
		int here = DFB_MapMenu.RoomAt(DFB_Link.s_SonarFrom);
		if (here < 0)
			return;
		array<int> rooms = new array<int>;
		rooms.Insert(here);
		foreach (int idx : l.m_Areas.Get(here).m_Portals)
		{
			DFB_PortalDef p = l.m_Portals.Get(idx);
			int other = p.Other(here);
			if (!l.m_Areas.Get(other).IsCar() && rooms.Find(other) < 0)
				rooms.Insert(other);
			Frame(p);
		}
		foreach (int room : rooms)
			Box(l.m_Areas.Get(room));
	}

	protected void Box(DFB_AreaDef a)
	{
		array<vector> c = new array<vector>;
		c.Insert(Vector(a.m_X0, a.FloorY(a.m_X0, a.m_Z0), a.m_Z0));
		c.Insert(Vector(a.m_X1, a.FloorY(a.m_X1, a.m_Z0), a.m_Z0));
		c.Insert(Vector(a.m_X1, a.FloorY(a.m_X1, a.m_Z1), a.m_Z1));
		c.Insert(Vector(a.m_X0, a.FloorY(a.m_X0, a.m_Z1), a.m_Z1));
		vector up = Vector(0, Math.Min(a.m_H, 6), 0);
		for (int i = 0; i < 4; i++)
		{
			int n = i + 1;
			if (n == 4)
				n = 0;
			Edge(c.Get(i), c.Get(n));
			Edge(c.Get(i) + up, c.Get(n) + up);
			Edge(c.Get(i), c.Get(i) + up);
		}
	}

	protected void Frame(DFB_PortalDef p)
	{
		vector side = Vector(p.m_Width * 0.5, 0, 0);
		if (p.AlongX())
			side = Vector(0, 0, p.m_Width * 0.5);
		vector top = "0 2.1 0";
		Edge(p.m_Pos - side, p.m_Pos - side + top);
		Edge(p.m_Pos + side, p.m_Pos + side + top);
		Edge(p.m_Pos - side + top, p.m_Pos + side + top);
	}

	protected void Edge(vector a, vector b)
	{
		int pieces = Math.Ceil(vector.Distance(a, b) / 3);
		vector step = (b - a) * (1.0 / Math.Max(pieces, 1));
		for (int i = 0; i < pieces; i++)
		{
			vector p = a + step * i;
			if (m_From.Count() >= 420 || vector.Distance(p, DFB_Link.s_SonarFrom) > DFB_Link.s_SonarRange)
				continue;
			m_From.Insert(p);
			m_To.Insert(p + step);
		}
	}
}

//! the plan of the bunker. You can still walk while you look at it, but not look around.
class DFB_MapMenu extends UIScriptedMenu
{
	protected ref DFB_Pen m_Pen;
	protected float m_Scale;
	protected float m_MidX;
	protected float m_MidZ;
	protected bool m_Left = true;		// both: held down since before the map opened
	protected bool m_RightDown = true;

	override Widget Init()
	{
		layoutRoot = g_Game.GetWorkspace().CreateWidgets("DFB/scripts/gui/dfb_map.layout");
		m_Pen = new DFB_Pen(layoutRoot, "DfbMapCanvas");
		return layoutRoot;
	}

	override bool UseKeyboard()
	{
		return false;
	}

	override bool UseGamepad()
	{
		return false;
	}

	//! room at a place inside the bunker, never the tram
	static int RoomAt(vector p)
	{
		DFB_Layout l = DFB_Link.Layout();
		for (int i = 0; i < l.m_Areas.Count(); i++)
		{
			if (!l.m_Areas.Get(i).IsCar() && l.m_Areas.Get(i).Contains(p, 0.3))
				return i;
		}
		return -1;
	}

	static string NameOf(string area)
	{
		switch (area)
		{
			case "barracks": return "Barracks";
			case "commons": return "Commons";
			case "canteen": return "Canteen";
			case "kitchen": return "Kitchen";
			case "wash": return "Washroom";
			case "school": return "School";
			case "chapel": return "Chapel";
			case "home3": return "Homes";
			case "turbine": return "Turbine hall";
			case "workshop": return "Workshop";
			case "pumps": return "Pumps";
			case "power": return "Power station";
			case "storage": return "Storage";
			case "security": return "Security";
			case "medical": return "Medical";
			case "armory": return "Armory";
			case "maproom": return "Map room";
			case "pad": return "Helipad";
			case "p1": return "Tram: Hearth";
			case "p2": return "Tram: Works";
			case "p3": return "Tram: Citadel";
			case "pm": return "Tram: Old Mine";
			case "pl": return "Tram: Labs";
			case "laba": return "Lab A";
			case "labb": return "Lab B";
			case "decon": return "Decon";
			case "airlock": return "Airlock";
			case "mine": return "Old mine";
			case "farm": return "Farm";
			case "shrine": return "Shrine";
			case "pit": return "The shaft";
			case "dock": return "Dive dock";
			case "outpost": return "Drowned outpost";
			case "guard": return "Guard room";
			case "quarters": return "Quarters";
			case "opsroom": return "Command post";
			case "ordnance": return "Ordnance";
			case "killhouse": return "Kill house";
			case "brig": return "Brig";
			case "range": return "Firing range";
		}
		return "";
	}

	protected float SX(float x)
	{
		return m_Pen.m_W * 0.5 + (x - m_MidX) * m_Scale;
	}

	protected float SY(float z)
	{
		return m_Pen.m_H * 0.48 - (z - m_MidZ) * m_Scale;
	}

	override void Update(float timeslice)
	{
		super.Update(timeslice);
		PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
		if (!player || !m_Pen || !m_Pen.Begin())
			return;
		m_MidX = (DFB_LayoutData.MIN_X + DFB_LayoutData.MAX_X) * 0.5;
		m_MidZ = (DFB_LayoutData.MIN_Z + DFB_LayoutData.MAX_Z) * 0.5;
		m_Scale = Math.Min(m_Pen.m_W * 0.94 / (DFB_LayoutData.MAX_X - DFB_LayoutData.MIN_X), m_Pen.m_H * 0.84 / (DFB_LayoutData.MAX_Z - DFB_LayoutData.MIN_Z));
		vector me = DFB_Link.ToLocal(player.GetPosition());
		Rooms(me);
		Things(me, player);
		m_Pen.End();
		Mouse(player, me);
	}

	protected void Rooms(vector me)
	{
		DFB_Layout l = DFB_Link.Layout();
		foreach (DFB_AreaDef a : l.m_Areas)
		{
			if (a.IsCar())
				continue;
			bool level = Math.AbsFloat(a.m_Y0 - me[1]) < 2.6;
			int color = ARGB(110, 60, 120, 120);
			if (level)
				color = ARGB(230, 90, 200, 190);
			float x0 = SX(a.m_X0);
			float x1 = SX(a.m_X1);
			float y0 = SY(a.m_Z0);
			float y1 = SY(a.m_Z1);
			m_Pen.Line(x0, y0, x1, y0, 1.5, color);
			m_Pen.Line(x1, y0, x1, y1, 1.5, color);
			m_Pen.Line(x1, y1, x0, y1, 1.5, color);
			m_Pen.Line(x0, y1, x0, y0, 1.5, color);
			string title = NameOf(a.m_Name);
			if (title == "")
				continue;
			int words = ARGB(150, 150, 170, 170);
			if (level)
				words = ARGB(255, 225, 240, 235);
			m_Pen.Word(title, (x0 + x1) * 0.5, (y0 + y1) * 0.5, words, 14);
		}
		// ways through, on top of the walls
		foreach (DFB_PortalDef p : l.m_Portals)
		{
			if (l.m_Areas.Get(p.m_A).IsCar() || l.m_Areas.Get(p.m_B).IsCar())
				continue;
			float half = Math.Max(p.m_Width * 0.5, 0.8) * m_Scale;
			float px = SX(p.m_Pos[0]);
			float py = SY(p.m_Pos[2]);
			int gap = ARGB(255, 255, 205, 110);
			if (p.m_Kind == DFB_PortalKind.OPEN)
				gap = ARGB(255, 15, 30, 30);
			if (p.AlongX())
				m_Pen.Line(px, py - half, px, py + half, 3, gap);
			else
				m_Pen.Line(px - half, py, px + half, py, 3, gap);
		}
	}

	protected void Things(vector me, PlayerBase player)
	{
		foreach (DFB_Mark mark : DFB_Link.s_Marks)
		{
			float kx = SX(mark.m_Pos[0]);
			float ky = SY(mark.m_Pos[2]);
			m_Pen.Diamond(kx, ky, 7, 2.5, DFB_Ink.Of(mark));
			m_Pen.Word(DFB_Ink.Text(mark), kx, ky + 18, DFB_Ink.Of(mark), 14);
		}
		foreach (DFB_Mate mate : DFB_Link.s_Mates)
		{
			int color = DFB_Ink.MATE;
			string text = mate.m_Name;
			if (mate.m_Down)
			{
				color = DFB_Ink.DOWN;
				text += " IS DOWN";
			}
			float x = SX(mate.m_Shown[0]);
			float y = SY(mate.m_Shown[2]);
			m_Pen.Diamond(x, y, 5, 4, color);
			m_Pen.Word(text, x, y - 16, color, 15);
		}
		// yourself: an arrow
		vector dir = player.GetDirection();
		dir[1] = 0;
		dir.Normalize();
		float mx = SX(me[0]);
		float my = SY(me[2]);
		float tx = mx + dir[0] * 13;
		float ty = my - dir[2] * 13;
		float wide = dir[2] * 7;
		float deep = dir[0] * 7;
		int white = ARGB(255, 255, 255, 255);
		m_Pen.Line(tx, ty, mx - dir[0] * 7 + wide, my + dir[2] * 7 + deep, 3, white);
		m_Pen.Line(tx, ty, mx - dir[0] * 7 - wide, my + dir[2] * 7 - deep, 3, white);
		m_Pen.Line(mx - dir[0] * 7 + wide, my + dir[2] * 7 + deep, mx - dir[0] * 7 - wide, my + dir[2] * 7 - deep, 3, white);
	}

	protected void Mouse(PlayerBase player, vector me)
	{
		bool left = (GetMouseState(MouseState.LEFT) & 0x80000000) != 0;
		bool right = (GetMouseState(MouseState.RIGHT) & 0x80000000) != 0;
		bool clicked = left && !m_Left;
		bool cleared = right && !m_RightDown;
		m_Left = left;
		m_RightDown = right;
		if (cleared)
			DFB_Link.Ask(player, DFB_Link.CLEAR, vector.Zero);
		if (!clicked)
			return;
		int mx;
		int my;
		GetMousePos(mx, my);
		float x = (mx - m_Pen.m_W * 0.5) / m_Scale + m_MidX;
		float z = (m_Pen.m_H * 0.48 - my) / m_Scale + m_MidZ;
		// where rooms lie on top of each other, the one closest to your own level
		DFB_AreaDef best;
		float least = 100000;
		foreach (DFB_AreaDef a : DFB_Link.Layout().m_Areas)
		{
			if (a.IsCar() || x < a.m_X0 || x > a.m_X1 || z < a.m_Z0 || z > a.m_Z1)
				continue;
			float off = Math.AbsFloat(a.m_Y0 - me[1]);
			if (off < least)
			{
				least = off;
				best = a;
			}
		}
		if (best)
			DFB_Link.Ask(player, DFB_Link.WAYPOINT, Vector(x, best.FloorY(x, z) + 0.1, z));
	}
}

//! somebody who is down cannot take the quick way out
modded class InGameMenu
{
	override protected void UpdateGUI()
	{
		super.UpdateGUI();
		if (DFB_Link.s_Down && m_RestartButton)
			m_RestartButton.Show(false);
	}
}
