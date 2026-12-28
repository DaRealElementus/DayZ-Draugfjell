// What the Night Eye sees. No goggles, no pulse: the eye gathers what little there is, stroke by stroke, as if somebody
// scratched the room into the dark. It looks for edges and draws along them. Stand still and the picture grows and reaches farther, move and it falls apart.
// What lives burns, and smears where it walks. Red is the floor on which an infected would notice you right now.
class DFB_Scratch
{
	static const int MOST = 2000;		// strokes at a time
	static const int RATE = 1500;		// looks a second. Two or three rays each, 60 in a frame
	static const float NEAR = 7;		// metres it reaches while you move
	static const float FAR = 30;		// and after a while of standing still
	static const float STEADY = 3.5;	// seconds until then
	static const float WIDE = 100;		// degrees
	static const float HIGH = 64;
	static const float STEP = 0.0787;	// 4.5 degrees: between two looks that are compared
	static const float SMOOTH = 0.3;	// share of the looks at a plain surface that leave a stroke

	static const int ROOM = 0;
	static const int BEAST = 1;
	static const int HUMAN = 2;
	static const int SIGHT = 3;

	static bool s_Open;					// the Night Eye is
	static float s_Speed;				// metres a second, of the eye

	// a ring: the newest stroke takes the place of the oldest
	protected ref array<vector> m_At = new array<vector>;
	protected ref array<vector> m_Along = new array<vector>;	// half of the stroke
	protected ref array<float> m_Age = new array<float>;
	protected ref array<float> m_Light = new array<float>;
	protected ref array<int> m_Kind = new array<int>;
	protected int m_Next;

	protected ref set<Object> m_Things = new set<Object>;
	protected ref array<EntityAI> m_Alive = new array<EntityAI>;	// what lives nearby
	protected ref array<vector> m_Skin = new array<vector>;			// points on those that are built from pieces
	protected ref array<vector> m_SkinFace = new array<vector>;
	protected ref array<float> m_SkinSize = new array<float>;
	protected float m_LookIn;
	protected float m_Steady;
	protected float m_Due;
	protected vector m_Was;
	protected vector m_Eye;

	protected void Forget()
	{
		m_At.Clear();
		m_Along.Clear();
		m_Age.Clear();
		m_Light.Clear();
		m_Kind.Clear();
		m_Next = 0;
		m_Steady = 0;
		m_LookIn = 0;
	}

	protected float Reach()
	{
		return NEAR + (FAR - NEAR) * m_Steady / STEADY;
	}

	void Draw(PlayerBase player, DFB_Pen pen, vector eye, vector look, vector right, vector up, float dt)
	{
		if (!s_Open)
		{
			if (m_At.Count() > 0)
				Forget();
			m_Was = eye;
			return;
		}
		m_Eye = eye;
		dt = Math.Clamp(dt, 0.001, 0.1);
		float speed = vector.Distance(eye, m_Was) / dt;
		m_Was = eye;
		// a nod of the head is no step
		s_Speed += (Math.Min(speed, 6) - s_Speed) * Math.Min(1, dt * 6);
		if (s_Speed > 0.45)
			m_Steady = Math.Max(0, m_Steady - dt * 5);
		else
			m_Steady = Math.Min(STEADY, m_Steady + dt);

		m_LookIn -= dt;
		if (m_LookIn <= 0)
		{
			m_LookIn = 0.4;
			Around(player);
		}

		m_Due = Math.Min(m_Due + RATE * dt, 40);
		while (m_Due >= 1)
		{
			m_Due -= 1;
			float pick = Math.RandomFloat01();
			if (pick < 0.13 && m_Alive.Count() > 0)
				Sight(player);
			else if (pick < 0.21 && m_Alive.Count() > 0)
				Body(player);
			else if (pick < 0.29 && m_Skin.Count() > 0)
				Skin(player);
			else
				Room(player, look, right, up);
		}
		Strokes(pen, look, right, up, dt);
	}

	//! who is close, a few times a second
	protected void Around(PlayerBase player)
	{
		m_Alive.Clear();
		m_Skin.Clear();
		m_SkinFace.Clear();
		m_SkinSize.Clear();
		array<Object> objects = new array<Object>;
		array<CargoBase> cargos = new array<CargoBase>;
		g_Game.GetObjectsAtPosition3D(m_Eye, Reach(), objects, cargos);
		foreach (Object o : objects)
		{
			EntityAI body = EntityAI.Cast(o);
			if (!body || body == player || !body.IsAlive())
				continue;
			// it is dead, and gives nothing. What it hides behind it stays black
			if (DFB_Shade.Cast(body))
				continue;
			if (!ZombieBase.Cast(body) && !PlayerBase.Cast(body))
				continue;
			m_Alive.Insert(body);
			DFB_Mutant mutant = DFB_Mutant.Cast(body);
			if (mutant && mutant.DfbShaped())
				mutant.DfbSkin(m_Eye, m_Skin, m_SkinFace, m_SkinSize);
		}
	}

