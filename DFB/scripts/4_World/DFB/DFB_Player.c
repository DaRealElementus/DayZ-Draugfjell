modded class PlayerBase
{
	override void SetActions(out TInputActionMap InputActionMap)
	{
		super.SetActions(InputActionMap);
		AddAction(ActionDFBUse, InputActionMap);
		AddAction(ActionDFBCloseDoor, InputActionMap);
	}

	override void EEKilled(Object killer)
	{
		if (g_Game.IsServer() && DFB_Core.Get())
			DFB_Core.Get().OnPlayerDied(this);
		super.EEKilled(killer);
	}

	override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
	{
		super.OnRPC(sender, rpc_type, ctx);
		if (rpc_type == DFB_Const.RPC_CHAT && g_Game.IsServer())
		{
			// only the owner of this character may talk for it
			if (!sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId())
				return;
			Param1<string> chat = new Param1<string>("");
			if (ctx.Read(chat) && DFB_Core.Get())
				DFB_Core.Get().OnChat(this, chat.param1);
			return;
		}
		if (rpc_type == DFB_Const.RPC_CUE && !g_Game.IsDedicatedServer())
		{
			Param2<int, vector> cue = new Param2<int, vector>(0, vector.Zero);
			if (ctx.Read(cue))
				DFB_Cue.Play(this, cue.param1, cue.param2);
			return;
		}
		if (rpc_type == DFB_Const.RPC_DARK && !g_Game.IsDedicatedServer())
		{
			Param1<float> dark = new Param1<float>(-1);
			if (ctx.Read(dark) && IsControlledPlayer() && GetUndergroundHandler())
				GetUndergroundHandler().DfbDark(dark.param1);
			return;
		}
		if (rpc_type == DFB_Const.RPC_GAS && !g_Game.IsDedicatedServer())
		{
			Param1<bool> gas = new Param1<bool>(false);
			if (ctx.Read(gas))
				SetContaminatedEffectEx(gas.param1, PPERequesterBank.REQ_CONTAMINATEDAREA);
		}
	}
}

modded class Weapon_Base
{
	override void EEFired(int muzzleType, int mode, string ammoType)
	{
		super.EEFired(muzzleType, mode, ammoType);
		if (!g_Game.IsServer() || !DFB_Core.Get())
			return;
		PlayerBase shooter = PlayerBase.Cast(GetHierarchyRootPlayer());
		if (shooter)
			DFB_Core.Get().OnShot(shooter, GetAttachedSuppressor() != null);
	}
}

// military clothing stops scratches: a zombie hit on a covered body part may not open a wound
modded class BleedingSourcesManagerServer
{
	override void ProcessHit(float damage, EntityAI source, int component, string zone, string ammo, vector modelPos)
	{
		if (source && source.IsZombie() && DfbCovered(zone))
			return;
		super.ProcessHit(damage, source, component, zone, ammo, modelPos);
	}

	protected bool DfbCovered(string zone)
	{
		array<string> slots = new array<string>;
		switch (zone)
		{
			case "Head":
			case "Brain":
				slots.Insert("Headgear");
				break;
			case "Torso":
				slots.Insert("Vest");
				slots.Insert("Body");
				break;
			case "LeftArm":
			case "RightArm":
				slots.Insert("Body");
				break;
			case "LeftHand":
			case "RightHand":
				slots.Insert("Gloves");
				break;
			case "LeftLeg":
			case "RightLeg":
				slots.Insert("Legs");
				break;
			case "LeftFoot":
			case "RightFoot":
				slots.Insert("Feet");
				break;
		}
		foreach (string slot : slots)
		{
			EntityAI worn = m_Player.FindAttachmentBySlotName(slot);
			if (!worn || worn.IsRuined())
				continue;
			if (Math.RandomFloat01() < DFB_Config.Get().ProtectionFor(worn.GetType()))
				return true;
		}
		return false;
	}
}
