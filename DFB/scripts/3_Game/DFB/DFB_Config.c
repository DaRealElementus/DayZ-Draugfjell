class DFB_Const
{
	static const string DIR = "$profile:DraugfjellBunker/";
	static const string FILE_ASKED = "$profile:DraugfjellBunker/not_admin.txt";
	static const string FILE_CONFIG = "$profile:DraugfjellBunker/config.json";
	static const string FILE_LOOT = "$profile:DraugfjellBunker/loot.json";
	static const string FILE_SITE = "$profile:DraugfjellBunker/site.json";
	static const string FILE_STATE = "$profile:DraugfjellBunker/state.json";
	static const string FILE_PLAYERS = "$profile:DraugfjellBunker/players.json";

	static const int RPC_CHAT = 91447201;
	static const int RPC_GAS = 91447202;
	static const int RPC_CUE = 91447203;
	static const int RPC_DARK = 91447204;
	static const int RPC_BODY = 91447205;
	static const int RPC_BREATH = 91447206;
	static const int RPC_BIGHIT = 91447207;
	static const int RPC_LINK = 91447208;
	static const int RPC_LINKASK = 91447209;
	static const int RPC_SONAR = 91447210;
	static const int RPC_DOSSIER = 91447211;
	static const int VERSION = 1;
}

class DFB_Protection
{
	string itemPrefix;
	float chance;

	void DFB_Protection(string p = "", float c = 0)
	{
		itemPrefix = p;
		chance = c;
	}
}

class DFB_Config
{
	int version = 14;
	ref array<string> adminSteamIds;

	// power
	int maxPoweredRooms = 3;
	float generatorHealth = 400;
	float doorHealth = 600;
	float zombieHitOnDoor = 10;
	float zombieHitOnGenerator = 8;
	float generatorRaidMinutes = 4;
	int generatorRaidSize = 4;

	// zombies
	int scriptedPathing = 1;
	float hallCrowd = 0.11;			// infected per square metre of corridor near players
	float roomCrowd = 0.05;			// the same for tunnels and the settlement's open rooms
	float startCrowd = 0.2;			// share of that crowd around the barracks, where players start: wide before the first power, close by later
	float openingCrowd = 0.5;		// share of it everywhere else until the first power is on
	int openingHunters = 3;			// until then no more than this many chase one player at a time, 0 = no limit
	float openingRefill = 6;		// until then a cleared stretch takes this many times longer to fill up again
	ref array<string> openingZombies;	// who walks the halls until then: no soldiers, no armour
	float crowdRange = 65;			// walking distance from a player inside which the bunker is populated
	float crowdRefillSeconds = 100;	// how long a cleared stretch takes to fill up again
	float roomPeaceMinutes = 15;	// a room whose infected are all dead stays empty this long, and after that for as long as a player is near. 0 = off
	int hunters = 6;				// after the opening: no more than this many come after one player at a time, 0 = no limit
	float fightQuietSeconds = 60;	// after a shot no new ones turn up for this long
	int maxBunkerZombies = 60;		// before crowdPerPlayer
	float crowdPerPlayer = 0.2;		// every living player in the bunker after the first adds this share: 1 player 100%, 2 players 120%. 0 = always 100%
	int maxBunkerZombiesEver = 120;	// server load: never more than this, however many players
	// a dead infected keeps its place in the crowd taken for this long, so killing them buys time
	float slotSecondsMin = 60;
	float slotSecondsMax = 120;
	int breachSlots = 4;			// how many one open rupture can have in the bunker at a time, before crowdPerPlayer. A plated one: a third
	float detectRange = 13;
	float gunshotRange = 35;
	float suppressedRange = 16;
	float hulkHealth = 12000;		// the Growth, for one player
	float bossPerPlayer = 0.75;		// the Growth, the Hulk and the colonel get this share of their health on top for every player after the first
	float protoHealth = 260;
	int protoPerValve = 4;
	// after the first power is on, this share of the crowd is something worse. 0 = none of them
	float mutantShare = 0.1;
	int maxRattlers = 3;
	int maxCrawlers = 3;
	int maxHulks = 1;				// from the labs on
	int maxStatics = 2;				// only while somebody has an implant
	float staticHealth = 300;
	float staticAngrySeconds = 20;	// how long it is after somebody whose sonar has hit it
	float rattlerHealth = 220;
	float crawlerHealth = 110;
	float bruteHealth = 4000;		// the Hulk
	ref array<string> hallZombies;
	ref array<string> outsideZombies;
	ref array<string> garrisonZombies;	// the soldiers' rooms
	int colonelBody = 1;			// 1 = a man who walks and aims like a player, 0 = an infected with a rifle, if the other one does not work
	string officerZombie = "ZmbM_usSoldier_Officer_Desert";	// the body for 0
	float officerHealth = 420;
	string colonelGun = "FAMAS";	// what he holds. It has no magazine when he drops it
	float colonelDamage = 9;		// health for every bullet that hits, a vest takes 40% off