	protected bool Ray(vector from, vector to, Object without, out vector hit, out vector normal)
	{
		int part;
		m_Things.Clear();
		return DayZPhysics.RaycastRV(from, to, hit, normal, part, m_Things, null, without, false, false, ObjIntersectView);
	}

	//! one look: what is there? -1 = nothing in reach
	protected int Peek(PlayerBase player, vector way, float reach, out vector hit, out vector normal)
	{
		hit = m_Eye + way * reach;
		normal = "0 0 0";
		if (!Ray(m_Eye, m_Eye + way * reach, player, hit, normal))
		{
			hit = m_Eye + way * reach;
			return -1;
		}
		int kind = ROOM;
		foreach (Object thing : m_Things)
		{
			if (DFB_Shade.Cast(thing))
				return -1;
			DFB_Mutant mutant = DFB_Mutant.Cast(thing);
			// the body inside is not what you would see
			if (mutant && mutant.DfbShaped())
				return -1;
			if (ZombieBase.Cast(thing))
				kind = BEAST;
			else if (PlayerBase.Cast(thing))
				kind = HUMAN;
		}
		return kind;
	}

	protected bool Same(int kindA, vector a, vector faceA, int kindB, vector b)
	{
		if (kindA != kindB)
			return false;
		if (kindA < 0)
			return true;
		return Math.AbsFloat(vector.Dot(b - a, faceA)) < 0.09;
	}

	protected vector Toward(vector look, vector right, vector up, float a, float b)
	{
		vector way = look + right * a + up * b;
		way.Normalize();
		return way;
	}

	//! Two looks next to each other. On the same surface now and then a faint stroke stays, for the shading.
	//! On two surfaces there is an edge in between: find it, and draw along it
	protected void Room(PlayerBase player, vector look, vector right, vector up)
	{
		float a = Math.Tan(Math.RandomFloat(-0.5, 0.5) * WIDE * Math.DEG2RAD);
		float b = Math.Tan(Math.RandomFloat(-0.5, 0.5) * HIGH * Math.DEG2RAD);
		float a2 = a;
		float b2 = b;
		bool across = Math.RandomFloat01() < 0.5;
		if (across)
			a2 += STEP;
		else
			b2 += STEP;
		float reach = Reach();
		vector p;
		vector face;
		vector q;
		vector other;
		vector way = Toward(look, right, up, a, b);
		int kindP = Peek(player, way, reach, p, face);
		int kindQ = Peek(player, Toward(look, right, up, a2, b2), reach, q, other);
		if (kindP < 0 && kindQ < 0)
			return;
		float far = vector.Distance(m_Eye, p);
		vector along;
		if (Same(kindP, p, face, kindQ, q) && Math.AbsFloat(vector.Dot(face, other)) > 0.93)
		{
			if (Math.RandomFloat01() > SMOOTH)
				return;
			along = "0 1 0";
			if (Math.AbsFloat(face[1]) > 0.8)
				along = "1 0 0";
			vector bend = face * along;
			along = along * (far * 0.011 * Math.RandomFloat(0.5, 1.3)) + bend * (far * Math.RandomFloat(-0.003, 0.003));
			float dim = 0.2 + 0.35 * Math.AbsFloat(vector.Dot(face, way));
			Put(p, Longer(along, way), kindP, dim * (1 - 0.7 * far / reach) * Math.RandomFloat(0.6, 1.1));
			return;
		}
		// halve the gap until the edge is found
		for (int i = 0; i < 4; i++)
		{
			float a1 = (a + a2) * 0.5;
			float b1 = (b + b2) * 0.5;
			vector m;
			vector between;
			int kindM = Peek(player, Toward(look, right, up, a1, b1), reach, m, between);
			bool first = Same(kindP, p, face, kindM, m);
			if (first && kindP >= 0)
				first = Math.AbsFloat(vector.Dot(face, between)) > 0.93;
			if (first)
			{
				a = a1;
				b = b1;
				p = m;
				face = between;
			}
			else
			{
				a2 = a1;
				b2 = b1;
				q = m;
				other = between;
				kindQ = kindM;
			}
		}
		// the edge belongs to whatever is in front
		vector at = p;
		vector front = face;
		if (kindP < 0 || (kindQ >= 0 && vector.Distance(m_Eye, q) < vector.Distance(m_Eye, p)))
		{
			at = q;
			front = other;
		}
		vector fallback = right;
		vector cut = up;
		if (across)
		{
			fallback = up;
			cut = right;
		}
		along = "0 0 0";
		if (kindP >= 0 && kindQ >= 0 && vector.Distance(p, q) < 0.25)
			along = face * other;
		if (along.Length() < 0.25)
			along = front * cut;
		if (along.Length() < 0.2)
			along = fallback;
		along.Normalize();
		int kind = Math.Max(kindP, kindQ);
		far = vector.Distance(m_Eye, at);
		float size = 0.02;
		if (kind != ROOM)
			size = 0.009;
		way = vector.Direction(m_Eye, at);
		way.Normalize();
		Put(at, Longer(along * (far * size * Math.RandomFloat(0.7, 1.3)), way), kind, (1 - 0.55 * far / reach) * Math.RandomFloat(0.75, 1.1));
	}

