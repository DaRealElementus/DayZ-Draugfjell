// The Night Eye, dose 3: the syringe here, the view itself in DFB_EyeHud.c. And the papers on the walls, client side.
class DFB_NightEye extends Inventory_Base
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBNightEye);
	}
}

class ActionDFBNightEye extends ActionInjectSelf
{
	void ActionDFBNightEye()
	{
		m_Text = "Inject the Night Eye";
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (g_Game.IsDedicatedServer())
			return DFB_Core.Get() && !DFB_Core.Get().m_Team.HasEye(player);
		return (DFB_Body.s_Flags & DFB_Body.EYE) == 0;
	}

	override void ApplyModifiers(ActionData action_data)
	{
		if (DFB_Core.Get())
			DFB_Core.Get().m_Team.GiveEye(action_data.m_Player);
	}
}

//! client: the file that is open
class DFB_Paper
{
	static int s_File = -1;
	static bool s_New;
	static vector s_At;
	static ref array<string> s_Names = new array<string>;

	//! server
	static void Send(PlayerBase reader, int file, array<string> names)
	{
		if (!reader || !reader.GetIdentity())
			return;
		int count = names.Count();
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(file);
		rpc.Write(count);
		foreach (string name : names)
			rpc.Write(name);
		rpc.Send(reader, DFB_Const.RPC_DOSSIER, true, reader.GetIdentity());
	}

	static void Read(PlayerBase me, ParamsReadContext ctx)
	{
		int file;
		int count;
		if (!ctx.Read(file) || !ctx.Read(count))
			return;
		s_Names.Clear();
		for (int i = 0; i < count; i++)
		{
			string name;
			if (!ctx.Read(name))
				return;
			s_Names.Insert(name);
		}
		s_File = file;
		s_New = true;
		s_At = me.GetPosition();
		DFB_Link.Beep(me, "DFB_Paper_SoundSet");
	}
}
