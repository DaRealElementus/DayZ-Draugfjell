// Puts a whole suit on a player. What was worn there before lands on the floor with everything in its pockets.
class DFB_Outfit
{
	static const int NBC = 0;
	static const int WETSUIT = 1;

	protected static void Parts(int kind, array<string> slots, array<string> parts)
	{
		if (kind == WETSUIT)
		{
			slots.Insert("Body");
			parts.Insert("DFB_WetsuitTop");
			slots.Insert("Legs");
			parts.Insert("DFB_WetsuitPants");
			slots.Insert("Gloves");
			parts.Insert("DFB_WetsuitGloves");
			return;
		}
		slots.Insert("Body");
		parts.Insert("NBCJacketGray");
		slots.Insert("Legs");
		parts.Insert("NBCPantsGray");
		slots.Insert("Feet");
		parts.Insert("NBCBootsGray");
		slots.Insert("Gloves");
		parts.Insert("NBCGlovesGray");
		// the mask first, the hood goes over it
		slots.Insert("Mask");
		parts.Insert("GP5GasMask");
		slots.Insert("Headgear");
		parts.Insert("NBCHoodGray");
	}

	//! server: off with the old, and a moment later on with the new. A slot is only free once every client knows it
	static void Change(PlayerBase player, int kind)
	{
		array<string> slots = new array<string>;
		array<string> parts = new array<string>;
		Parts(kind, slots, parts);
		for (int i = 0; i < slots.Count(); i++)
		{
			EntityAI worn = player.FindAttachmentBySlotName(slots.Get(i));
			if (worn && !Serves(worn, slots.Get(i), parts.Get(i)))
				player.ServerDropEntity(worn);
		}
		if (kind == NBC)
		{
			// nothing goes over glasses and a mask at once
			EntityAI glasses = player.FindAttachmentBySlotName("Eyewear");
			if (glasses)
				player.ServerDropEntity(glasses);
		}
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Outfit.PutOn, 500, false, player, kind, 0);
	}

	//! already the right thing, and not in rags
	protected static bool Serves(EntityAI worn, string slot, string part)
	{
		if (worn.IsRuined())
			return false;
		if (slot == "Mask")
			return worn.GetType().IndexOf("GasMask") >= 0 || worn.GetType().IndexOf("GP5") >= 0 || worn.GetType().IndexOf("AirborneMask") >= 0;
		if (part.IndexOf("NBC") == 0)
			return worn.GetType().IndexOf(part.Substring(0, part.Length() - 4)) == 0;
		return worn.GetType() == part;
	}

	static void PutOn(PlayerBase player, int kind, int tries)
	{
		if (!player || !player.IsAlive())
			return;
		array<string> slots = new array<string>;
		array<string> parts = new array<string>;
		Parts(kind, slots, parts);
		bool missing = false;
		for (int i = 0; i < slots.Count(); i++)
		{
			string part = parts.Get(i);
			EntityAI worn = player.FindAttachmentBySlotName(slots.Get(i));
			if (worn && Serves(worn, slots.Get(i), part))
				continue;
			EntityAI made;
			if (!worn)
				made = player.GetInventory().CreateAttachmentEx(part, InventorySlots.GetSlotIdFromString(slots.Get(i)));
			else if (tries < 3)
				player.ServerDropEntity(worn);
			if (!made && tries < 3)
			{
				missing = true;
				continue;
			}
			if (!made)
			{
				// it will not go on: then it lies in front of the player, never nowhere
				made = DFB_Util.SpawnItem(part, player.GetPosition() + player.GetDirection() * 0.6 + "0 0.1 0");
				DFB_Util.Tell(player, "Part of the suit lies in front of you. Put it on yourself.");
				Print("[DFB] outfit: " + part + " does not go on");
			}
			if (made && part == "GP5GasMask")
				made.GetInventory().CreateAttachment("GasMask_Filter");
		}
		if (missing)
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Outfit.PutOn, 500, false, player, kind, tries + 1);
	}
}