	//! a line that runs away from the eye looks short: draw it as much longer
	protected vector Longer(vector along, vector way)
	{
		vector dir = along;
		dir.Normalize();
		float part = vector.Dot(dir, way);
		float seen = Math.Sqrt(Math.Max(0, 1 - part * part));
		return along * (1 / Math.Max(seen, 0.17));
	}

	//! `along` is half of the stroke
	protected void Put(vector at, vector along, int kind, float light)
	{
		light = Math.Clamp(light, 0, 1);
		if (m_At.Count() < MOST)
		{
			m_At.Insert(at);
			m_Along.Insert(along);
			m_Age.Insert(0);
			m_Light.Insert(light);
			m_Kind.Insert(kind);
			return;
		}
		m_At.Set(m_Next, at);
		m_Along.Set(m_Next, along);
		m_Age.Set(m_Next, 0);
		m_Light.Set(m_Next, light);
		m_Kind.Set(m_Next, kind);
		m_Next++;
		if (m_Next >= MOST)
			m_Next = 0;
	}

	//! an ember on a body: never lies the way the others do
	protected void Ember(vector at, vector normal, int kind)
	{
		vector way = vector.Direction(m_Eye, at);
		way.Normalize();
		float far = vector.Distance(m_Eye, at);
		vector side = normal * vector.Up;
		if (side.Length() < 0.1)
			side = "1 0 0";
		side.Normalize();
		vector rise = side * normal;
		float bend = Math.RandomFloat(0.8, 2.3);
		vector along = side * Math.Cos(bend) + rise * Math.Sin(bend);
		Put(at, along * (0.0062 * far * Math.RandomFloat(0.6, 1.3)), kind, 0.45 + 0.55 * Math.AbsFloat(vector.Dot(normal, way)));
	}

	protected void Body(PlayerBase player)
	{
		EntityAI body = m_Alive.GetRandomElement();
		if (!body)
			return;
		DFB_Mutant mutant = DFB_Mutant.Cast(body);
		if (mutant && mutant.DfbShaped())
			return;
		vector at = body.GetPosition() + Vector(Math.RandomFloat(-0.35, 0.35), Math.RandomFloat(0.05, 1.85), Math.RandomFloat(-0.35, 0.35));
		vector way = vector.Direction(m_Eye, at);
		way.Normalize();
		vector hit;
		vector normal;
		if (!Ray(m_Eye, m_Eye + way * Reach(), player, hit, normal))
			return;
		int kind = ROOM;
		foreach (Object thing : m_Things)
		{
			if (ZombieBase.Cast(thing))
				kind = BEAST;
			else if (PlayerBase.Cast(thing))
				kind = HUMAN;
		}
		if (kind != ROOM)
			Ember(hit, normal, kind);
	}

	protected void Skin(PlayerBase player)
	{
		int n = Math.RandomInt(0, m_Skin.Count());
		vector at = m_Skin.Get(n);
		if (!Open(player, at))
			return;
		Ember(at, m_SkinFace.Get(n), BEAST);
	}

	//! nothing between the eye and this place
	protected bool Open(PlayerBase player, vector at)
	{
		vector hit;
		vector normal;
		float goal = vector.Distance(m_Eye, at);
		if (goal > Reach())
			return false;
		vector way = vector.Direction(m_Eye, at);
		way.Normalize();
		return !Ray(m_Eye, at - way * 0.2, player, hit, normal);
	}

