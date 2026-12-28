// The middle of the quest: the rescue helicopter comes down through the roof of the helipad.
// Three ruptures let gas and infected in, a cracked isotope canister lies in the wreck, and most of the power is gone.
class DFB_Disaster
{
	static const int OPEN = 0;
	static const int PLATED = 1;
	static const int BOLTED = 2;
	static const float FLIGHT = 26;		// seconds until the impact in dfb_heli.ogg, see tools/sounds.py

	protected DFB_Core m_Core;
	protected DFB_Instance m_Inst;
	protected Object m_Roof;
	protected DFB_Padsky m_Sky;
	protected Object m_Wreck;
	protected Object m_Rubble;
	protected ref array<DFB_Station> m_Holes = new array<DFB_Station>;
	protected ref map<int, Object> m_Plates = new map<int, Object>;
	protected ref array<float> m_Wave = new array<float>;
	protected ref map<PlayerBase, float> m_Dose = new map<PlayerBase, float>;
	protected ref map<PlayerBase, float> m_Cure = new map<PlayerBase, float>;		// tablets work until then
	protected ref map<PlayerBase, float> m_Warned = new map<PlayerBase, float>;
	protected float m_Inbound = -1;
	protected bool m_Falling;
	protected int m_Line;
	protected float m_Howl;
	protected int m_Pours;			// groups that still have to come through the ruptures after the impact
	protected float m_PourIn;
	protected float m_LastWords;
	protected float m_Call;

	void DFB_Disaster(DFB_Core core, DFB_Instance inst)
	{
		m_Core = core;
		m_Inst = inst;
		for (int i = 0; i < 3; i++)
			m_Wave.Insert(0);
	}

	vector PadCenter()
	{
		return m_Inst.ToWorld(Vector(DFB_LayoutData.PAD_X, DFB_LayoutData.PAD_Y, DFB_LayoutData.PAD_Z));
	}

	bool IsInbound()
	{
		return m_Inbound >= 0;
	}

	protected void Remove(Object obj)
	{
		if (obj)
			g_Game.ObjectDelete(obj);
	}

	//! makes the world match the quest stage: after a restart, a reset or an admin command
	void Sync(int stage)
	{
		if (stage != DFB_Stage.ROOF)
			m_Inbound = -1;
		if (stage < DFB_Stage.BREACH)
		{
			ClearCrash();
			if (!m_Roof)
				m_Roof = m_Inst.Place("DFB_Padroof", Vector(DFB_LayoutData.PAD_X, DFB_LayoutData.PAD_ROOF, DFB_LayoutData.PAD_Z), 0);
			return;
		}
		if (stage > DFB_Stage.BREACH)
		{
			m_Core.m_State.canister = 1;
			for (int i = 0; i < 3; i++)
				m_Core.m_State.patches.Set(i, BOLTED);
		}
		if (!m_Wreck)
			BuildCrash();
		for (int k = 0; k < 3; k++)
			ShowPlate(k);
	}

	protected void OpenRoof()
	{
		Remove(m_Roof);
		m_Roof = null;
		if (m_Sky)
			return;
		m_Sky = DFB_Padsky.Cast(m_Inst.Place("DFB_Padsky", Vector(DFB_LayoutData.PAD_X, DFB_LayoutData.PAD_SKY, DFB_LayoutData.PAD_Z), 0));
		if (m_Sky)
			m_Sky.SetGlow(DFB_Glow.LAMP);
	}

	protected void BuildCrash()
	{
		OpenRoof();
		vector mid = Vector(DFB_LayoutData.PAD_X, DFB_LayoutData.PAD_Y, DFB_LayoutData.PAD_Z);
		m_Rubble = m_Inst.Place("DFB_Padrubble", mid, 0);
		m_Wreck = m_Inst.Place("Wreck_UH1Y", mid, 90);
		if (m_Wreck)
		{
			// stand it on the floor, wherever the origin of the vanilla model is
			vector box[2];
			m_Wreck.ClippingInfo(box);
			vector at = m_Wreck.GetPosition();
			at[1] = PadCenter()[1] - box[0][1] - 0.1;
			m_Wreck.SetPosition(at);
			m_Wreck.Update();
		}
		foreach (DFB_StationDef def : m_Inst.m_Layout.m_Stations)
		{
			if (def.m_Kind != DFB_StationKind.BREACH)
				continue;
			DFB_Station hole = m_Inst.PlaceStation(def);
			if (hole)
				m_Holes.Insert(hole);
		}
	}

