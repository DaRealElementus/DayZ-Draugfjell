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

//! What the implant reads from the body: a bar with a number over each of the game's own icons in the corner.
//! It asks the game where the icons are, so it fits every screen, and hides when they do.
class DFB_Vitals
{
	static const int COUNT = 5;
	static const int HEAT = 2;
	static const int STEPS = 12;		// parts of one bar

	protected ref array<float> m_X = new array<float>;		// middle of every icon, -1 = not to be seen
	protected ref array<float> m_Now = new array<float>;
	protected float m_Bottom;
	protected float m_Icon;		// how big an icon is
	protected float m_LookIn;

	//! a few times a second. Only numbers are kept: the game may throw its widgets away
	protected void Find()
	{
		m_X.Clear();
		IngameHud hud = IngameHud.Cast(g_Game.GetMission().GetHud());
		if (!hud || !hud.GetHudPanelWidget())
			return;
		Widget panel = hud.GetHudPanelWidget();
		array<string> names = {"Health", "Blood", "Temperature", "Thirsty", "Hungry"};
		array<string> above = {"StaminaBar", "StaminaBackground", "TemperatureValueTop"};
		float top = 100000;
		float x;
		float y;
		float w;
		float h;
		foreach (string part : names)
		{
			for (int i = 1; i <= 3; i++)
				above.Insert(part + "ArrowUp" + i.ToString());
			Widget icon = panel.FindAnyWidget("Icon" + part);
			if (!icon || !icon.IsVisibleHierarchy())
			{
				m_X.Insert(-1);
				continue;
			}
			icon.GetScreenPos(x, y);
			icon.GetScreenSize(w, h);
			m_X.Insert(x + w * 0.5);
			m_Icon = h;
			top = Math.Min(top, y);
		}
		// over whatever the game itself has above the icons
		m_Bottom = top;
		foreach (string thing : above)
		{
			Widget other = panel.FindAnyWidget(thing);
			if (!other)
				continue;
			other.GetScreenPos(x, y);
			if (y > top - m_Icon * 1.6)
				m_Bottom = Math.Min(m_Bottom, y);
		}
		m_Bottom -= m_Icon * 0.15;
	}

	void Draw(DFB_Pen pen, float dt, float jam)
	{
		if (DFB_Link.s_Vitals.Count() < COUNT)
			return;
		m_LookIn -= dt;
		if (m_LookIn <= 0)
		{
			m_LookIn = 0.25;
			Find();
		}
		if (m_X.Count() < COUNT || m_Icon < 4)
			return;
		float wide = m_Icon * 0.36;
		float step = m_Icon * 0.14;
		for (int i = 0; i < COUNT; i++)
		{
			float goal = DFB_Link.s_Vitals.Get(i);
			if (m_Now.Count() <= i)
				m_Now.Insert(goal);
			float value = m_Now.Get(i) + (goal - m_Now.Get(i)) * Math.Min(1, dt * 4);
			m_Now.Set(i, value);
			float x = m_X.Get(i);
			if (x < 0)
				continue;
			// a Static close by, and none of it can be trusted
			float shown = value + DFB_LinkHud.Drift(i * 5 + 2, 0.35);
			int full = Tint(i, shown, 235);
			int empty = ARGB(120, 40, 60, 62);
			for (int k = 0; k < STEPS; k++)
			{
				float part = Filled(i, shown, k);
				float y = m_Bottom - step * (k + 0.5);
				pen.Line(x - wide * 0.5 - 1, y, x + wide * 0.5 + 1, y, step * 0.72 + 2, ARGB(90, 0, 0, 0));
				pen.Line(x - wide * 0.5, y, x + wide * 0.5, y, step * 0.72, empty);
				if (part > 0.05)
					pen.Line(x - wide * 0.5, y, x - wide * 0.5 + wide * part, y, step * 0.72, full);
			}
			int percent = Math.Round(Math.Clamp(value, -1, 1) * 100);
			string text = percent.ToString();
			if (i == HEAT && percent > 0)
				text = "+" + text;
			if (jam > 0.3)
				text = "--";
			pen.Word(text, x, m_Bottom - step * STEPS - m_Icon * 0.25, full, Math.Clamp(m_Icon * 0.42, 13, 22));
		}
	}