	// stealth: in the dark the infected are as blind as the players
	int stealth = 1;
	float darkSight = 0.3;			// share of detectRange that is left without any light
	float breathSeconds = 25;		// how long one breath can be held while walking and under water. Standing still it lasts twice as long

	// voice chat: how far the infected hear it, in metres. 0 = they do not
	float whisperRange = 3;
	float talkRange = 10;
	float shoutRange = 25;
	float radioRange = 5;			// around everybody whose radio plays the voice
	float decoyRange = 18;			// around a radio that lies on the floor

	// diving
	float tankSeconds = 200;		// a full air tank. The straight way through the cave takes about 110 s
	float drownPerSecond = 12;
	float coldWaterPerSecond = 0.7;	// under water without a wetsuit
	int drownedZombies = 5;
	int swimPose = 0;				// 1 = try the game's swimming animation instead of walking on the bottom

	// quest
	float overrideSeconds = 75;
	float centrifugeSeconds = 45;
	float encoderSeconds = 30;
	float ventSeconds = 40;
	float hintMinutes = 8;				// this long without progress, and everybody is told again what comes next. 0 = never
	float breachWaveSeconds = 11;		// a rupture with free slots lets in two infected this often
	float radiationPerSecond = 1.3;		// right next to the canister; sick from 60, harm from 100
	float radiationBare = 6;			// times that without a radiation suit: harm after 13 s right next to it, 32 s at 3 m
	float radiationSuited = 0.25;		// times that in one: about 5 minutes with it in your hands
	float radiationFades = 0.4;			// sickness lost per second away from it
	float gasDamagePerSecond = 1.2;		// in the bunker after the crash, without a mask
	float resetMinutesAfterEscape = 45;
	int resetWhenEmpty = 0;

	// surface
	int gasOutside = 1;
	int fogOutside = 1;
	int outsideZombiesPerPlayer = 14;
	int outsideZombiesMax = 60;

	// tram
	float tramSpeed = 9;				// metres a second
	int tramPicture = 1;			// 0 = no moving tram and no tunnel going past the windows, in case it crashes somebody's game

	// intro
	int introEnabled = 1;
	float introForceDeathSeconds = 150;
	int introHordeSize = 28;
	float introGasSeconds = 90;		// gas creeps in at the latest now, sooner when nobody is left to fight

	// darkness: 0 is pitch black, 1 is normal light
	float bunkerEyeAccommodation = 0;
	float introEyeAccommodation = 0.5;

	// death: 0 = everything stays on the body, 1 = keep clothes, guns, ammo, quest items and keepItems, 2 = keep everything
	int keepGear = 1;
	ref array<string> keepItems;		// type names, or how they begin
	int downed = 1;					// 1 = whoever would die in the bunker goes down and waits for help, 0 = death as in plain DayZ
	int gameOver = 1;				// 1 = nobody left standing: the quest, the gear, everything starts over. 0 = then everybody dies and comes back as before
	float gameOverSeconds = 8;
	float reviveHealth = 35;

	// the implant
	// all of these are for a full charge. A tap: 90 degrees, 40% of the range, a third of the wait and the noise
	float sonarRange = 35;
	int implantBars = 1;			// exact bars over the icons for health, blood, warmth, water and food. 0 = none
	int sonarWalls = 2;				// it goes through this many walls, half charged through half of them. 0 = none
	float sonarWidth = 360;			// degrees around the player, 92 = only what is in front
	float sonarSeconds = 12;		// between two of them
	float sonarNoise = 14;			// infected this close hear it click. 0 = silent
	float pingSeconds = 20;

