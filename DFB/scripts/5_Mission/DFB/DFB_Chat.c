// "!intro", "!quest" and "!bunker ..." go straight to the server and never show up in the chat
modded class ChatInputMenu
{
	override bool OnChange(Widget w, int x, int y, bool finished)
	{
		EditBoxWidget box = EditBoxWidget.Cast(w);
		if (finished && box)
		{
			string text = box.GetText();
			PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
			if (player && (text.IndexOf("!intro") == 0 || text.IndexOf("!quest") == 0 || text.IndexOf("!hint") == 0 || text.IndexOf("!bunker") == 0))
			{
				g_Game.RPCSingleParam(player, DFB_Const.RPC_CHAT, new Param1<string>(text), true);
				box.SetText("");
			}
		}
		return super.OnChange(w, x, y, finished);
	}
}
