modded class MissionServer
{
	protected bool m_DfbFresh;

	override void OnInit()
	{
		super.OnInit();
		DFB_Core.Start();
	}

	override void OnMissionFinish()
	{
		DFB_Core.Stop();
		super.OnMissionFinish();
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		if (DFB_Core.Get())
			DFB_Core.Get().Update(timeslice);
	}

	override PlayerBase OnClientNewEvent(PlayerIdentity identity, vector pos, ParamsReadContext ctx)
	{
		vector place = pos;
		if (DFB_Core.Get())
			place = DFB_Core.Get().SpawnPosition(identity);
		PlayerBase player = super.OnClientNewEvent(identity, place, ctx);
		m_DfbFresh = player != null;
		if (player)
			player.SetPosition(place);
		return player;
	}

	// runs right after OnClientNewEvent for new characters, and on its own for characters from the database
	override void InvokeOnConnect(PlayerBase player, PlayerIdentity identity)
	{
		super.InvokeOnConnect(player, identity);
		bool fresh = m_DfbFresh;
		m_DfbFresh = false;
		if (!player || !DFB_Core.Get())
			return;
		if (fresh)
			DFB_Core.Get().OnNewCharacter(player);
		else
			DFB_Core.Get().OnReturning(player);
	}

	// the faint light DayZ puts around every player at night would spoil the dark
	override void ControlPersonalLight(PlayerBase player)
	{
		if (player && player.GetIdentity())
			g_Game.RPCSingleParam(player, ERPCs.RPC_TOGGLE_PERSONAL_LIGHT, new Param1<bool>(false), true, player.GetIdentity());
	}
}
