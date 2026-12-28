// Quest parts. The server keeps a list of them so a lost part can be replaced.
class DFB_QuestItem extends Inventory_Base
{
	static ref array<DFB_QuestItem> s_All = new array<DFB_QuestItem>;

	void DFB_QuestItem()
	{
		if (g_Game && g_Game.IsServer())
			s_All.Insert(this);
	}

	void ~DFB_QuestItem()
	{
		if (s_All)
			s_All.RemoveItem(this);
	}

	static int Count(string type)
	{
		int n = 0;
		foreach (DFB_QuestItem q : s_All)
		{
			if (q && !q.IsSetForDeletion() && q.GetType() == type)
				n++;
		}
		return n;
	}

	static bool Exists(string type)
	{
		foreach (DFB_QuestItem q : s_All)
		{
			if (q && !q.IsSetForDeletion() && q.GetType() == type)
				return true;
		}
		return false;
	}

	static void DeleteAll()
	{
		for (int i = s_All.Count() - 1; i >= 0; i--)
		{
			DFB_QuestItem q = s_All.Get(i);
			if (q)
				g_Game.ObjectDelete(q);
		}
	}

	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBInsert);
	}
}

class DFB_CommandKey extends DFB_QuestItem {}
class DFB_TurbineShaft extends DFB_QuestItem {}
class DFB_TurbineBlades extends DFB_QuestItem {}
class DFB_TurbineRotor extends DFB_QuestItem {}
class DFB_IgnitionCoil extends DFB_QuestItem {}
class DFB_CableSpool extends DFB_QuestItem {}
class DFB_SampleVialFull extends DFB_QuestItem {}
class DFB_BioMarker extends DFB_QuestItem {}
class DFB_KeycardBlank extends DFB_QuestItem {}
class DFB_KeycardRaw extends DFB_QuestItem {}
class DFB_LabKeycard extends DFB_QuestItem {}
class DFB_RadioTube extends DFB_QuestItem {}
class DFB_SteelPlate extends DFB_QuestItem {}
//! nobody picks it up without a suit
class DFB_Isotope extends DFB_QuestItem
{
	protected bool MayHold(EntityAI parent)
	{
		if (!parent)
			return true;
		PlayerBase player = PlayerBase.Cast(parent.GetHierarchyRootPlayer());
		return !player || DFB_Outfit.WearsSuit(player);
	}

	override bool CanPutIntoHands(EntityAI parent)
	{
		return super.CanPutIntoHands(parent) && MayHold(parent);
	}

	override bool CanPutInCargo(EntityAI parent)
	{
		return super.CanPutInCargo(parent) && MayHold(parent);
	}
}

//! against radiation sickness, too
modded class ChelatingTablets
{
	override void OnConsume(float amount, PlayerBase consumer)
	{
		super.OnConsume(amount, consumer);
		if (g_Game.IsServer() && DFB_Core.Get())
			DFB_Core.Get().m_Disaster.Treat(consumer);
	}
}

class DFB_FleshCore extends DFB_QuestItem {}

class DFB_SampleVial extends DFB_QuestItem
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBSample);
	}
}

// tools that fix generators and doors
modded class Wrench
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBRepair);
	}
}

modded class PipeWrench
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBRepair);
	}
}

modded class LugWrench
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBRepair);
	}
}

modded class Hammer
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBRepair);
	}
}

// ammo boxes never run out: opening one gives the ammo and a fresh box of the same kind, and one empty magazine gets a few rounds at once
modded class UnboxLambda
{
	override void CopyOldPropertiesToNew(notnull EntityAI old_item, EntityAI new_item)
	{
		// some of it went into magazines before
		Box_Base box = Box_Base.Cast(old_item);
		if (box)
			m_ItemCount = Math.Max(m_ItemCount - box.m_DfbTaken, 1);
		super.CopyOldPropertiesToNew(old_item, new_item);
	}

	override void OnSuccess(EntityAI new_item)
	{
		string boxType = "";
		if (m_OldItem)
			boxType = m_OldItem.GetType();
		super.OnSuccess(new_item);

		if (!new_item || !g_Game.IsServer())
			return;
		PlayerBase player = PlayerBase.Cast(new_item.GetHierarchyRootPlayer());
		if (!player)
			return;
		// once the ammo has settled in the hands
		Magazine loose = Magazine.Cast(new_item);
		if (loose && DFB_Config.Get().boxFillsMagazineTo > 0)
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Util.StartMagazine, 200, false, player, loose);
		if (boxType.IndexOf("AmmoBox") == 0 && DFB_Config.Get().infiniteAmmoBoxes)
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Util.GiveOrDrop, 250, false, player, boxType);
	}
}