	//! how much of part k is lit. Warmth starts in the middle: up is too hot, down is too cold
	protected float Filled(int i, float value, int k)
	{
		if (i != HEAT)
			return Math.Clamp(value * STEPS - k, 0, 1);
		float half = STEPS * 0.5;
		float at = k + 0.5 - half;
		if (Math.AbsFloat(at) < 1)
			return 1;
		if (at * value <= 0)
			return 0;
		return Math.Clamp(Math.AbsFloat(value) * half - Math.AbsFloat(at) + 0.5, 0, 1);
	}

	protected int Tint(int i, float value, int alpha)
	{
		if (i == HEAT)
		{
			if (value > 0.35)
				return ARGB(alpha, 255, 120, 40);
			if (value < -0.35)
				return ARGB(alpha, 90, 165, 255);
			return ARGB(alpha, 110, 225, 205);
		}
		if (value < 0.2)
			return ARGB(alpha, 255, 62, 45);
		if (value < 0.45)
			return ARGB(alpha, 255, 180, 60);
		return ARGB(alpha, 110, 225, 205);
	}
}

class DFB_LinkHud
{
	static const float WAVE = 14;		// metres a second
	static const float FADE = 0.9;		// seconds until a place is dark again after the pulse
	static const float ECHO = 1.4;		// seconds behind the pulse comes its echo
	static const float LASTS = 2.6;		// after that nothing is left of either
	static const int COLS = 68;			// the picture: this many cells
	static const int ROWS = 44;
	static const float WIDE = 92;		// degrees
	static const float HIGH = 60;
	static const float CHARGE = 2.5;	// seconds to hold the key for all of it
	static const float COARSE = 2.7;	// degrees: a cell beside and behind the player is twice as big
	static const float PANEL = 0.25;
	static const float THICK = 0.7;		// what the pulse meets this soon after a wall is still that wall
	static const int BODY = 24;			// more of them at every infected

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
	// what the last pulse met
	protected ref array<vector> m_Specks = new array<vector>;
	protected ref array<float> m_Far = new array<float>;
	protected ref array<bool> m_Warm = new array<bool>;
	protected ref set<Object> m_Things = new set<Object>;
	protected vector m_Source;
	protected ref array<float> m_Bright = new array<float>;
	protected ref array<float> m_Size = new array<float>;	// metres
	protected float m_Heading;
	protected float m_Tilt;
	protected int m_Cast;
	protected ref DFB_MapMenu m_Plan;
	protected float m_Held = -1;	// seconds the sonar key is down, -1 = it is not
	protected ref array<bool> m_Odd = new array<bool>;	// a Static
	protected ref array<int> m_Late = new array<int>;	// drawn last
	protected ref DFB_Vitals m_Vitals = new DFB_Vitals();
	protected ref DFB_Scratch m_Scratch = new DFB_Scratch();
	protected ref array<vector> m_Bodies = new array<vector>;	// infected to aim at
	protected ref array<vector> m_Skin = new array<vector>;	// points on those that are built from pieces
	protected ref array<vector> m_SkinFace = new array<vector>;
	protected ref array<float> m_SkinSize = new array<float>;
	protected ref array<int> m_Through = new array<int>;	// walls in between
	protected ref array<DFB_AreaDef> m_Rooms = new array<DFB_AreaDef>;	// the ones in reach
	static float s_Jam;			// how much of the implant a Static drowns, 0 to 1
	protected float m_CrackleIn;
	protected float m_CallIn = 8;

	void ~DFB_LinkHud()
	{
		if (m_Plan && g_Game)
			m_Plan.Close();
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
		bool usable = alive && DFB_Link.s_On && !DFB_Link.s_Down && !player.IsUnconscious() && !film && !menu;
		if (usable)
		{
			if (Pressed("UADfbMap"))
			{
				if (!m_Plan)
					m_Plan = new DFB_MapMenu();
				if (m_Plan.IsOpen())
					m_Plan.Close();
				else
					m_Plan.Open();
			}
			else if (!m_Plan || !m_Plan.IsOpen())
				Keys(player, dt);
			else
				m_Held = -1;
		}
		else
			m_Held = -1;
		if (!usable && m_Plan)
			m_Plan.Close();		// Esc brings up the game's own menu, and that puts the map away too
		bool plan = m_Plan && m_Plan.IsOpen();
		m_WaitNote -= dt;

		foreach (DFB_Mate mate : DFB_Link.s_Mates)
			mate.m_Shown = mate.m_Shown + (mate.m_Pos - mate.m_Shown) * Math.Min(1, dt * 5);

		Jam(player, alive && DFB_Link.s_On, dt);
		if (plan)
			m_Plan.Update(player);
		bool show = alive && !film && !menu && !plan;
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
		m_Scratch.Draw(player, m_Pen, m_Eye, m_Look, m_Right, m_Up, dt);
		Echo(player);
		Fan();
		if (DFB_Link.s_On && !DFB_Link.s_Down)
			m_Vitals.Draw(m_Pen, dt, s_Jam);
		if (!DFB_Link.s_Down)
			Markers();
		m_Pen.End();
	}

