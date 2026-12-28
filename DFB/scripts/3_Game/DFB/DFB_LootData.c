class DFB_LootEntry
{
	string item;
	float weight;
	ref array<string> attachments;
	string magazine;
	ref array<string> extras;

	static DFB_LootEntry Make(string type, float w, string mag = "", TStringArray att = null, TStringArray more = null)
	{
		DFB_LootEntry e = new DFB_LootEntry();
		e.item = type;
		e.weight = w;
		e.magazine = mag;
		e.attachments = new array<string>;
		e.extras = new array<string>;
		if (att)
			e.attachments.Copy(att);
		if (more)
			e.extras.Copy(more);
		return e;
	}
}

class DFB_LootTier
{
	int tier;
	ref array<ref DFB_LootEntry> entries = new array<ref DFB_LootEntry>;

	void Add(string type, float w)
	{
		entries.Insert(DFB_LootEntry.Make(type, w));
	}

	void AddAll(TStringArray types, float w)
	{
		foreach (string t : types)
			entries.Insert(DFB_LootEntry.Make(t, w / types.Count()));
	}

	void Gun(string type, float w, string mag, TStringArray att, TStringArray more)
	{
		entries.Insert(DFB_LootEntry.Make(type, w, mag, att, more));
	}

	DFB_LootEntry Roll()
	{
		float total = 0;
		foreach (DFB_LootEntry e : entries)
			total += e.weight;
		float r = Math.RandomFloat(0, total);
		foreach (DFB_LootEntry f : entries)
		{
			r -= f.weight;
			if (r <= 0)
				return f;
		}
		return null;
	}
}

class DFB_LootData
{
	ref array<ref DFB_LootTier> tiers;

	static ref DFB_LootData s_Instance;

	DFB_LootTier Tier(int t)
	{
		foreach (DFB_LootTier lt : tiers)
		{
			if (lt.tier == t)
				return lt;
		}
		return null;
	}

	static DFB_LootData Get()
	{
		if (s_Instance)
			return s_Instance;
		string err;
		s_Instance = new DFB_LootData();
		if (FileExist(DFB_Const.FILE_LOOT))
		{
			if (JsonFileLoader<DFB_LootData>.LoadFile(DFB_Const.FILE_LOOT, s_Instance, err) && s_Instance.tiers && s_Instance.tiers.Count() > 0)
			{
				// files from before the garrison was built
				if (!s_Instance.Tier(5))
				{
					s_Instance.Garrison();
					JsonFileLoader<DFB_LootData>.SaveFile(DFB_Const.FILE_LOOT, s_Instance, err);
				}
				return s_Instance;
			}
			ErrorEx("[DFB] loot.json could not be read, using defaults: " + err);
			s_Instance = new DFB_LootData();
			s_Instance.Defaults();
			return s_Instance;
		}
		s_Instance.Defaults();
		JsonFileLoader<DFB_LootData>.SaveFile(DFB_Const.FILE_LOOT, s_Instance, err);
		return s_Instance;
	}

	//! water, food, light and repair items that every room can hold
	protected void Survival(DFB_LootTier t, float scale)
	{
		t.Add("WaterBottle", 18 * scale);
		t.Add("Canteen", 5 * scale);
		t.AddAll({"TacticalBaconCan", "BakedBeansCan", "PeachesCan", "SpaghettiCan", "SardinesCan", "TunaCan"}, 12 * scale);
		t.Add("Battery9V", 8 * scale);
		t.AddAll({"Chemlight_White", "Chemlight_Green", "Chemlight_Red", "Chemlight_Blue", "Chemlight_Yellow"}, 9 * scale);
		t.Add("Flashlight", 3 * scale);
		t.Add("PersonalRadio", 1.5 * scale);
		t.Add("Roadflare", 3 * scale);
		t.Add("Rag", 3 * scale);
		t.Add("WoodenStick", 3 * scale);
		t.Add("Matchbox", 2.5 * scale);
		t.Add("Firewood", 1.5 * scale);
		t.Add("BandageDressing", 5 * scale);
	}

