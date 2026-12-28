// What a player keeps through death. The things stay on the body, where friends can take them,
// until the owner wakes up again: then the body gives them back and is gone.
class DFB_Gear
{
	protected ref map<string, PlayerBase> m_Bodies = new map<string, PlayerBase>;
	protected ref map<string, EntityAI> m_Held = new map<string, EntityAI>;

	//! whoever passes out drops what is in the hands, so the last one is remembered
	void Remember(PlayerBase player)
	{
		EntityAI held = player.GetHumanInventory().GetEntityInHands();
		string uid = DFB_Util.Uid(player);
		if (held && uid != "" && IsKept(held))
			m_Held.Set(uid, held);
	}

	void OnDied(PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		// logged out while unconscious
		if (uid == "")
			uid = player.GetCachedID();
		if (uid == "")
			return;
		Remember(player);
		m_Bodies.Set(uid, player);
	}

	void Forget(string uid)
	{
		m_Bodies.Remove(uid);
		m_Held.Remove(uid);
	}

	bool HasBody(string uid)
	{
		PlayerBase body;
		return m_Bodies.Find(uid, body) && body;
	}

	//! first half: the new character's own clothes make room. Their slots stay taken for a moment.
	void MakeRoom(PlayerBase player)
	{
		PlayerBase body;
		if (!m_Bodies.Find(DFB_Util.Uid(player), body) || !body)
			return;
		for (int i = 0; i < body.GetInventory().AttachmentCount(); i++)
		{
			InventoryLocation loc = new InventoryLocation();
			if (!body.GetInventory().GetAttachmentFromIndex(i).GetInventory().GetCurrentInventoryLocation(loc))
				continue;
			EntityAI worn = player.GetInventory().FindAttachment(loc.GetSlot());
			if (worn)
				g_Game.ObjectDelete(worn);
		}
	}

	//! second half. True when the player has a gun again.
	bool Restore(PlayerBase player)
	{
		string uid = DFB_Util.Uid(player);
		PlayerBase body;
		if (!m_Bodies.Find(uid, body) || !body)
		{
			Forget(uid);
			return false;
		}
		EntityAI held;
		m_Held.Find(uid, held);
		EntityAI inHands = body.GetHumanInventory().GetEntityInHands();
		bool loose = false;
		if (inHands)
			held = inHands;
		else if (held)
		{
			// on the floor next to the body, unless somebody took it
			loose = !held.GetHierarchyParent() && !held.IsSetForDeletion() && vector.Distance(held.GetPosition(), body.GetPosition()) < 20;
			if (!loose)
				held = null;
		}

		CopyAttachments(body, player, player);
		if (held && IsKept(held))
		{
			EntityAI copy = player.GetHumanInventory().CreateInHands(held.GetType());
			if (!copy)
				copy = DFB_Util.SpawnItem(held.GetType(), player.GetPosition() + "0 0.1 0");
			Fill(held, copy, player);
			if (loose && copy)
				g_Game.ObjectDelete(held);
		}
		Forget(uid);
		g_Game.ObjectDelete(body);
		return HasGun(player);
	}

	protected bool HasGun(PlayerBase player)
	{
		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		foreach (EntityAI item : items)
		{
			if (item && item.IsWeapon())
				return true;
		}
		return false;
	}