	//! where a jammed marker is said to be: it drifts around the true place
	static float Drift(int n, float size)
	{
		float now = g_Game.GetTickTime();
		return (Math.Sin(now * 3.1 + n * 1.7) + Math.Sin(now * 7.3 + n * 4.1) * 0.5) * s_Jam * size;
	}

	protected void Jam(PlayerBase player, bool linked, float dt)
	{
		float want = 0;
		if (linked)
			want = DFB_Shade.Jam(player.GetPosition());
		if (linked && (DFB_Body.s_Flags & DFB_Body.JAM) != 0)
			want = Math.Max(want, 0.95);
		s_Jam += (want - s_Jam) * Math.Min(1, dt * 3);
		if (s_Jam < 0.05)
			return;
		// now and then there is a voice in the noise. It is in your head and does not tell where from
		m_CallIn -= dt;
		if (m_CallIn <= 0)
		{
			m_CallIn = Math.RandomFloat(30, 75);
			if (g_Game.GetTickTime() - DFB_Shade.s_Woken > 25)
				DFB_Link.Beep(player, "DFB_Come_SoundSet");
		}
		m_CrackleIn -= dt;
		if (m_CrackleIn > 0)
			return;
		// like a Geiger counter: the closer, the more of it
		m_CrackleIn = Math.RandomFloat(0.7, 1.2) * (0.5 + 3.5 * (1 - s_Jam));
		DFB_Link.Beep(player, "DFB_Static_SoundSet");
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
		else if (big == "" && m_WaitNote <= 0 && s_Jam > 0.3)
			small = "Implant jammed";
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
	protected float Charged()
	{
		return Math.Clamp(m_Held / CHARGE, 0, 1);
	}

	//! while the key is held: a fan that opens and grows, the way the pulse will
	protected void Fan()
	{
		if (m_Held < 0)
			return;
		float charge = Charged();
		float x = m_Pen.m_W * 0.5;
		float y = m_Pen.m_H * 0.72;
		float r = m_Pen.m_H * (0.025 + 0.035 * charge);
		float half = 45 + 135 * charge;
		int color = ARGB(200, 80, 225, 205);
		if (charge >= 1)
			color = ARGB(255, 225, 255, 250);
		float px;
		float py;
		for (int i = 0; i <= 32; i++)
		{
			float a = (half * i / 16 - half) * Math.DEG2RAD;
			float qx = x + Math.Sin(a) * r;
			float qy = y - Math.Cos(a) * r;
			if (i > 0)
				m_Pen.Line(px, py, qx, qy, 2.5, color);
			if (charge < 1 && (i == 0 || i == 32))
				m_Pen.Line(x, y, qx, qy, 1.5, color);
			px = qx;
			py = qy;
		}
	}

	protected void Keys(PlayerBase player, float dt)
	{
		if (Pressed("UADfbSonar"))
		{
			if (g_Game.GetTickTime() < DFB_Link.s_SonarReady)
				m_WaitNote = 1.5;
			else
				m_Held = 0;
		}
		else if (m_Held >= 0)
		{
			UAInput key = GetUApi().GetInputByName("UADfbSonar");
			if (key && key.LocalValue() > 0)
				m_Held += dt;
			else
			{
				// let go: out it goes
				DFB_Link.Ask(player, DFB_Link.SONAR, g_Game.GetCurrentCameraDirection(), Math.Round(Charged() * 100));
				m_Held = -1;
			}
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
		int n = 0;
		foreach (DFB_Mate mate : DFB_Link.s_Mates)
		{
			if (mate.m_Down)
				Marker(DFB_Link.ToWorld(mate.m_Shown) + "0 0.7 0", mate.m_Name + " IS DOWN", DFB_Ink.DOWN, 11, 3, 0);
			else if (s_Jam < 0.75)
				Marker(DFB_Link.ToWorld(mate.m_Shown) + "0 2 0", mate.m_Name, DFB_Ink.MATE, 5, 2, 4, n + 1);
			n++;
		}
		if (s_Jam >= 0.75)
			return;
		foreach (DFB_Mark mark : DFB_Link.s_Marks)
		{
			n++;
			float up = 0;
			if (mark.m_Kind == DFB_Mark.WAYPOINT)
				up = 1.2;
			Marker(DFB_Link.ToWorld(mark.m_Pos) + Vector(0, up, 0), DFB_Ink.Text(mark), DFB_Ink.Of(mark), 8, 2, 0, n + 1);
		}
	}

	//! one thing in the world. Out of sight it sits at the edge of the screen, on the side to turn to.
	//! `n` tells the ones apart that a Static can move, 0 = none can
	protected void Marker(vector w, string text, int color, float size, float width, float hideWithin, int n = 0)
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
		string far = Math.Round(metres).ToString();
		if (n > 0 && s_Jam > 0.05)
		{
			x += Drift(n, 260);
			y += Drift(n + 9, 140);
			far = "??";
		}
		m_Pen.Diamond(x, y, size, width, color);
		m_Pen.Word(text + "  " + far + " m", x, y + size + 12, color);
	}

	// ------------------------------------------------------------------ sonar
	// A pulse goes out to where the player looks and comes back as a grainy picture: bright what faces them, dim what lies flat,
	// orange what lives. What stands behind something else sends nothing back.
	protected void Echo(PlayerBase player)
	{
		if (DFB_Link.s_NewSonar)
		{
			DFB_Link.s_NewSonar = false;
			m_Specks.Clear();
			m_Far.Clear();
			m_Warm.Clear();
			m_Odd.Clear();
			m_Through.Clear();
			m_Bright.Clear();
			m_Size.Clear();
			m_Source = m_Eye;
			m_Heading = Math.Atan2(m_Look[0], m_Look[2]) * Math.RAD2DEG;
			m_Tilt = Math.Asin(Math.Clamp(m_Look[1], -1, 1)) * Math.RAD2DEG;
			m_Cast = 0;
			m_Rooms.Clear();
			vector mine = DFB_Link.ToLocal(m_Source);
			float reach = DFB_Link.s_SonarRange;
			foreach (DFB_AreaDef a : DFB_Link.Layout().m_Areas)
			{
				if (a.IsCar() || mine[0] < a.m_X0 - reach || mine[0] > a.m_X1 + reach || mine[2] < a.m_Z0 - reach || mine[2] > a.m_Z1 + reach)
					continue;
				if (mine[1] > a.m_Y0 - reach && mine[1] < a.m_Y0 + a.m_H + reach)
					m_Rooms.Insert(a);
			}
			// on a ride nothing is where it seems to be
			if (DFB_Link.s_Shift.Length() > 0.5)
				DFB_Link.s_SonarWalls = 0;
			Creatures();
		}
		float age = g_Game.GetTickTime() - DFB_Link.s_SonarAt - 0.3;
		if (age > LASTS + DFB_Link.s_SonarRange / WAVE)
			return;
		// a few at a time, or the picture would stutter
		int skins = m_Skin.Count();
		int todo = skins + COLS * ROWS + m_Bodies.Count() * BODY + SideCols() * SideRows();
		int stop = Math.Min(m_Cast + 220, todo);
		while (m_Cast < stop)
		{
			if (m_Cast < skins)
				Touch(player, m_Cast);
			else
				SendRay(player, m_Cast - skins);
			m_Cast++;
		}

		// how many pixels one metre is, one metre away
		vector ahead = m_Eye + m_Look;
		float metre = Math.AbsFloat(g_Game.GetScreenPos(ahead + m_Up * 0.1)[1] - g_Game.GetScreenPos(ahead)[1]) * 10;
		m_Late.Clear();
		for (int i = 0; i < m_Specks.Count(); i++)
		{
			if (m_Warm.Get(i) || m_Odd.Get(i))
				m_Late.Insert(i);
			else
				Dot(i, age, metre);
		}
		// what lives stands in front of its wall
		foreach (int late : m_Late)
			Dot(late, age, metre);
	}

	//! a round dot that shrinks while it fades
	protected void Dot(int i, float age, float metre)
	{
		float since = age - m_Far.Get(i) / WAVE;
		if (since < 0 || since > LASTS)
			return;
		bool alive = m_Warm.Get(i) || m_Odd.Get(i);
		float left = Glow(since, alive);
		if (left < 0.02)
			return;
		vector w = m_Specks.Get(i);
		float depth = vector.Dot(w - m_Eye, m_Look);
		if (depth < 0.2)
			return;
		vector s = g_Game.GetScreenPos(w);
		if (s[0] < 0 || s[1] < 0 || s[0] > m_Pen.m_W || s[1] > m_Pen.m_H)
			return;
		// noise in the picture, but a picture
		if (s_Jam > 0.05)
			s[0] = s[0] + Math.RandomFloat(-9, 9) * s_Jam;
		float b = m_Bright.Get(i);
		float red = 20 + 90 * b * b;
		float green = 50 + 195 * b;
		float blue = 60 + 165 * b;
		float alpha = 240;
		if (m_Odd.Get(i))
		{
			red = 170 + 60 * b;
			green = 70 + 90 * b;
			blue = 255;
			alpha = 255;
		}
		else if (alive)
		{
			red = Math.Min(255, 110 + 230 * b);
			green = 18 + 190 * b;
			blue = 12 + 70 * b * b;
			alpha = 250;
		}
		else if (m_Through.Get(i) > 0)
		{
			// from behind a wall
			red = 40 * b;
			green = 40 + 130 * b;
			blue = 110 + 145 * b;
			alpha = 215;
		}
		if (!alive && since < 0.16)
		{
			// the front of the pulse
			float front = 1 - since / 0.16;
			front = front * front;
			red += (210 - red) * front;
			green += (250 - green) * front;
			blue += (250 - blue) * front;
		}
		float half = Math.Clamp(m_Size.Get(i) * metre / depth, 2, 60) * 0.54 * (0.45 + 0.55 * Math.Min(1, left * 1.6));
		if (half < 2.5)
		{
			half = Math.Max(half * 0.9, 0.8);
			m_Pen.Line(s[0] - half, s[1], s[0] + half, s[1], half * 2, ARGB(Math.Round(alpha * left), Math.Round(red), Math.Round(green), Math.Round(blue)));
			return;
		}
		// two bars across each other are as good as round at this size, and brighter in the middle
		int color = ARGB(Math.Round(alpha * left * 0.8), Math.Round(red), Math.Round(green), Math.Round(blue));
		m_Pen.Line(s[0] - half, s[1], s[0] + half, s[1], half * 1.2, color);
		m_Pen.Line(s[0], s[1] - half, s[0], s[1] + half, half * 1.2, color);
	}

	//! how bright a place is this long after the pulse went over it: full, dark within a second, and a little once more with the echo
	protected float Glow(float since, bool warm)
	{
		float fade = FADE;
		float again = 0.38;
		if (warm)
		{
			fade = FADE * 1.3;
			again = 0.6;
		}
		float first = Math.Clamp(1 - since / fade, 0, 1);
		first = first * first;
		float late = since - ECHO;
		if (late < 0)
			return first;
		float second = Math.Clamp(1 - late / fade, 0, 1);
		return Math.Max(first, second * second * again);
	}

	protected vector Aim(float yaw, float pitch)
	{
		float a = (m_Heading + yaw) * Math.DEG2RAD;
		float b = Math.Clamp(m_Tilt + pitch, -89, 89) * Math.DEG2RAD;
		return Vector(Math.Sin(a) * Math.Cos(b), Math.Sin(b), Math.Cos(a) * Math.Cos(b));
	}

	//! what the pulse covers beyond the picture in front, in degrees
	protected float Beyond()
	{
		return Math.Max(DFB_Link.s_SonarWidth - WIDE, 0);
	}

	protected int SideCols()
	{
		return Math.Round(Beyond() / COARSE);
	}

	protected int SideRows()
	{
		return Math.Round(HIGH / COARSE);
	}

	//! one ray: a grid over what the player looks at, then a handful at every infected in range, then a coarser grid around the rest
	protected void SendRay(PlayerBase player, int n)
	{
		vector way;
		vector body;
		int cells = COLS * ROWS;
		int bodies = cells + m_Bodies.Count() * BODY;
		bool aimed = n >= cells && n < bodies;
		float yaw;
		float pitch;
		if (aimed)
		{
			int k = n - cells;
			body = m_Bodies.Get(k / BODY);
			vector at = body + Vector(Math.RandomFloat(-0.35, 0.35), Math.RandomFloat(0.05, 1.8), Math.RandomFloat(-0.35, 0.35));
			way = vector.Direction(m_Source, at);
			way.Normalize();
		}
		else if (n >= bodies)
		{
			int cols = SideCols();
			int spot = ((n - bodies) * 797) % (cols * SideRows());
			int line = spot / cols;
			float turn = spot - line * cols + 0.25;
			if (line % 2 == 1)
				turn += 0.5;
			turn = turn / cols * Beyond();
			// one half to the right of the picture, the other to the left
			if (turn < Beyond() * 0.5)
				yaw = WIDE * 0.5 + turn;
			else
				yaw = Beyond() * 0.5 - WIDE * 0.5 - turn;
			pitch = ((line + 0.5) / SideRows() - 0.5) * HIGH;
			way = Aim(yaw, pitch);
		}
		else
		{
			// not row by row, so that the whole picture fills at once
			int cell = (n * 797) % cells;
			int row = cell / COLS;
			int col = cell - row * COLS;
			float across = col + 0.25;
			if (row % 2 == 1)
				across += 0.5;
			yaw = (across / COLS - 0.5) * Math.Min(WIDE, DFB_Link.s_SonarWidth);
			pitch = ((row + 0.5) / ROWS - 0.5) * HIGH;
			way = Aim(yaw, pitch);
		}
		float size = 1;
		if (n >= bodies)
			size = COARSE * COLS / WIDE;
		float goal = 0;
		if (aimed)
		{
			size = 0.6;
			goal = vector.Distance(m_Source, body);
		}
		// every wall costs some of the range. Behind one, half of the grid is enough
		int walls = DFB_Link.s_SonarWalls;
		if (!aimed && n % 2 == 1)
			walls = 0;
		float range = DFB_Link.s_SonarRange;
		vector start = m_Source;
		for (int through = 0; through <= walls; through++)
		{
			if (through == 1 && !aimed)
				size = size * 1.4;
			float far = Meet(player, start, way, range, through, size, aimed);
			if (far < 0 || through == walls)
				return;
			range -= DFB_Link.WALL_COST;
			float next = Behind(way, far - 0.3, range);
			if (aimed)
			{
				if (far > goal + 1)
					return;
				// in the same room, but behind something
				if (next < 0 || next > goal)
					next = far + 0.5;
			}
			if (next < 0 || next >= range)
				return;
			start = m_Source + way * next;
		}
	}

	//! where the ray enters the next room, in metres from the player. -1 = it does not
	protected float Behind(vector way, float after, float range)
	{
		vector from = DFB_Link.ToLocal(m_Source);
		float best = range;
		bool found = false;
		foreach (DFB_AreaDef a : m_Rooms)
		{
			float enter = -1000;
			float leave = 1000;
			for (int axis = 0; axis < 3; axis++)
			{
				// the panels stand 20 cm inside the room: start in front of them, or the same wall would count twice
				float lo = a.m_X0 + PANEL;
				float hi = a.m_X1 - PANEL;
				if (axis == 1)
				{
					lo = a.m_Y0 + 0.05;
					hi = a.m_Y0 + a.m_H - PANEL;
				}
				else if (axis == 2)
				{
					lo = a.m_Z0 + PANEL;
					hi = a.m_Z1 - PANEL;
				}
				float p = from[axis];
				float d = way[axis];
				if (Math.AbsFloat(d) < 0.0001)
				{
					if (p < lo || p > hi)
						leave = -1000;
					continue;
				}
				float t0 = (lo - p) / d;
				float t1 = (hi - p) / d;
				enter = Math.Max(enter, Math.Min(t0, t1));
				leave = Math.Min(leave, Math.Max(t0, t1));
			}
			if (enter < after || enter > leave - 0.3 || enter >= best)
				continue;
			best = enter;
			found = true;
		}
		if (!found)
			return -1;
		return best;
	}

	//! one leg of a ray: keeps what it meets, and says how far away that was. -1 = nothing there, or somebody who swallows the rest
	protected float Meet(PlayerBase player, vector start, vector way, float range, int through, float size, bool aimed)
	{
		vector hit;
		vector normal;
		float skip = 0;
		if (through > 0)
			skip = THICK;
		if (!Hits(player, start, m_Source + way * range, skip, hit, normal))
			return -1;
		bool warm = false;
		bool odd = false;
		foreach (Object thing : m_Things)
		{
			if (DFB_Shade.Cast(thing))
				odd = true;
			PlayerBase boss = PlayerBase.Cast(thing);
			if (ZombieBase.Cast(thing) || (boss && boss.m_DfbBoss))
				warm = true;
		}
		float far = vector.Distance(m_Source, hit);
		if (aimed && !warm)
			return far;
		Keep(hit, normal, way, warm, odd, through, size * far * WIDE / COLS * Math.DEG2RAD * 0.86);
		if (warm)
			return -1;
		return far;
	}

	//! The first thing on the way. The bodies that hide inside the big ones, the bones and the crawlers do not count
	protected bool Hits(PlayerBase player, vector start, vector end, float skip, out vector hit, out vector normal)
	{
		vector way = end - start;
		float length = way.Length();
		if (length < 0.05)
			return false;
		way.Normalize();
		float done = 0;
		for (int i = 0; i < 8 && done < length; i++)
		{
			int part;
			m_Things.Clear();
			if (!DayZPhysics.RaycastRV(start + way * done, end, hit, normal, part, m_Things, null, player, false, false, ObjIntersectView))
				return false;
			bool hidden = false;
			foreach (Object thing : m_Things)
			{
				DFB_Mutant mutant = DFB_Mutant.Cast(thing);
				if (mutant && mutant.DfbShaped())
					hidden = true;
			}
			done = vector.Distance(start, hit);
			if (!hidden && done >= skip)
				return true;
			if (hidden)
				done += 0.2;
			done += 0.1;
		}
		return false;
	}

	protected void Keep(vector hit, vector normal, vector way, bool warm, bool odd, int through, float size)
	{
		float far = vector.Distance(m_Source, hit);
		float ring = far / 1.5;
		ring = 1 - (ring - Math.Floor(ring));
		float bright = 0.18 + 0.82 * Math.AbsFloat(vector.Dot(normal, way));
		bright = bright * Math.RandomFloat(0.7, 1.1) * (1 - 0.5 * far / DFB_Link.s_SonarRange) * (0.75 + 0.5 * ring);
		m_Specks.Insert(hit);
		m_Far.Insert(far);
		m_Warm.Insert(warm);
		m_Odd.Insert(odd);
		m_Through.Insert(through);
		m_Bright.Insert(Math.Clamp(bright, 0, 1));
		m_Size.Insert(size);
	}

	//! Who is in reach. Those that are built from pieces give points on their pieces, all others are looked for where the server saw them
	protected void Creatures()
	{
		m_Bodies.Clear();
		m_Skin.Clear();
		m_SkinFace.Clear();
		m_SkinSize.Clear();
		foreach (vector echo : DFB_Link.s_Echoes)
			m_Bodies.Insert(DFB_Link.ToWorld(echo));
		foreach (DFB_Mutant mutant : DFB_Mutant.s_Dressed)
		{
			if (!mutant || !mutant.DfbShaped())
				continue;
			vector at = mutant.GetPosition();
			vector to = at - m_Source;
			if (to.Length() > DFB_Link.s_SonarRange)
				continue;
			float turn = Math.Atan2(to[0], to[2]) * Math.RAD2DEG;
			if (Math.AbsFloat(Math.DiffAngle(turn, m_Heading)) > DFB_Link.s_SonarWidth * 0.5 && to.Length() > 2)
				continue;
			mutant.DfbSkin(m_Source, m_Skin, m_SkinFace, m_SkinSize);
			if (!mutant.IsAlive())
				continue;
			int same = -1;
			float best = 2.5;
			for (int i = 0; i < m_Bodies.Count(); i++)
			{
				float gap = vector.Distance(m_Bodies.Get(i), at);
				if (gap >= best)
					continue;
				best = gap;
				same = i;
			}
			if (same >= 0)
				m_Bodies.Remove(same);
		}
	}

	//! one point of a creature: does the pulse get there?
	protected void Touch(PlayerBase player, int n)
	{
		vector point = m_Skin.Get(n);
		vector way = vector.Direction(m_Source, point);
		way.Normalize();
		float goal = vector.Distance(m_Source, point);
		float range = DFB_Link.s_SonarRange;
		vector start = m_Source;
		float from = 0;
		float skip = 0;
		for (int through = 0; through <= DFB_Link.s_SonarWalls; through++)
		{
			if (goal > range)
				return;
			vector hit;
			vector normal;
			// some of it may stick in a wall or in the floor
			if (from >= goal - 0.25 || !Hits(player, start, point - way * 0.25, skip, hit, normal))
			{
				Keep(point, m_SkinFace.Get(n), way, true, false, through, m_SkinSize.Get(n));
				return;
			}
			float far = vector.Distance(m_Source, hit);
			range -= DFB_Link.WALL_COST;
			from = Behind(way, far - 0.3, range);
			if (from < 0 || from > goal)
				from = far + 0.5;
			start = m_Source + way * from;
			skip = THICK;
		}
	}
}

//! the plan of the bunker. You can still walk while you look at it, but not look around.
class DFB_MapMenu
{
	protected Widget m_Root;
	protected bool m_Open;
	protected ref DFB_Pen m_Pen;
	protected float m_Scale;
	protected float m_MidX;
	protected float m_MidZ;
	protected bool m_Left = true;		// both: held down since before the map opened
	protected bool m_RightDown = true;