	void Defaults()
	{
		tiers = new array<ref DFB_LootTier>;
		// tier 1: living and working areas - pistols
		DFB_LootTier a = new DFB_LootTier();
		a.tier = 1;
		Survival(a, 1);
		a.AddAll({"AmmoBox_9x19_25rnd", "AmmoBox_45ACP_25rnd", "AmmoBox_380_35rnd"}, 14);
		a.Gun("MakarovIJ70", 2, "Mag_IJ70_8Rnd", null, {"Mag_IJ70_8Rnd"});
		a.Gun("CZ75", 2, "Mag_CZ75_15Rnd", null, {"Mag_CZ75_15Rnd"});
		a.Gun("FNX45", 1.5, "Mag_FNX45_15Rnd", null, {"Mag_FNX45_15Rnd"});
		a.Gun("Glock19", 1.5, "Mag_Glock_15Rnd", null, {"Mag_Glock_15Rnd"});
		a.Gun("Colt1911", 1.5, "Mag_1911_7Rnd", null, {"Mag_1911_7Rnd"});
		a.Gun("CZ61", 1.2, "Mag_CZ61_20Rnd", null, {"Mag_CZ61_20Rnd"});
		a.AddAll({"Wrench", "PipeWrench", "Hammer", "LugWrench"}, 5);
		a.Add("CanOpener", 1);
		tiers.Insert(a);

		// tier 2: security and storage - automatic SMGs, bulk supplies
		DFB_LootTier b = new DFB_LootTier();
		b.tier = 2;
		Survival(b, 0.9);
		b.AddAll({"AmmoBox_9x19_25rnd", "AmmoBox_45ACP_25rnd", "AmmoBox_545x39_20Rnd"}, 18);
		b.Gun("MP5K", 2.5, "Mag_MP5_30Rnd", {"MP5_PlasticHndgrd", "MP5k_StockBttstck"}, {"Mag_MP5_30Rnd"});
		b.Gun("UMP45", 2.5, "Mag_UMP_25Rnd", null, {"Mag_UMP_25Rnd"});
		b.Gun("PP19", 2, "Mag_PP19_64Rnd", {"PP19_Bttstck"}, null);
		b.Gun("AKS74U", 1.5, "Mag_AK74_30Rnd", {"AKS74U_Bttstck"}, {"Mag_AK74_30Rnd"});
		b.AddAll({"Mich2001Helmet", "GorkaEJacket_Autumn", "GorkaPants_Autumn", "OMNOGloves_Gray", "CombatBoots_Black", "PlateCarrierVest"}, 6);
		b.AddAll({"Wrench", "PipeWrench", "LugWrench"}, 3);
		b.Add("Headtorch_Grey", 1.5);
		b.Add("PortableGasLamp", 1);
		tiers.Insert(b);

		// tier 3: armory - assault rifles and top military clothing
		DFB_LootTier c = new DFB_LootTier();
		c.tier = 3;
		Survival(c, 0.35);
		c.AddAll({"AmmoBox_556x45_20Rnd", "AmmoBox_762x39_20Rnd", "AmmoBox_545x39_20Rnd", "AmmoBox_308Win_20Rnd"}, 26);
		Rifles(c, 1);
		Armour(c, 1);
		tiers.Insert(c);

		// tier 4: labs - rifles, medical, gas gear
		DFB_LootTier d = new DFB_LootTier();
		d.tier = 4;
		Survival(d, 0.5);
		d.AddAll({"AmmoBox_556x45_20Rnd", "AmmoBox_762x39_20Rnd", "AmmoBox_308Win_20Rnd"}, 16);
		Rifles(d, 0.6);
		Armour(d, 0.5);
		d.AddAll({"Epinephrine", "SalineBagIV", "TetracyclineAntibiotics", "CharcoalTablets", "ChelatingTablets"}, 8);
		d.Add("GasMask_Filter", 5);
		tiers.Insert(d);
		Garrison();
	}