	// loot
	float lootRespawnMinutes = 25;
	float lootFillChance = 0.62;
	int infiniteAmmoBoxes = 1;
	float boxFillsMagazineTo = 0.25;	// an opened ammo box fills one carried magazine up to this share, never further. 0 = not at all
	ref array<ref DFB_Protection> scratchProtection;

	void SetDefaults()
	{
		if (!adminSteamIds)
			adminSteamIds = new array<string>;

		if (!hallZombies || hallZombies.Count() == 0)
			hallZombies = {"ZmbM_SoldierNormal", "ZmbM_usSoldier_normal_Woodland", "ZmbM_usSoldier_Heavy_Woodland", "ZmbM_PatrolNormal_Autumn", "ZmbM_HeavyIndustryWorker", "ZmbM_PatientSkinny", "ZmbF_DoctorSkinny", "ZmbM_DoctorFat", "ZmbM_NBC_Grey"};

		if (!keepItems || keepItems.Count() == 0)
			keepItems = {"AmmoBox", "Headtorch", "Flashlight", "Battery9V", "TLRLight", "UniversalLight", "Wrench", "PipeWrench", "LugWrench", "Hammer", "GasMask_Filter", "KitchenKnife", "SteakKnife", "HuntingKnife", "CombatKnife", "M9A1_Bayonet", "CanOpener", "NVG", "DFB_DiveTank", "PersonalRadio"};

		if (!garrisonZombies || garrisonZombies.Count() == 0)
			garrisonZombies = {"ZmbM_SoldierNormal", "ZmbM_SoldierNormal", "ZmbM_usSoldier_normal_Woodland", "ZmbM_usSoldier_normal_Desert", "ZmbM_usSoldier_Heavy_Woodland", "ZmbM_PatrolNormal_Autumn"};

		if (!openingZombies || openingZombies.Count() == 0)
			openingZombies = {"ZmbM_PatientSkinny", "ZmbF_PatientOld", "ZmbF_DoctorSkinny", "ZmbM_DoctorFat", "ZmbF_NurseFat", "ZmbM_ClerkFat_Grey", "ZmbF_Clerk_Normal_White", "ZmbM_VillagerOld_Blue", "ZmbF_VillagerOld_White", "ZmbM_Jacket_grey"};

		if (!outsideZombies || outsideZombies.Count() == 0)
			outsideZombies = {"ZmbM_NBC_Yellow", "ZmbM_NBC_White", "ZmbM_NBC_Grey", "ZmbM_SoldierNormal", "ZmbM_usSoldier_Heavy_Woodland", "ZmbM_HeavyIndustryWorker"};

		if (!scratchProtection || scratchProtection.Count() == 0)
		{
			scratchProtection = new array<ref DFB_Protection>;
			scratchProtection.Insert(new DFB_Protection("PlateCarrier", 0.95));
			scratchProtection.Insert(new DFB_Protection("Mich2001Helmet", 0.9));
			scratchProtection.Insert(new DFB_Protection("BallisticHelmet", 0.9));
			scratchProtection.Insert(new DFB_Protection("GorkaHelmet", 0.9));
			scratchProtection.Insert(new DFB_Protection("Gorka", 0.8));
			scratchProtection.Insert(new DFB_Protection("USMC", 0.75));
			scratchProtection.Insert(new DFB_Protection("TacticalGloves", 0.8));
			scratchProtection.Insert(new DFB_Protection("OMNOGloves", 0.85));
			scratchProtection.Insert(new DFB_Protection("CombatBoots", 0.85));
			scratchProtection.Insert(new DFB_Protection("MilitaryBoots", 0.85));
			scratchProtection.Insert(new DFB_Protection("NBC", 0.55));
		}
	}

	float ProtectionFor(string type)
	{
		foreach (DFB_Protection p : scratchProtection)
		{
			if (type.IndexOf(p.itemPrefix) == 0)
				return p.chance;
		}
		return 0;
	}

	static ref DFB_Config s_Instance;

