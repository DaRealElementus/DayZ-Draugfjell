// The breath key, the two bars above the hotbar, and the view under water.
modded class MissionGameplay
{
	protected ref Widget m_DfbRoot;
	protected Widget m_DfbMurk;
	protected Widget m_DfbLung;
	protected Widget m_DfbLungBack;
	protected Widget m_DfbAir;
	protected Widget m_DfbAirBack;
	protected TextWidget m_DfbNote;
	protected bool m_DfbTried;
	protected bool m_DfbKey;
	protected float m_DfbKeyTimer;
	protected bool m_DfbUnder;
	protected EffectSound m_DfbLoop;

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
		if (!player || !player.IsAlive())
		{
			DFB_Body.s_Flags = 0;
			DFB_Body.s_Lung = 1;
			m_DfbKey = false;
		}
		else
			DfbKey(player, timeslice);
		DfbUnderwater(player);
		DfbDraw();
	}

	protected void DfbKey(PlayerBase player, float timeslice)
	{
		bool down = false;
		UAInput key = GetUApi().GetInputByName("UADfbBreath");
		if (key && !g_Game.GetUIManager().GetMenu())
			down = key.LocalValue() > 0;
		m_DfbKeyTimer -= timeslice;
		if (down == m_DfbKey && (!down || m_DfbKeyTimer > 0))
			return;
		m_DfbKey = down;
		m_DfbKeyTimer = 1;
		g_Game.RPCSingleParam(player, DFB_Const.RPC_BREATH, new Param1<bool>(down), true);
	}

	protected void DfbUnderwater(PlayerBase player)
	{
		bool under = (DFB_Body.s_Flags & DFB_Body.DEEP) != 0;
		if (under == m_DfbUnder)
			return;
		m_DfbUnder = under;
		PPERequesterBase view = PPERequesterBank.GetRequester(PPERequesterBank.REQ_DFBWATER);
		if (under)
		{
			if (view)
				view.Start();
			if (player)
			{
				EffectSound splash = SEffectManager.PlaySoundOnObject("DFB_CueSplash_SoundSet", player);
				if (splash)
					splash.SetAutodestroy(true);
				m_DfbLoop = SEffectManager.PlaySoundOnObject("DFB_CueUnder_SoundSet", player, 0.5, 0.5, true);
			}
			return;
		}
		if (view)
			view.Stop();
		if (m_DfbLoop)
		{
			m_DfbLoop.SetAutodestroy(true);
			m_DfbLoop.SoundStop();
			m_DfbLoop = null;
		}
	}

	protected void DfbBar(Widget bar, Widget back, bool show, float part)
	{
		if (!bar || !back)
			return;
		bar.Show(show);
		back.Show(show);
		if (show)
			bar.SetSize(0.12 * Math.Clamp(part, 0, 1), 0.008);
	}

	protected void DfbDraw()
	{
		if (!m_DfbRoot)
		{
			if (m_DfbTried)
				return;
			m_DfbTried = true;
			m_DfbRoot = g_Game.GetWorkspace().CreateWidgets("DFB/scripts/gui/dfb_hud.layout");
			if (!m_DfbRoot)
				return;
			m_DfbMurk = m_DfbRoot.FindAnyWidget("DfbMurk");
			m_DfbLung = m_DfbRoot.FindAnyWidget("DfbLung");
			m_DfbLungBack = m_DfbRoot.FindAnyWidget("DfbLungBack");
			m_DfbAir = m_DfbRoot.FindAnyWidget("DfbAir");
			m_DfbAirBack = m_DfbRoot.FindAnyWidget("DfbAirBack");
			m_DfbNote = TextWidget.Cast(m_DfbRoot.FindAnyWidget("DfbNote"));
		}
		int flags = DFB_Body.s_Flags;
		bool deep = (flags & DFB_Body.DEEP) != 0;
		bool holding = (flags & DFB_Body.HOLDING) != 0;
		if (m_DfbMurk)
			m_DfbMurk.Show(deep);
		// nothing of the mod on the screen while a trailer is shot
		if ((flags & DFB_Body.FILM) != 0)
		{
			DfbBar(m_DfbLung, m_DfbLungBack, false, 0);
			DfbBar(m_DfbAir, m_DfbAirBack, false, 0);
			if (m_DfbNote)
				m_DfbNote.Show(false);
			return;
		}
		DfbBar(m_DfbLung, m_DfbLungBack, holding || DFB_Body.s_Lung < 0.99, DFB_Body.s_Lung);
		DfbBar(m_DfbAir, m_DfbAirBack, deep && (flags & DFB_Body.TANK) != 0, DFB_Body.s_Air / 100);
		if (!m_DfbNote)
			return;
		string note = "";
		if (deep && !holding && DFB_Body.s_Air <= 0)
			note = "NO AIR";
		else if (holding)
		{
			note = "in the dark";
			if ((flags & DFB_Body.LIT) != 0)
				note = "in the light";
		}
		m_DfbNote.SetText(note);
		m_DfbNote.Show(note != "");
	}
}
