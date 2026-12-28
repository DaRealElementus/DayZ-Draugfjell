// Magazines are filled straight from an ammo box, one round at a time as always. Nothing has to be unpacked first.
// Works with the magazine in your hands and a box somewhere on you, or the other way round.

class DFB_Ammo
{
	protected static ref map<string, string> s_Rounds = new map<string, string>;

	//! "AmmoBox_556x45_20Rnd" -> "Ammo_556x45", "" when it is no box of ammo
	static string Loose(string box)
	{
		string loose;
		if (s_Rounds.Find(box, loose))
			return loose;
		loose = "";
		string path = "CfgVehicles " + box + " Resources";
		if (box.IndexOf("AmmoBox") == 0 && g_Game.ConfigIsExisting(path))
		{
			for (int i = 0; i < g_Game.ConfigGetChildrenCount(path); i++)
			{
				string child;
				g_Game.ConfigGetChildName(path, i, child);
				if (loose == "" && g_Game.ConfigGetInt(path + " " + child + " value") > 0)
					loose = child;
			}
		}
		s_Rounds.Set(box, loose);
		return loose;
	}

	static int RoundsIn(string box)
	{
		return g_Game.ConfigGetInt("CfgVehicles " + box + " Resources " + Loose(box) + " value");
	}

	static bool Fits(Magazine mag, Box_Base box)
	{
		if (!mag || !box || mag.IsAmmoPile() || mag.IsRuined() || box.IsRuined() || mag.GetAmmoCount() >= mag.GetAmmoMax())
			return false;
		string loose = Loose(box.GetType());
		return loose != "" && mag.m_CompatiableAmmo && mag.m_CompatiableAmmo.Find(loose) >= 0;
	}

	//! what is in the hands, and what it goes with
	static bool Pair(PlayerBase player, ItemBase inHands, out Magazine mag, out Box_Base box)
	{
		mag = Magazine.Cast(inHands);
		box = Box_Base.Cast(inHands);
		if (!player || (!mag && !box))
			return false;
		bool wantsBox = mag != null;
		if (wantsBox && (mag.IsAmmoPile() || mag.GetAmmoCount() >= mag.GetAmmoMax()))
			return false;
		if (!wantsBox && Loose(box.GetType()) == "")
			return false;

		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);
		Magazine best = null;
		foreach (EntityAI item : items)
		{
			if (wantsBox)
			{
				Box_Base b = Box_Base.Cast(item);
				if (b && Fits(mag, b))
				{
					box = b;
					return true;
				}
				continue;
			}
			// the fullest first, so that one gets ready before the next is begun. The one in the gun stays alone
			Magazine m = Magazine.Cast(item);
			if (!m || Weapon_Base.Cast(m.GetHierarchyParent()) || !Fits(m, box))
				continue;
			if (!best || m.GetAmmoCount() > best.GetAmmoCount())
				best = m;
		}
		mag = best;
		return best != null;
	}

	//! server
	static void LoadOne(PlayerBase player, ItemBase inHands)
	{
		Magazine mag;
		Box_Base box;
		if (!Pair(player, inHands, mag, box))
			return;
		string round;
		if (!AmmoTypesAPI.GetAmmoType(Loose(box.GetType()), round))
			return;
		int before = mag.GetAmmoCount();
		if (!mag.ServerStoreCartridgeEx(0, round) && mag.GetAmmoCount() == before)
		{
			Print("[DFB] magazine: " + mag.GetType() + " does not take " + round);
			return;
		}
		mag.ApplyManipulationDamage();
		mag.SetSynchDirty();
		if (DFB_Config.Get().infiniteAmmoBoxes)
			return;
		box.m_DfbTaken++;
		if (box.m_DfbTaken >= RoundsIn(box.GetType()))
			box.Delete();
	}
}

class ActionDFBMagFromBoxCB extends ActionContinuousBaseCB
{
	override void CreateActionComponent()
	{
		m_ActionData.m_ActionComponent = new CAContinuousRepeat(UATimeSpent.MAG_LOAD);
	}
}

//! magazine in the hands
class ActionDFBMagFromBox extends ActionContinuousBase
{
	void ActionDFBMagFromBox()
	{
		m_CallbackClass = ActionDFBMagFromBoxCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_FILLMAG;
		m_CommandUIDProne = DayZPlayerConstants.CMD_ACTIONFB_FILLMAG;
		m_Text = "Load from ammo box";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTNone();
	}

	override bool HasProneException()
	{
		return true;
	}

	override bool HasTarget()
	{
		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		Magazine mag;
		Box_Base box;
		return DFB_Ammo.Pair(player, item, mag, box);
	}

	override bool ActionConditionContinue(ActionData action_data)
	{
		Magazine mag;
		Box_Base box;
		return DFB_Ammo.Pair(action_data.m_Player, action_data.m_MainItem, mag, box);
	}

	override void OnExecuteServer(ActionData action_data)
	{
		DFB_Ammo.LoadOne(action_data.m_Player, action_data.m_MainItem);
	}
}

//! box in the hands: every loose magazine it fits, one after the other
class ActionDFBBoxToMag extends ActionDFBMagFromBox
{
	void ActionDFBBoxToMag()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_OPENITEM;
		m_CommandUIDProne = DayZPlayerConstants.CMD_ACTIONFB_OPENITEM;
		m_Text = "Load magazines";
	}
}

// first in the list, so that it is what you get without scrolling
// (Magazine itself belongs to the engine and cannot be modded; every real magazine is a MagazineStorage)
modded class MagazineStorage
{
	override void SetActions()
	{
		AddAction(ActionDFBMagFromBox);
		super.SetActions();
	}
}

modded class Box_Base
{
	int m_DfbTaken;		// server, only counted when boxes can run out

	override void SetActions()
	{
		AddAction(ActionDFBBoxToMag);
		super.SetActions();
	}
}