	//! asks the file again, so that a new admin does not need a server restart. Returns what is wrong with the file, or nothing.
	static string ReloadAdmins()
	{
		string err;
		DFB_Config fresh = new DFB_Config();
		if (!JsonFileLoader<DFB_Config>.LoadFile(DFB_Const.FILE_CONFIG, fresh, err))
			return "config.json has a typo and is being ignored: " + err;
		if (fresh.adminSteamIds)
			Get().adminSteamIds = fresh.adminSteamIds;
		return "";
	}

	static bool IsAdmin(string plainId)
	{
		if (plainId == "" || !Get().adminSteamIds)
			return false;
		foreach (string id : Get().adminSteamIds)
		{
			string clean = id;
			clean.TrimInPlace();
			if (clean == plainId)
				return true;
		}
		return false;
	}

	static DFB_Config Get()
	{
		if (!s_Instance)
			Load();
		return s_Instance;
	}

	static void Load()
	{
		string err;
		MakeDirectory(DFB_Const.DIR);
		s_Instance = new DFB_Config();
		if (FileExist(DFB_Const.FILE_CONFIG))
		{
			if (!JsonFileLoader<DFB_Config>.LoadFile(DFB_Const.FILE_CONFIG, s_Instance, err))
			{
				// keep the broken file so the owner can fix the typo
				ErrorEx("[DFB] config.json could not be read, using defaults: " + err);
				s_Instance = new DFB_Config();
				s_Instance.SetDefaults();
				return;
			}
		}
		// files written by an older version hold on to the old, much harder start
		if (s_Instance.version < 2)
			s_Instance.startCrowd = 0.2;
		if (s_Instance.version < 3)
		{
			// only what the owner never touched
			if (s_Instance.gunshotRange == 55)
				s_Instance.gunshotRange = 35;
			if (s_Instance.maxBunkerZombies == 90)
				s_Instance.maxBunkerZombies = 60;
		}
		if (s_Instance.version < 4)
		{
			if (s_Instance.keepItems && s_Instance.keepItems.Count() > 0)
			{
				s_Instance.keepItems.Insert("NVG");
				s_Instance.keepItems.Insert("DFB_DiveTank");
				s_Instance.keepItems.Insert("PersonalRadio");
			}
		}
		if (s_Instance.version < 5)
		{
			// the two big ones soak up bullets now
			if (s_Instance.hulkHealth == 4000)
				s_Instance.hulkHealth = 12000;
			if (s_Instance.bruteHealth == 1100)
				s_Instance.bruteHealth = 4000;
		}
		if (s_Instance.version < 6)
		{
			// these came in after the first files were written: a zero here was never anybody's choice
			if (s_Instance.boxFillsMagazineTo <= 0)
				s_Instance.boxFillsMagazineTo = 0.25;
			if (s_Instance.crowdPerPlayer <= 0)
				s_Instance.crowdPerPlayer = 0.2;
			if (s_Instance.maxBunkerZombiesEver <= 0)
				s_Instance.maxBunkerZombiesEver = 120;
			if (s_Instance.slotSecondsMax <= 0)
			{
				s_Instance.slotSecondsMin = 60;
				s_Instance.slotSecondsMax = 120;
			}
			if (s_Instance.breachSlots <= 0)
				s_Instance.breachSlots = 4;
			if (s_Instance.bossPerPlayer <= 0)
				s_Instance.bossPerPlayer = 0.75;
			if (s_Instance.hintMinutes <= 0)
				s_Instance.hintMinutes = 8;
		}
		if (s_Instance.version < 7)
		{
			DFB_Config blank = new DFB_Config();
			s_Instance.downed = blank.downed;
			s_Instance.gameOver = blank.gameOver;
			s_Instance.gameOverSeconds = blank.gameOverSeconds;
			s_Instance.reviveHealth = blank.reviveHealth;
			s_Instance.sonarRange = blank.sonarRange;
			s_Instance.sonarSeconds = blank.sonarSeconds;
			s_Instance.sonarNoise = blank.sonarNoise;
			s_Instance.pingSeconds = blank.pingSeconds;
			s_Instance.version = 7;
		}
		if (s_Instance.version < 8)
		{
			DFB_Config fresh = new DFB_Config();
			s_Instance.maxStatics = fresh.maxStatics;
			s_Instance.staticHealth = fresh.staticHealth;
			s_Instance.staticAngrySeconds = fresh.staticAngrySeconds;
			s_Instance.version = 8;
		}
		if (s_Instance.version < 9)
		{
			s_Instance.sonarWidth = 360;
			s_Instance.tramPicture = 1;
			s_Instance.version = 9;
		}
		if (s_Instance.version < 10)
		{
			// the sonar is charged now, these are what a full charge does
			if (s_Instance.sonarRange == 25)
				s_Instance.sonarRange = 35;
			if (s_Instance.sonarNoise == 8)
				s_Instance.sonarNoise = 14;
			s_Instance.version = 10;
		}
		if (s_Instance.version < 11)
		{
			s_Instance.sonarWalls = 2;
			s_Instance.version = 11;
		}
		if (s_Instance.version < 12)
		{
			s_Instance.implantBars = 1;
			s_Instance.version = 12;
		}
		if (s_Instance.version < 13)
		{
			s_Instance.colonelBody = 1;
			s_Instance.colonelGun = "FAMAS";
			s_Instance.colonelDamage = 9;
			s_Instance.version = 13;
		}
		if (s_Instance.version < 14)
		{
			// it was too short to get past anybody
			if (s_Instance.breathSeconds < 25)
				s_Instance.breathSeconds = 25;
			s_Instance.version = 14;
		}
		s_Instance.SetDefaults();
		JsonFileLoader<DFB_Config>.SaveFile(DFB_Const.FILE_CONFIG, s_Instance, err);
	}
}