	//! Where one of them would notice you, in this light, in this stance, with this breath. The server says how far that is
	protected void Sight(PlayerBase player)
	{
		if (DFB_Body.s_Reach < 0.3)
			return;
		ZombieBase z = ZombieBase.Cast(m_Alive.GetRandomElement());
		if (!z || z.DfbIsTame())
			return;
		float half = DFB_Senses.FRONT;
		float turn = Math.RandomFloat(-half, half);
		float far = DFB_Body.s_Reach;
		float light = Math.RandomFloat(0.8, 1);
		float size = 0.16;
		bool round = true;
		float pick = Math.RandomFloat01();
		if (pick > 0.62)
		{
			// inside
			far = far * Math.Sqrt(Math.RandomFloat01());
			light = Math.RandomFloat(0.3, 0.55);
			size = 0.05;
			round = false;
		}
		else if (pick > 0.4)
		{
			// the two straight sides, the rest is the rim
			far = far * Math.RandomFloat01();
			turn = half;
			if (pick > 0.51)
				turn = -half;
			round = false;
		}
		vector ahead = Vector(turn + z.GetOrientation()[0], 0, 0).AnglesToVector();
		vector along = ahead;
		if (round)
			along = Vector(ahead[2], 0, -ahead[0]);
		vector from = z.GetPosition() + "0 1.5 0";
		vector to = z.GetPosition() + ahead * far - "0 0.4 0";
		vector hit;
		vector normal;
		if (!Ray(from, to, z, hit, normal))
			return;
		if (Open(player, hit))
			Put(hit, along * size, SIGHT, light);
	}

	//! seconds until a stroke is gone
	protected float Lasts(int kind)
	{
		if (kind == SIGHT)
		{
			if (DFB_Body.s_Reach < 0.3)
				return 0.35;
			return 1.6;
		}
		if (kind != ROOM)
			return 2.4;
		return 0.7 + 11 * m_Steady / STEADY;
	}

	protected void Strokes(DFB_Pen pen, vector look, vector right, vector up, float dt)
	{
		vector ahead = m_Eye + look;
		float metre = Math.AbsFloat(g_Game.GetScreenPos(ahead + up * 0.1)[1] - g_Game.GetScreenPos(ahead)[1]) * 10;
		float room = Lasts(ROOM);
		float beast = Lasts(BEAST);
		float sight = Lasts(SIGHT);
		for (int i = 0; i < m_At.Count(); i++)
		{
			int kind = m_Kind.Get(i);
			float lasts = room;
			if (kind == SIGHT)
				lasts = sight;
			else if (kind != ROOM)
				lasts = beast;
			// strokes age faster while you move, so that the old picture does not come back when you stop
			float age = m_Age.Get(i) + dt / lasts;
			m_Age.Set(i, age);
			if (age >= 1)
				continue;
			vector w = m_At.Get(i);
			float depth = vector.Dot(w - m_Eye, look);
			if (depth < 0.25)
				continue;
			vector s = g_Game.GetScreenPos(w);
			if (s[0] < 0 || s[1] < 0 || s[0] > pen.m_W || s[1] > pen.m_H)
				continue;
			float left = 1 - age;
			float b = m_Light.Get(i);
			float red = 245 * b;
			float green = 232 * b;
			float blue = 206 * b;
			float width = 1.2 + 1.6 * b;
			if (kind == BEAST)
			{
				// embers: white hot, orange, dull red
				red = 255;
				green = 40 + 170 * b * left;
				blue = 15 + 90 * b * left * left;
				width = 3.4;
			}
			else if (kind == HUMAN)
			{
				red = 110 + 90 * b;
				green = 170 + 60 * b;
				blue = 255;
				width = 3.4;
			}
			else if (kind == SIGHT)
			{
				red = 90 + 165 * b;
				green = 34 * b;
				blue = 22 * b;
				width = 1 + 2.4 * b;
			}
			vector along = m_Along.Get(i);
			float scale = metre / depth;
			// its far end is smaller than its near one
			float away = vector.Dot(along, look) / depth;
			float dx = vector.Dot(along, right) * scale - (s[0] - pen.m_W * 0.5) * away;
			float dy = vector.Dot(along, up) * scale + (s[1] - pen.m_H * 0.5) * away;
			// what you walk past is drawn out
			if (kind == ROOM && s_Speed > 0.45)
			{
				dx += (s[0] - pen.m_W * 0.5) * 0.02 * s_Speed;
				dy -= (s[1] - pen.m_H * 0.5) * 0.02 * s_Speed;
			}
			width = Math.Max(1, width * pen.m_H / 1080);
			int color = ARGB(Math.Round(245 * Math.Min(1, left * 1.8)), Math.Round(red), Math.Round(green), Math.Round(blue));
			pen.Line(s[0] - dx, s[1] + dy, s[0] + dx, s[1] - dy, width, color);
		}
	}
}
