// The Night Eye: a key opens it, 45 seconds of standing still or 25 of walking, then it has to rest. Light in it hurts. The picture is in DFB_Scratch.c.
// And the paper somebody is reading.
class DFB_EyeHud
{
	static const float SECONDS = 45;	// standing still
	static const float WALKING = 1.8;	// moving strains it this much more
	static const float REST = 45;		// from empty to full
	static const float LOCKED = 4;		// closed for so long after it was blinded

	protected bool m_On;
	protected float m_Left = 1;			// 0 to 1
	protected float m_Lock;
	protected float m_White;
	protected Widget m_Panel;

	protected ref Widget m_Page;
	protected ref array<TextWidget> m_Lines = new array<TextWidget>;
	protected float m_OpenFor;

	void ~DFB_EyeHud()
	{
		Close();
		if (m_Page)
			m_Page.Unlink();
	}

	float Left()
	{
		return m_Left;
	}

	bool IsOn()
	{
		return m_On;
	}

	bool Shows()
	{
		return m_On || m_Left < 0.99;
	}

	protected PPERequesterBase View()
	{
		return PPERequesterBank.GetRequester(DFB_EyeView);
	}

	protected void Open(PlayerBase player)
	{
		m_On = true;
		DFB_Scratch.s_Open = true;
		View().Start();
		DFB_Link.Beep(player, "DFB_Eyeon_SoundSet");
	}

	protected void Close()
	{
		if (!m_On)
			return;
		m_On = false;
		DFB_Scratch.s_Open = false;
		if (g_Game && View())
			View().Stop();
	}

	protected void Blind(PlayerBase player)
	{
		Close();
		m_White = 1;
		m_Lock = LOCKED;
		DFB_Link.Beep(player, "DFB_Eyeoff_SoundSet");
	}

	void Update(PlayerBase player, float dt, Widget panel)
	{
		m_Panel = panel;
		int flags = DFB_Body.s_Flags;
		bool able = player && player.IsAlive() && !player.IsUnconscious() && (flags & DFB_Body.EYE) != 0 && (flags & DFB_Body.FILM) == 0 && !DFB_Link.s_Down;
		m_Lock -= dt;
		if (!able)
			Close();
		else if (Key())
		{
			if (m_On)
			{
				Close();
				DFB_Link.Beep(player, "DFB_Eyeoff_SoundSet");
			}
			else if (m_Lock <= 0 && m_Left > 0.15 && !player.IsNVGLowered())
				Open(player);
			else
				DFB_Link.Beep(player, "DFB_Eyeoff_SoundSet");
		}
		if (m_On)
		{
			float strain = 1;
			if (DFB_Scratch.s_Speed > 0.45)
				strain = WALKING;
			m_Left -= strain * dt / SECONDS;
			if ((flags & DFB_Body.LIT) != 0 || g_Game.GetTickTime() - DFB_Body.s_FlashAt < 0.2)
				Blind(player);
			else if (m_Left <= 0 || player.IsNVGLowered())
			{
				m_Left = Math.Max(m_Left, 0);
				Close();
				DFB_Link.Beep(player, "DFB_Eyeoff_SoundSet");
			}
		}
		else
			m_Left = Math.Min(1, m_Left + dt / REST);
		if (m_Panel)
		{
			m_Panel.Show(m_White > 0.02);
			m_Panel.SetAlpha(Math.Clamp(m_White, 0, 1) * 0.95);
		}
		m_White -= dt * 0.55;
		Reading(player, dt);
	}

	protected bool Key()
	{
		if (g_Game.GetUIManager().GetMenu())
			return false;
		UAInput key = GetUApi().GetInputByName("UADfbEye");
		return key && key.LocalPress();
	}

	// ------------------------------------------------------------------ paper
	protected void Reading(PlayerBase player, float dt)
	{
		if (DFB_Paper.s_File < 0)
			return;
		if (DFB_Paper.s_New)
		{
			DFB_Paper.s_New = false;
			m_OpenFor = 0;
			if (!Unfold())
			{
				DFB_Paper.s_File = -1;
				return;
			}
		}
		m_OpenFor += dt;
		bool done = !player || !player.IsAlive() || g_Game.GetUIManager().GetMenu();
		if (!done && vector.Distance(player.GetPosition(), DFB_Paper.s_At) > 1.5)
			done = true;
		UAInput use = GetUApi().GetInputByName("UAAction");
		if (use && use.LocalPress() && m_OpenFor > 0.7)
			done = true;
		if (!done)
			return;
		DFB_Paper.s_File = -1;
		if (m_Page)
			m_Page.Show(false);
	}

	protected bool Unfold()
	{
		if (!m_Page)
		{
			m_Page = g_Game.GetWorkspace().CreateWidgets("DFB/scripts/gui/dfb_file.layout");
			if (!m_Page)
				return false;
			for (int i = 0; i < DFB_Files.LINES; i++)
				m_Lines.Insert(TextWidget.Cast(m_Page.FindAnyWidget("DfbLine" + i.ToString())));
		}
		array<string> text = new array<string>;
		DFB_Files.Page(DFB_Paper.s_File, DFB_Paper.s_Names, text);
		foreach (int n, TextWidget line : m_Lines)
		{
			if (!line)
				continue;
			string words = "";
			if (n < text.Count())
				words = text.Get(n);
			line.SetText(words);
		}
		m_Page.Show(true);
		return true;
	}
}