	protected void ClearCrash()
	{
		Remove(m_Wreck);
		Remove(m_Rubble);
		Remove(m_Sky);
		m_Wreck = null;
		m_Rubble = null;
		m_Sky = null;
		foreach (DFB_Station hole : m_Holes)
		{
			m_Inst.m_Stations.RemoveItem(hole);
			Remove(hole);
		}
		m_Holes.Clear();
		for (int i = 0; i < m_Plates.Count(); i++)
			Remove(m_Plates.GetElement(i));
		m_Plates.Clear();
	}

	protected void ShowPlate(int idx)
	{
		if (m_Core.m_State.patches.Get(idx) == OPEN || m_Plates.Contains(idx))
			return;
		foreach (DFB_StationDef def : m_Inst.m_Layout.m_Stations)
		{
			if (def.m_Kind == DFB_StationKind.BREACH && def.m_Index == idx)
				m_Plates.Set(idx, m_Inst.Place("DFB_Breachplate", def.m_Pos, def.m_Yaw));
		}
	}

	// ------------------------------------------------------------------ the approach
	void CallIn()
	{
		if (m_Inbound >= 0)
			return;
		m_Inbound = 0;
		m_Falling = false;
		m_Line = 0;
		OpenRoof();
		m_Core.CueAll(DFB_Cue.HELI);
		array<PlayerBase> watchers = new array<PlayerBase>;
		m_Core.PlayersInside(watchers);
		foreach (PlayerBase watcher : watchers)
			DFB_Cue.Send(watcher, DFB_Cue.PREPARE, PadCenter());
		m_Core.TellAll("The roof grinds open. Rotors, far off, coming closer.");
	}

	protected void Impact()
	{
		m_Inbound = -1;
		m_Howl = 5;
		m_LastWords = 17;
		vector mid = PadCenter();
		array<PlayerBase> people = new array<PlayerBase>;
		m_Core.PlayersInside(people);
		foreach (PlayerBase p : people)
		{
			DFB_Cue.Send(p, DFB_Cue.CRASH, mid + "0 1 0");
			float d = vector.Distance(p.GetPosition(), mid);
			if (d < 5.5)
				p.SetHealth("", "", 0);
			else if (d < 12)
			{
				p.DecreaseHealth("", "Health", 45 - d * 3);
				p.DecreaseHealth("", "Shock", 60);
			}
		}
		m_Core.OnImpact();
		// plates are heavy and there are only a few: put them out right away
		int put = 0;
		foreach (DFB_SpotDef spot : m_Inst.m_Layout.m_Spots)
		{
			if (spot.m_Item != "DFB_SteelPlate" || put >= 3)
				continue;
			DFB_Util.SpawnItem("DFB_SteelPlate", m_Inst.ToWorld(spot.m_Pos) + "0 0.05 0");
			put++;
		}
		// not in the same second as the blast: two at a time, from one rupture after the other
		m_Pours = 9;
		m_PourIn = 2;
		for (int w = 0; w < 3; w++)
			m_Wave.Set(w, 11 + DFB_Config.Get().breachWaveSeconds);
	}

	// ------------------------------------------------------------------ ruptures
	protected void Pour(DFB_Station hole, int count)
	{
		vector lpos = m_Inst.ToLocal(hole.GetPosition() + hole.GetDirection() * 1.3);
		vector side = hole.GetDirection().Perpend();
		bool plated = m_Core.m_State.patches.Get(hole.GetIndex()) == PLATED;
		count = Math.Min(m_Core.m_Director.Scaled(count), m_Core.m_Director.FreeAtHole(hole.GetIndex(), plated));
		for (int i = 0; i < count; i++)
		{
			vector at = lpos + side * Math.RandomFloat(-0.8, 0.8);
			at[1] = m_Inst.Area(hole.m_AreaIdx).FloorY(at[0], at[2]) + 0.05;
			DFB_SpawnJob job = m_Core.m_Director.Enqueue(DFB_Config.Get().hallZombies.GetRandomElement(), at);
			job.m_Target = m_Core.m_Director.NearestPlayer(at);
			job.m_Hole = hole.GetIndex();
		}
	}

	int Missing()
	{
		int n = 0;
		foreach (int p : m_Core.m_State.patches)
		{
			if (p == OPEN)
				n++;
		}
		return n;
	}

	bool AllClosed()
	{
		foreach (int p : m_Core.m_State.patches)
		{
			if (p != BOLTED)
				return false;
		}
		return true;
	}