	void ~DFB_MapMenu()
	{
		if (m_Root)
			m_Root.Unlink();
	}

	bool IsOpen()
	{
		return m_Open;
	}

	void Open()
	{
		if (!m_Root)
		{
			m_Root = g_Game.GetWorkspace().CreateWidgets("DFB/scripts/gui/dfb_map.layout");
			if (!m_Root)
			{
				Print("[DFB] map: no layout");
				return;
			}
			m_Pen = new DFB_Pen(m_Root, "DfbMapCanvas");
		}
		m_Open = true;
		m_Left = true;
		m_RightDown = true;
		m_Root.Show(true);
		// the mouse belongs to the map now, the keys still to the legs
		g_Game.GetInput().ChangeGameFocus(1, INPUT_DEVICE_MOUSE);
		g_Game.GetUIManager().ShowUICursor(true);
	}

	void Close()
	{
		if (!m_Open)
			return;
		m_Open = false;
		if (m_Root)
			m_Root.Show(false);
		g_Game.GetInput().ChangeGameFocus(-1, INPUT_DEVICE_MOUSE);
		// a menu of the game that has just opened keeps its cursor
		UIScriptedMenu menu = g_Game.GetUIManager().GetMenu();
		g_Game.GetUIManager().ShowUICursor(menu && menu.UseMouse());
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

	void Update(PlayerBase player)
	{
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
		int n = 0;
		float jam = DFB_LinkHud.s_Jam;
		if (jam > 0.3)
			m_Pen.Word("IMPLANT JAMMED", m_Pen.m_W * 0.5, 40, DFB_Ink.DOWN, 22);
		foreach (DFB_Mark mark : DFB_Link.s_Marks)
		{
			if (jam >= 0.75)
				break;
			n++;
			float kx = SX(mark.m_Pos[0]) + DFB_LinkHud.Drift(n, 120);
			float ky = SY(mark.m_Pos[2]) + DFB_LinkHud.Drift(n + 9, 120);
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
			if (!mate.m_Down)
			{
				if (jam >= 0.75)
					continue;
				n++;
				x += DFB_LinkHud.Drift(n, 120);
				y += DFB_LinkHud.Drift(n + 9, 120);
			}
			m_Pen.Diamond(x, y, 5, 4, color);
			m_Pen.Word(text, x, y - 16, color, 15);
		}
		// yourself: an arrow
		if (jam >= 0.75)
			return;
		vector dir = player.GetDirection();
		dir[1] = 0;
		dir.Normalize();
		float mx = SX(me[0]) + DFB_LinkHud.Drift(20, 120);
		float my = SY(me[2]) + DFB_LinkHud.Drift(29, 120);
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