	protected bool IsKept(EntityAI item)
	{
		// it would shine on the whole start room; the wreck gives a new one
		if (item.GetType() == "DFB_Isotope")
			return false;
		if (DFB_Injector.Cast(item) || DFB_NightEye.Cast(item) || DFB_Leash.Cast(item))
			return true;
		if (DFB_Config.Get().keepGear >= 2)
			return true;
		if (IsEssential(item))
			return true;
		// a pouch with something essential in it
		array<EntityAI> inside = new array<EntityAI>;
		item.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, inside);
		foreach (EntityAI e : inside)
		{
			if (e && e != item && IsEssential(e))
				return true;
		}
		return false;
	}

	protected bool IsEssential(EntityAI item)
	{
		if (DFB_QuestItem.Cast(item))
			return item.GetType() != "DFB_Isotope";
		if (item.IsWeapon() || item.IsMagazine() || item.IsKindOf("Clothing"))
			return true;
		string type = item.GetType();
		foreach (string prefix : DFB_Config.Get().keepItems)
		{
			if (type.IndexOf(prefix) == 0)
				return true;
		}
		return false;
	}

	//! state, attachments and contents of one thing onto its copy
	protected void Fill(EntityAI src, EntityAI copy, PlayerBase owner)
	{
		if (!copy)
			return;
		// batteries come back full, nobody should wake up in the dark
		Weapon_Base oldGun = Weapon_Base.Cast(src);
		Weapon_Base newGun = Weapon_Base.Cast(copy);
		if (oldGun && newGun)
		{
			// a magazine loads the gun by itself when it goes in; without one the rounds inside are copied
			bool rounds = oldGun.GetMagazine(0) == null;
			MiscGameplayFunctions.TransferItemProperties(src, copy, true, rounds);
			if (rounds)
			{
				newGun.RandomizeFSMState();
				newGun.Synchronize();
			}
		}
		else if (src.GetType() != "Battery9V")
			MiscGameplayFunctions.TransferItemProperties(src, copy);
		CopyAttachments(src, copy, owner);
		CopyCargo(src, copy, owner);
		if (copy.GetType().IndexOf("Headtorch") == 0)
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Util.LightOn, 1000, false, copy);
	}

	protected void CopyAttachments(EntityAI src, EntityAI dst, PlayerBase owner)
	{
		array<EntityAI> todo = new array<EntityAI>;
		for (int i = 0; i < src.GetInventory().AttachmentCount(); i++)
			todo.Insert(src.GetInventory().GetAttachmentFromIndex(i));
		// twice: some only fit once another one is on
		for (int pass = 0; pass < 2; pass++)
		{
			array<EntityAI> left = new array<EntityAI>;
			foreach (EntityAI item : todo)
			{
				if (!item)
					continue;
				EntityAI made = Attach(item, dst);
				if (!made && pass == 0)
				{
					left.Insert(item);
					continue;
				}
				if (!made)
					made = DFB_Util.SpawnItem(item.GetType(), owner.GetPosition() + "0 0.1 0");
				Fill(item, made, owner);
			}
			todo = left;
		}
	}

	protected EntityAI Attach(EntityAI item, EntityAI dst)
	{
		Weapon_Base gun = Weapon_Base.Cast(dst);
		if (gun && item.IsMagazine())
			return gun.SpawnAttachedMagazine(item.GetType());
		InventoryLocation loc = new InventoryLocation();
		if (!item.GetInventory().GetCurrentInventoryLocation(loc))
			return null;
		return dst.GetInventory().CreateAttachmentEx(item.GetType(), loc.GetSlot());
	}

	protected void CopyCargo(EntityAI src, EntityAI dst, PlayerBase owner)
	{
		CargoBase cargo = src.GetInventory().GetCargo();
		if (!cargo)
			return;
		for (int i = 0; i < cargo.GetItemCount(); i++)
		{
			EntityAI item = cargo.GetItem(i);
			if (!item || !IsKept(item))
				continue;
			EntityAI made;
			InventoryLocation loc = new InventoryLocation();
			if (item.GetInventory().GetCurrentInventoryLocation(loc))
				made = dst.GetInventory().CreateEntityInCargoEx(item.GetType(), loc.GetIdx(), loc.GetRow(), loc.GetCol(), loc.GetFlip());
			if (!made)
				made = dst.GetInventory().CreateEntityInCargo(item.GetType());
			if (!made)
				made = DFB_Util.SpawnItem(item.GetType(), owner.GetPosition() + "0 0.1 0");
			Fill(item, made, owner);
		}
	}
}