	void Plate(DFB_Station hole)
	{
		m_Core.m_State.patches.Set(hole.GetIndex(), PLATED);
		ShowPlate(hole.GetIndex());
		hole.PlaySfx(DFB_Sfx.SMASH);
	}

	void Bolt(DFB_Station hole)
	{
		m_Core.m_State.patches.Set(hole.GetIndex(), BOLTED);
		hole.PlaySfx(DFB_Sfx.OK);
		m_Core.CueAll(DFB_Cue.CHIME);
		int left = 0;
		foreach (int p : m_Core.m_State.patches)
		{
			if (p != BOLTED)
				left++;
		}
		if (left > 0)
			m_Core.TellAll("Rupture closed. " + left.ToString() + " still open.");
		else
			m_Core.TellAll("All ruptures are closed. Get the gas out: ventilation, in the pump room.");
	}

	//! the crash filled the helipad and the works end of the line with gas
	bool GasAt(int area)
	{
		if (m_Core.m_State.stage != DFB_Stage.BREACH || area < 0)
			return false;
		string n = m_Inst.Area(area).m_Name;
		return n == "pad" || n == "m5" || n == "m1" || n == "pm" || n == "s2" || n == "p2" || n == "c8" || n == "car2" || n == "car3";
	}

	protected void Line(int number, float at, string text)
	{
		if (m_Line != number || m_Inbound < at)
			return;
		m_Line++;
		m_Core.TellAll("Raven Two-One: " + text);
	}

	//! ten times a second, so that the explosion lands on the impact in the sound
	void TickFlight(float dt)
	{
		if (m_Howl > 0)
		{
			// let the wreck settle before the horde answers
			m_Howl -= dt;
			if (m_Howl <= 0)
				m_Core.CueAll(DFB_Cue.HOWL);
		}
		if (m_Pours > 0)
		{
			m_PourIn -= dt;
			if (m_PourIn <= 0)
			{
				m_PourIn = 1;
				m_Pours--;
				if (m_Core.m_State.stage != DFB_Stage.BREACH)
					m_Pours = 0;
				else if (m_Holes.Count() > 0)
					Pour(m_Holes.Get(m_Pours % m_Holes.Count()), 2);
			}
		}
		if (m_LastWords > 0)
		{
			// a radio in the wreck, only for those who come close
			m_LastWords -= dt;
			if (m_LastWords <= 0)
				m_Core.VoiceAt(DFB_Cue.PILOT, PadCenter() + "-3 1.2 0", 45);
		}
		if (m_Inbound < 0)
			return;
		m_Inbound += dt;
		// the pilot's lines are part of the helicopter sound, these are the subtitles
		Line(0, 3, "Raven Two-One, inbound. I see your lights.");
		Line(1, 9.5, "Wind's bad up here. Stay out of the yellow circle until we're down.");
		Line(2, 17, "Hold on... there's something on the roof. There's something moving on the-");
		Line(3, 23.1, "Tail rotor's gone! Mayday, mayday!");
		if (!m_Falling && m_Inbound >= FLIGHT - DFB_Fall.TIME)
		{
			m_Falling = true;
			array<PlayerBase> watching = new array<PlayerBase>;
			m_Core.PlayersInside(watching);
			foreach (PlayerBase p : watching)
				DFB_Cue.Send(p, DFB_Cue.FALL, PadCenter());
		}
		if (m_Inbound >= FLIGHT)
			Impact();
	}

	// ------------------------------------------------------------------ once a second
	void Tick(float dt, array<PlayerBase> inside)
	{
		if (m_Core.m_State.stage == DFB_Stage.SIGNAL)
		{
			// the pilot keeps calling until somebody repairs the radio
			m_Call += dt;
			if (m_Call > 150)
			{
				m_Call = 0;
				m_Core.CueAll(DFB_Cue.RADIO);
			}
		}
		if (m_Core.m_State.stage == DFB_Stage.BREACH)
			TickHoles(dt);
		TickRadiation(dt, inside);
	}

	protected void TickHoles(float dt)
	{
		foreach (DFB_Station hole : m_Holes)
		{
			int i = hole.GetIndex();
			int state = m_Core.m_State.patches.Get(i);
			if (state == BOLTED)
				continue;
			m_Wave.Set(i, m_Wave.Get(i) - dt);
			if (m_Wave.Get(i) > 0)
				continue;
			// nobody near: no need to fill the tunnels
			if (m_Core.m_Director.NearestPlayerDistance(m_Inst.ToLocal(hole.GetPosition())) > 55)
				continue;
			m_Wave.Set(i, DFB_Config.Get().breachWaveSeconds);
			Pour(hole, 2);
		}
	}

