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
	protected ref DFB_Under m_DfbWater;
	protected ref DFB_LinkHud m_DfbLink;
	protected ref DFB_EyeHud m_DfbEye;
	protected Widget m_DfbStrain;
	protected Widget m_DfbStrainBack;
	protected Widget m_DfbWhite;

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
		DfbUnderwater(player, timeslice);
		if (!m_DfbEye)
			m_DfbEye = new DFB_EyeHud();
		m_DfbEye.Update(player, timeslice, m_DfbWhite);
		DfbDraw();
		if (!m_DfbLink)
			m_DfbLink = new DFB_LinkHud();
		m_DfbLink.Update(player, timeslice);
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

	protected void DfbUnderwater(PlayerBase player, float timeslice)
	{
		if (!m_DfbWater)
			m_DfbWater = new DFB_Under();
		bool under = player && player.IsAlive() && (DFB_Body.s_Flags & DFB_Body.DEEP) != 0;
		if (under && !m_DfbWater.IsOn())
			m_DfbWater.Start(player);
		else if (!under && m_DfbWater.IsOn())
			m_DfbWater.Stop(player);
		m_DfbWater.Update(player, timeslice);
	}

	//! logged out under water: the menu must not stay quiet
	override void OnMissionFinish()
	{
		if (m_DfbWater)
			m_DfbWater.Stop(null);
		DFB_TramShow.Stop();
		m_DfbLink = null;
		m_DfbEye = null;
		DFB_Paper.s_File = -1;
		DFB_Link.Forget();
		super.OnMissionFinish();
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
			m_DfbStrain = m_DfbRoot.FindAnyWidget("DfbStrain");
			m_DfbStrainBack = m_DfbRoot.FindAnyWidget("DfbStrainBack");
			m_DfbWhite = m_DfbRoot.FindAnyWidget("DfbWhite");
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
			DfbBar(m_DfbStrain, m_DfbStrainBack, false, 0);
			if (m_DfbNote)
				m_DfbNote.Show(false);
			return;
		}
		DfbBar(m_DfbLung, m_DfbLungBack, holding || DFB_Body.s_Lung < 0.99, DFB_Body.s_Lung);
		DfbBar(m_DfbAir, m_DfbAirBack, deep && (flags & DFB_Body.TANK) != 0, DFB_Body.s_Air / 100);
		DfbBar(m_DfbStrain, m_DfbStrainBack, m_DfbEye.Shows() && (flags & DFB_Body.EYE) != 0, m_DfbEye.Left());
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
