//! bare-hand use of a machine, switch, valve, locker or hatch
class ActionDFBUse extends ActionInteractBase
{
	void ActionDFBUse()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_CROUCH | DayZPlayerConstants.STANCEMASK_ERECT;
		m_Text = "Use";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone();
		m_ConditionTarget = new CCTCursor(UAMaxDistances.REPAIR);
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		DFB_Station st = DFB_Station.Cast(target.GetObject());
		return st && st.UseText(player) != "";
	}

	override void OnActionInfoUpdate(PlayerBase player, ActionTarget target, ItemBase item)
	{
		DFB_Station st = DFB_Station.Cast(target.GetObject());
		if (st)
			m_Text = st.UseText(player);
	}

	override void OnExecuteServer(ActionData action_data)
	{
		DFB_Station st = DFB_Station.Cast(action_data.m_Target.GetObject());
		if (st && DFB_Core.Get())
			DFB_Core.Get().OnUse(st, action_data.m_Player);
	}
}

//! close the open door in front of you, wherever on the doorway you look
class ActionDFBCloseDoor extends ActionInteractBase
{
	void ActionDFBCloseDoor()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_OPENDOORFW;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_CROUCH | DayZPlayerConstants.STANCEMASK_ERECT;
		m_Text = "#close";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone();
		m_ConditionTarget = new CCTNone();
	}

	// the target may be anything: a wall, the hall behind, nothing at all
	override bool IsLockTargetOnUse()
	{
		return false;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		return DFB_Door.ToClose(player) != null;
	}

	override void OnExecuteServer(ActionData action_data)
	{
		DFB_Door door = DFB_Door.ToClose(action_data.m_Player);
		if (door)
			door.CloseDoor(0);
	}
}

//! our doors have their own close action, one entry in the list is enough
modded class ActionCloseDoors
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (target)
		{
			DFB_Door door = DFB_Door.Cast(target.GetObject());
			if (door && !DFB_TramDoor.Cast(door))
				return false;
		}
		return super.ActionCondition(player, target, item);
	}
}

class ActionDFBInsertCB extends ActionContinuousBaseCB
{
	override void CreateActionComponent()
	{
		m_ActionData.m_ActionComponent = new CAContinuousTime(3);
	}
}

//! put the quest part in your hands into the machine you look at
class ActionDFBInsert extends ActionContinuousBase
{
	void ActionDFBInsert()
	{
		m_CallbackClass = ActionDFBInsertCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_INTERACT;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_CROUCH | DayZPlayerConstants.STANCEMASK_ERECT;
		m_FullBody = true;
		m_SpecialtyWeight = UASoftSkillsWeight.PRECISE_LOW;
		m_Text = "Insert";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTCursor(UAMaxDistances.REPAIR);
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		DFB_Station st = DFB_Station.Cast(target.GetObject());
		return st && item && st.InsertText(player, item) != "";
	}

	override void OnActionInfoUpdate(PlayerBase player, ActionTarget target, ItemBase item)
	{
		DFB_Station st = DFB_Station.Cast(target.GetObject());
		if (st && item)
			m_Text = st.InsertText(player, item);
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		DFB_Station st = DFB_Station.Cast(action_data.m_Target.GetObject());
		if (!st || !action_data.m_MainItem || !DFB_Core.Get())
			return;
		if (st.InsertText(action_data.m_Player, action_data.m_MainItem) == "")
			return;
		if (DFB_Core.Get().OnInsert(st, action_data.m_Player, action_data.m_MainItem))
			action_data.m_MainItem.Delete();
	}
}

class ActionDFBSampleCB extends ActionContinuousBaseCB
{
	override void CreateActionComponent()
	{
		m_ActionData.m_ActionComponent = new CAContinuousTime(5);
	}
}

//! fill the vial from a dead infected
class ActionDFBSample extends ActionContinuousBase
{
	void ActionDFBSample()
	{
		m_CallbackClass = ActionDFBSampleCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_INTERACT;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_CROUCH;
		m_FullBody = true;
		m_SpecialtyWeight = UASoftSkillsWeight.PRECISE_LOW;
		m_Text = "Draw a tissue sample";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTCursorNoRuinCheck();
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		ZombieBase z = ZombieBase.Cast(target.GetObject());
		return z && !z.IsAlive();
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		if (!action_data.m_MainItem)
			return;
		action_data.m_MainItem.Delete();
		g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DFB_Util.GiveOrDrop, 250, false, action_data.m_Player, "DFB_SampleVialFull");
	}
}

class ActionDFBRepairCB extends ActionContinuousBaseCB
{
	override void CreateActionComponent()
	{
		m_ActionData.m_ActionComponent = new CAContinuousTime(8);
	}
}

//! wrench or hammer on a damaged generator or door
class ActionDFBRepair extends ActionContinuousBase
{
	void ActionDFBRepair()
	{
		m_CallbackClass = ActionDFBRepairCB;
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONFB_INTERACT;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_CROUCH | DayZPlayerConstants.STANCEMASK_ERECT;
		m_FullBody = true;
		m_SpecialtyWeight = UASoftSkillsWeight.ROUGH_LOW;
		m_Text = "#repair";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTCursor(UAMaxDistances.REPAIR);
	}

	protected bool NeedsRepair(Object obj)
	{
		DFB_GeneratorBase gen = DFB_GeneratorBase.Cast(obj);
		if (gen)
			return gen.GetState() != DFB_StationState.IDLE && gen.GetPercent() < 100;
		DFB_Breach hole = DFB_Breach.Cast(obj);
		if (hole)
			return hole.GetState() == DFB_StationState.BUSY;
		DFB_Door door = DFB_Door.Cast(obj);
		return door && door.IsDamaged();
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		return NeedsRepair(target.GetObject());
	}

	override void OnFinishProgressServer(ActionData action_data)
	{
		Object obj = action_data.m_Target.GetObject();
		if (!NeedsRepair(obj) || !DFB_Core.Get())
			return;
		DFB_Core.Get().OnRepaired(obj);
		MiscGameplayFunctions.DealAbsoluteDmg(action_data.m_MainItem, 4);
	}
}

modded class ActionConstructor
{
	override void RegisterActions(TTypenameArray actions)
	{
		super.RegisterActions(actions);
		actions.Insert(ActionDFBUse);
		actions.Insert(ActionDFBRevive);
		actions.Insert(ActionDFBInject);
		actions.Insert(ActionDFBMagFromBox);
		actions.Insert(ActionDFBBoxToMag);
		actions.Insert(ActionDFBCloseDoor);
		actions.Insert(ActionDFBInsert);
		actions.Insert(ActionDFBSample);
		actions.Insert(ActionDFBRepair);
	}
}