	protected void TickRadiation(float dt, array<PlayerBase> inside)
	{
		array<vector> hot = new array<vector>;
		array<Man> carriers = new array<Man>;
		foreach (DFB_QuestItem q : DFB_QuestItem.s_All)
		{
			if (!q || q.GetType() != "DFB_Isotope")
				continue;
			Man who = q.GetHierarchyRootPlayer();
			carriers.Insert(who);
			if (who)
				hot.Insert(who.GetPosition());
			else
				hot.Insert(q.GetPosition());
		}
		foreach (PlayerBase p : inside)
		{
			if (!p || !p.IsAlive())
				continue;
			float dose = 0;
			m_Dose.Find(p, dose);
			float near = 1000;
			for (int i = 0; i < hot.Count(); i++)
			{
				float d = vector.Distance(hot.Get(i), p.GetPosition());
				if (carriers.Get(i) == p)
					d = 0;
				near = Math.Min(near, d);
			}
			float before = dose;
			float now = g_Game.GetTickTime();
			float until = 0;
			m_Cure.Find(p, until);
			if (near < 5)
			{
				float part = DFB_Config.Get().radiationBare;
				if (DFB_Outfit.WearsSuit(p))
					part = DFB_Config.Get().radiationSuited;
				else
					WarnBare(p, now);
				dose += DFB_Config.Get().radiationPerSecond * part * (1 - near / 5) * dt;
			}
			else if (now < until)
				dose -= 2 * dt;
			else
				dose -= DFB_Config.Get().radiationFades * dt;
			dose = Math.Clamp(dose, 0, 130);
			m_Dose.Set(p, dose);
			TellSickness(p, before, dose);

			if (near < 5)
				DFB_Cue.Send(p, DFB_Cue.GEIGER2);
			else if (near < 14)
				DFB_Cue.Send(p, DFB_Cue.GEIGER1);
			if (dose > 30 && Math.RandomFloat01() < 0.03 && p.GetSymptomManager())
				p.GetSymptomManager().QueueUpPrimarySymptom(SymptomIDs.SYMPTOM_COUGH);
			if (dose > 60 && Math.RandomFloat01() < 0.04 && p.GetSymptomManager())
				p.GetSymptomManager().QueueUpPrimarySymptom(SymptomIDs.SYMPTOM_VOMIT);
			if (dose <= 100)
				continue;
			// away from it the sickness hurts, but alone it kills nobody in good health
			if (near < 5)
				p.DecreaseHealth("", "Health", 1.5 * dt);
			else
				p.DecreaseHealth("", "Health", 0.5 * dt);
		}
	}

	protected void WarnBare(PlayerBase p, float now)
	{
		float last = -1000;
		m_Warned.Find(p, last);
		if (now - last < 40)
			return;
		m_Warned.Set(p, now);
		DFB_Util.Tell(p, "Too hot without a radiation suit! Back off. Suits hang in the old mine, the turbine hall and at the Hearth stop.");
	}

	protected void TellSickness(PlayerBase p, float before, float dose)
	{
		if (before <= 30 && dose > 30)
			DFB_Util.Tell(p, "There is metal on your tongue. That is the radiation.");
		else if (before <= 60 && dose > 60)
			DFB_Util.Tell(p, "Radiation sickness. Get away from it. Chelating tablets help, there is a pack with every suit.");
		else if (before <= 100 && dose > 100)
			DFB_Util.Tell(p, "Your skin burns. Get away from it NOW, and take the tablets.");
		else if (before > 30 && dose <= 30)
			DFB_Util.Tell(p, "The sickness is passing.");
	}

	//! chelating tablets: a minute of getting better quickly, as long as you are not next to it
	void Treat(PlayerBase p)
	{
		float dose = 0;
		if (!p || !m_Dose.Find(p, dose) || dose <= 0)
			return;
		m_Cure.Set(p, g_Game.GetTickTime() + 60);
		DFB_Util.Tell(p, "The tablets bind it. It works as long as you stay away from the canister.");
	}

	void Forget(PlayerBase player)
	{
		m_Dose.Remove(player);
		m_Cure.Remove(player);
		m_Warned.Remove(player);
	}

	void Reset()
	{
		m_Dose.Clear();
		m_Cure.Clear();
		m_Warned.Clear();
		m_Howl = 0;
		m_Pours = 0;
		m_LastWords = 0;
		m_Call = 0;
		m_Inbound = -1;
	}
}
