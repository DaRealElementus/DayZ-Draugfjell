// Loot on the shelves. One slot per point; an emptied slot fills again once nobody is around.
class DFB_LootSpawner
{
	DFB_Instance m_Inst;
	protected ref array<float> m_NextTime = new array<float>;
	protected ref array<EntityAI> m_Items = new array<EntityAI>;
	protected int m_Cursor;

	void DFB_LootSpawner(DFB_Instance inst)
	{
		m_Inst = inst;
		foreach (DFB_LootDef d : inst.m_Layout.m_Loot)
		{
			m_NextTime.Insert(0);
			m_Items.Insert(null);
		}
	}

	void RefillAll()
	{
		for (int i = 0; i < m_NextTime.Count(); i++)
			m_NextTime.Set(i, 0);
	}

	//! looks at a handful of slots per tick
	void Tick(array<PlayerBase> players)
	{
		float now = g_Game.GetTickTime();
		for (int n = 0; n < 6; n++)
		{
			if (m_NextTime.Count() == 0)
				return;
			m_Cursor = (m_Cursor + 1) % m_NextTime.Count();
			int i = m_Cursor;
			if (now < m_NextTime.Get(i))
				continue;
			DFB_LootDef def = m_Inst.m_Layout.m_Loot.Get(i);
			vector pos = m_Inst.ToWorld(def.m_Pos);
			EntityAI old = m_Items.Get(i);
			if (old)
			{
				// still lying where it was put
				if (!old.GetHierarchyParent() && vector.Distance(old.GetPosition(), pos) < 1)
				{
					m_NextTime.Set(i, now + 60);
					continue;
				}
				m_Items.Set(i, null);
				m_NextTime.Set(i, now + DFB_Config.Get().lootRespawnMinutes * 60);
				continue;
			}
			if (m_NextTime.Get(i) > 0 && PlayerWithin(players, pos, 18))
				continue;
			m_NextTime.Set(i, now + DFB_Config.Get().lootRespawnMinutes * 60 * Math.RandomFloat(0.8, 1.2));
			if (Math.RandomFloat01() > DFB_Config.Get().lootFillChance || Occupied(pos))
				continue;
			DFB_LootTier tier = DFB_LootData.Get().Tier(m_Inst.Area(def.m_Area).m_Tier);
			if (!tier)
				continue;
			DFB_LootEntry e = tier.Roll();
			if (e)
			{
				m_Items.Set(i, Make(e, pos));
				m_NextTime.Set(i, now + 60);
			}
		}
	}

	protected bool PlayerWithin(array<PlayerBase> players, vector pos, float r)
	{
		foreach (PlayerBase p : players)
		{
			if (p && vector.Distance(p.GetPosition(), pos) < r)
				return true;
		}
		return false;
	}

	protected bool Occupied(vector pos)
	{
		array<Object> objects = new array<Object>;
		array<CargoBase> cargos = new array<CargoBase>;
		g_Game.GetObjectsAtPosition3D(pos, 0.35, objects, cargos);
		foreach (Object o : objects)
		{
			if (ItemBase.Cast(o))
				return true;
		}
		return false;
	}

	EntityAI Make(DFB_LootEntry e, vector pos)
	{
		ItemBase item = DFB_Util.SpawnItem(e.item, pos, true);
		if (!item)
		{
			ErrorEx("[DFB] loot.json: unknown item " + e.item);
			return null;
		}
		item.SetPosition(pos);
		item.SetOrientation(Vector(Math.RandomFloat(0, 360), 0, 0));
		if (e.attachments)
		{
			foreach (string att : e.attachments)
				item.GetInventory().CreateAttachment(att);
		}
		Weapon_Base gun = Weapon_Base.Cast(item);
		if (gun && e.magazine != "")
			gun.SpawnAttachedMagazine(e.magazine);
		if (e.extras)
		{
			foreach (string extra : e.extras)
				DFB_Util.SpawnItem(extra, pos + Vector(Math.RandomFloat(-0.25, 0.25), 0.02, Math.RandomFloat(-0.12, 0.12)), true);
		}
		return item;
	}
}
