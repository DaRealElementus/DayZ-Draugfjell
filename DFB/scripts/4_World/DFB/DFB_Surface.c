// The wasteland: gas everywhere above ground, fog, and infected around every player who goes out.
class DFB_Surface
{
	protected ref array<ZombieBase> m_Zombies = new array<ZombieBase>;
	protected ref map<PlayerBase, bool> m_InGas = new map<PlayerBase, bool>;
	protected ref map<PlayerBase, bool> m_InHaze = new map<PlayerBase, bool>;
	protected float m_SpawnTimer;
	protected float m_FogTimer;

	void SetGas(PlayerBase player, bool state)
	{
		bool current = false;
		m_InGas.Find(player, current);
		ModifiersManager mm = player.GetModifiersManager();
		if (current == state)
		{
			// the map's own gas zones reach below ground: they must not poison anybody in the bunker
			if (!state && mm && mm.IsModifierActive(eModifiers.MDF_AREAEXPOSURE))
				mm.DeactivateModifier(eModifiers.MDF_AREAEXPOSURE);
			return;
		}
		m_InGas.Set(player, state);
		if (mm)
		{
			if (state)
			{
				// tells vanilla this player was already in a contaminated area, otherwise it teleports them to a safe spot
				player.SetPersistentFlag(PersistentFlag.AREA_PRESENCE, true);
				if (!mm.IsModifierActive(eModifiers.MDF_AREAEXPOSURE))
					mm.ActivateModifier(eModifiers.MDF_AREAEXPOSURE);
			}
			else if (mm.IsModifierActive(eModifiers.MDF_AREAEXPOSURE))
				mm.DeactivateModifier(eModifiers.MDF_AREAEXPOSURE);
		}
		if (player.GetIdentity())
			g_Game.RPCSingleParam(player, DFB_Const.RPC_GAS, new Param1<bool>(state), true, player.GetIdentity());
	}

	//! gas inside the bunker after the crash: looks the same, but a mask is all it takes
	void SetHaze(PlayerBase player, bool state)
	{
		bool current = false;
		m_InHaze.Find(player, current);
		if (current == state)
			return;
		m_InHaze.Set(player, state);
		if (player.GetIdentity())
			g_Game.RPCSingleParam(player, DFB_Const.RPC_GAS, new Param1<bool>(state), true, player.GetIdentity());
	}

	void Forget(PlayerBase player)
	{
		m_InHaze.Remove(player);
		m_InGas.Remove(player);
	}

	void Tick(float dt, array<PlayerBase> outside)
	{
		DFB_Config cfg = DFB_Config.Get();
		if (cfg.fogOutside)
		{
			m_FogTimer -= dt;
			if (m_FogTimer <= 0)
			{
				m_FogTimer = 120;
				g_Game.GetWeather().GetFog().Set(0.38, 60, 240);
			}
		}

		m_SpawnTimer -= dt;
		if (m_SpawnTimer > 0)
			return;
		m_SpawnTimer = 2;

		int i;
		for (i = m_Zombies.Count() - 1; i >= 0; i--)
		{
			ZombieBase z = m_Zombies.Get(i);
			if (!z || !z.IsAlive())
			{
				if (z)
					DFB_Core.Get().OnZombieDead(z, null);
				m_Zombies.Remove(i);
				continue;
			}
			bool near = false;
			foreach (PlayerBase q : outside)
			{
				if (vector.Distance(q.GetPosition(), z.GetPosition()) < 170)
					near = true;
			}
			if (!near)
			{
				g_Game.ObjectDelete(z);
				m_Zombies.Remove(i);
			}
		}

		foreach (PlayerBase p : outside)
		{
			if (m_Zombies.Count() >= cfg.outsideZombiesMax)
				return;
			int close = 0;
			foreach (ZombieBase other : m_Zombies)
			{
				if (vector.Distance(other.GetPosition(), p.GetPosition()) < 110)
					close++;
			}
			if (close >= cfg.outsideZombiesPerPlayer)
				continue;
			float a = Math.RandomFloat(0, Math.PI2);
			float r = Math.RandomFloat(45, 95);
			vector at = p.GetPosition() + Vector(Math.Sin(a) * r, 0, Math.Cos(a) * r);
			at[1] = g_Game.SurfaceY(at[0], at[2]);
			if (g_Game.SurfaceIsSea(at[0], at[2]))
				continue;
			ZombieBase born = ZombieBase.Cast(g_Game.CreateObjectEx(cfg.outsideZombies.GetRandomElement(), at, ECE_PLACE_ON_SURFACE | ECE_INITAI | ECE_EQUIP_ATTACHMENTS));
			if (born)
				m_Zombies.Insert(born);
		}
	}
}