// JSON objects keep their arrays empty until after loading, so that reading a file never appends to defaults.
class DFB_SiteData
{
	string world;
	string size;		// of the bunker this place was picked for
	int found;
	ref array<float> bunker;
	ref array<float> intro;
	ref array<float> surfaceExit;
	float surfaceExitYaw;

	static vector ToVector(array<float> a)
	{
		if (!a || a.Count() < 3)
			return "0 0 0";
		return Vector(a.Get(0), a.Get(1), a.Get(2));
	}

	static array<float> ToArray(vector v)
	{
		array<float> a = new array<float>;
		a.Insert(v[0]);
		a.Insert(v[1]);
		a.Insert(v[2]);
		return a;
	}
}

class DFB_StateData
{
	int stateVersion;
	int stage;
	ref array<int> generators;
	ref array<int> poweredRooms;
	ref array<int> valves;
	ref array<int> patches;		// ruptures: 0 open, 1 plated, 2 bolted
	ref array<string> masked;
	int canister;				// 1 = sealed in the cask
	ref array<string> suited;
	int order;					// what the colonel's key was turned for: 1 reserve line, 2 lockdown, 3 arms locker
	ref array<string> goggled;	// who has been at the locker with the Night Eye
	int colonel;				// 0 = locked in, 1 = dead, 2 = loose
	int leash;					// charges he has left
	int escaped;
	float resetTimer;

	void EnsureArrays()
	{
		// the command post and the dive came in between older stages
		if (stateVersion < 2)
		{
			if (stage == 7)
				stage = 8;
			else if (stage > 7)
				stage += 2;
			stateVersion = 2;
		}
		if (stateVersion < 3)
		{
			// the locker held goggles before
			goggled = null;
			colonel = 0;
			leash = 8;
			stateVersion = 3;
		}
		if (!goggled)
			goggled = new array<string>;
		if (!poweredRooms)
			poweredRooms = new array<int>;
		if (!patches)
			patches = new array<int>;
		if (!masked)
			masked = new array<string>;
		while (patches.Count() < 3)
			patches.Insert(0);
		if (!suited)
			suited = new array<string>;
		if (!generators)
			generators = new array<int>;
		if (!valves)
			valves = new array<int>;
		while (generators.Count() < 3)
			generators.Insert(0);
		while (valves.Count() < 3)
			valves.Insert(0);
	}
}

class DFB_PlayersData
{
	ref array<string> introSeen;
	ref array<string> linked;		// who has the implant
	ref array<string> sighted;		// who has the Night Eye
}