	//! tier 5: the soldiers' own rooms - rifles, night vision, explosives, things that keep a gun quiet
	void Garrison()
	{
		DFB_LootTier g = new DFB_LootTier();
		g.tier = 5;
		Survival(g, 0.35);
		g.AddAll({"AmmoBox_556x45_20Rnd", "AmmoBox_762x39_20Rnd", "AmmoBox_545x39_20Rnd", "AmmoBox_9x19_25rnd", "AmmoBox_45ACP_25rnd"}, 24);
		Rifles(g, 0.7);
		Armour(g, 0.8);
		g.Gun("MP5K", 2, "Mag_MP5_30Rnd", {"MP5_PlasticHndgrd", "MP5k_StockBttstck", "PistolSuppressor"}, {"Mag_MP5_30Rnd"});
		g.Gun("UMP45", 2, "Mag_UMP_25Rnd", {"PistolSuppressor"}, {"Mag_UMP_25Rnd"});
		g.AddAll({"M4_Suppressor", "AK_Suppressor", "PistolSuppressor"}, 6);
		g.Gun("NVGoggles", 2, "", {"Battery9V"}, {"NVGHeadstrap"});
		g.AddAll({"M67Grenade", "RGD5Grenade", "FlashGrenade", "M18SmokeGrenade_White"}, 4);
		g.AddAll({"CombatKnife", "M9A1_Bayonet", "FieldShovel"}, 2);
		g.Add("PersonalRadio", 3);
		g.Add("ClaymoreMine", 0.6);
		tiers.Insert(g);
	}

	protected void Rifles(DFB_LootTier t, float s)
	{
		t.Gun("M4A1", 4 * s, "Mag_STANAG_30Rnd", {"M4_RISHndgrd", "M4_OEBttstck", "BUISOptic"}, {"Mag_STANAG_30Rnd", "Mag_STANAG_60Rnd"});
		t.Gun("AKM", 4 * s, "Mag_AKM_30Rnd", {"AK_PlasticBttstck", "AK_PlasticHndgrd"}, {"Mag_AKM_30Rnd", "Mag_AKM_Drum75Rnd"});
		t.Gun("AK74", 3 * s, "Mag_AK74_30Rnd", {"AK74_WoodBttstck", "AK74_Hndgrd"}, {"Mag_AK74_30Rnd"});
		t.Gun("AK101", 3 * s, "Mag_AK101_30Rnd", {"AK_PlasticBttstck", "AK_PlasticHndgrd"}, {"Mag_AK101_30Rnd"});
		t.Gun("Aug", 2.5 * s, "Mag_Aug_30Rnd", null, {"Mag_Aug_30Rnd"});
		t.Gun("FAMAS", 2.5 * s, "Mag_FAMAS_25Rnd", null, {"Mag_FAMAS_25Rnd"});
		t.Gun("FAL", 2.5 * s, "Mag_FAL_20Rnd", {"Fal_OeBttstck"}, {"Mag_FAL_20Rnd"});
	}

	protected void Armour(DFB_LootTier t, float s)
	{
		t.AddAll({"PlateCarrierVest", "PlateCarrierVest_Black", "PlateCarrierPouches", "PlateCarrierHolster"}, 7 * s);
		t.AddAll({"Mich2001Helmet", "BallisticHelmet_Black", "GorkaHelmet"}, 5 * s);
		t.AddAll({"GorkaEJacket_Autumn", "GorkaEJacket_Flat", "USMCJacket_Woodland"}, 5 * s);
		t.AddAll({"GorkaPants_Autumn", "GorkaPants_Flat", "USMCPants_Woodland"}, 5 * s);
		t.AddAll({"OMNOGloves_Gray", "TacticalGloves_Black"}, 4 * s);
		t.AddAll({"CombatBoots_Black", "MilitaryBoots_Black"}, 4 * s);
		t.AddAll({"AssaultBag_Black", "CoyoteBag_Green"}, 3 * s);
	}
}
