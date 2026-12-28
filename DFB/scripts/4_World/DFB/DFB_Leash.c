// The Leash: the one thing the subjects of Project Draug still listen to. There is one, the colonel carries it, and it has eight charges.
class DFB_Leash extends Inventory_Base
{
	static const float REACH = 35;
	static const float CROWD_SECONDS = 30;
	static const float MUTANT_SECONDS = 15;
	static const float STUN_SECONDS = 5;
	static const float JAM_SECONDS = 20;

	protected float m_NextShot;		// server
	static ref array<DFB_Leash> s_All = new array<DFB_Leash>;

	void DFB_Leash()
	{
		s_All.Insert(this);
	}

	void ~DFB_Leash()
	{
		if (s_All)
			s_All.RemoveItem(this);
	}

	//! server: a new game starts with a new one, on the colonel's back
	static void DeleteAll()
	{
		array<DFB_Leash> old = new array<DFB_Leash>;
		foreach (DFB_Leash device : s_All)
			old.Insert(device);
		foreach (DFB_Leash gone : old)
		{
			if (gone)
				g_Game.ObjectDelete(gone);
		}
	}

	int Charges()
	{
		return Math.Round(GetQuantity());
	}

	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionDFBLeash);
	}

	//! server: everything in the implant is noise for a while
	static void Jam(PlayerBase p)
	{
		p.m_DfbJamUntil = g_Game.GetTickTime() + JAM_SECONDS;
		if (DFB_Core.Get().m_Team.HasImplant(p))
			DFB_Util.Tell(p, "The implant screams. Everything in it is noise.");
	}

	//! server: at whatever stands closest to the middle of where the holder faces
	void Fire(PlayerBase user)
	{
		DFB_Core core = DFB_Core.Get();
		float now = g_Game.GetTickTime();
		if (!core || !user || now < m_NextShot)
			return;
		m_NextShot = now + 1.5;
		int left = Charges();
		if (left < 1)
		{
			DFB_Util.Tell(user, "It clicks. There is nothing left in it.");
			return;
		}
		if (core.m_Bunker.AreaAt(user.GetPosition()) < 0)
		{
			DFB_Util.Tell(user, "Nothing down here listens to it. Out there even less.");
			return;
		}
		DFB_Brain target = null;
		PlayerBase man = null;
		float best = 1000;
		vector look = MiscGameplayFunctions.GetHeadingVector(user);
		vector eye = user.GetPosition() + "0 1.4 0";
		foreach (DFB_Brain b : core.m_Director.m_Brains)
		{
			if (!b || !b.m_Z || !b.m_Z.IsAlive() || b.Leashed())
				continue;
			float off = Off(eye, look, b.m_Z.GetPosition() + "0 1.2 0", user);
			if (off < best)
			{
				best = off;
				target = b;
			}
		}
		foreach (PlayerBase p : core.m_All)
		{
			if (!p || p == user || !p.IsAlive() || p.DfbSpared())
				continue;
			float aside = Off(eye, look, DFB_Colonel.Chest(p), user);
			if (aside < best)
			{
				best = aside;
				man = p;
				target = null;
			}
		}
		if (!target && !man)
		{
			// a charge is too dear to be fired at a wall
			DFB_Util.Tell(user, "Nothing in front of it that listens. " + left.ToString() + " charges left.");
			return;
		}
		left--;
		SetQuantity(left, false);
		core.VoiceAt(DFB_Cue.LEASH, eye + look * 0.6, 110);
		core.m_Director.Noise(user, 18);
		string what = "";
		if (man)
			Jam(man);
		else
			what = Bind(core, target, user);
		DFB_Util.Tell(user, what + "Charges left: " + left.ToString());
	}

	//! how far off the middle, in degrees, far things count a little more. 1000 = out of reach or behind something
	protected float Off(vector eye, vector look, vector at, PlayerBase user)
	{
		vector to = at - eye;
		float far = to.Length();
		if (far > REACH)
			return 1000;
		to[1] = 0;
		if (to.Length() < 0.3)
			return 0;
		float part = vector.Dot(to.Normalized(), look);
		float off = Math.Acos(Math.Clamp(part, -1, 1)) * Math.RAD2DEG;
		if (off > 14 || DFB_Util.LineBlocked(eye, at, user))
			return 1000;
		return off + far * 0.2;
	}

	protected string Bind(DFB_Core core, DFB_Brain target, PlayerBase user)
	{
		if (DFB_Hulk.Cast(target.m_Z))
		{
			target.m_Z.DfbHoldFor(true, STUN_SECONDS);
			return "It stops. It remembers something. ";
		}
		DFB_Shade shade = DFB_Shade.Cast(target.m_Z);
		if (shade)
		{
			shade.Enrage(user);
			return "It does NOT obey. ";
		}
		if (DFB_Mutant.Cast(target.m_Z))
		{
			target.Obey(user, MUTANT_SECONDS);
			return "It turns its head and waits. ";
		}
		target.Obey(user, CROWD_SECONDS);
		int more = 4;
		vector at = target.m_Z.GetPosition();
		foreach (DFB_Brain b : core.m_Director.m_Brains)
		{
			if (more <= 0)
				break;
			if (!b || !b.m_Z || !b.m_Z.IsAlive() || b.Leashed() || DFB_Mutant.Cast(b.m_Z) || b.m_Area != target.m_Area)
				continue;
			if (vector.Distance(b.m_Z.GetPosition(), at) > 6)
				continue;
			b.Obey(user, CROWD_SECONDS);
			more--;
		}
		return "They listen. ";
	}
}

class ActionDFBLeash extends ActionSingleUseBase
{
	void ActionDFBLeash()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_PRESS_TRIGGER;
		m_CommandUIDProne = DayZPlayerConstants.CMD_ACTIONFB_PRESS_TRIGGER;
		m_Text = "Give an order";
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINonRuined();
		m_ConditionTarget = new CCTNone();
	}

	override bool HasTarget()
	{
		return false;
	}

	override bool HasProneException()
	{
		return true;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		return DFB_Leash.Cast(item) != null;
	}

	override void OnExecuteServer(ActionData action_data)
	{
		super.OnExecuteServer(action_data);
		DFB_Leash device = DFB_Leash.Cast(action_data.m_MainItem);
		if (device)
			device.Fire(action_data.m_Player);
	}
}

//! client: whoever obeys carries a cold light, so that nobody shoots the wrong one
class DFB_TameLight extends PointLightBase
{
	void DFB_TameLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(3);
		SetBrightnessTo(1.6);
		SetAmbientColor(0.25, 0.55, 1);
		SetDiffuseColor(0.25, 0.55, 1);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetFadeOutTime(0.3);
	}
}

//! client: he takes aim. The red light is on for as long as that lasts
class DFB_AimLight extends PointLightBase
{
	void DFB_AimLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(4);
		SetBrightnessTo(3);
		SetAmbientColor(1, 0.08, 0.04);
		SetDiffuseColor(1, 0.08, 0.04);
		SetFlareVisible(false);
		SetCastShadow(false);
		SetLifetime(0.9);
	}
}
