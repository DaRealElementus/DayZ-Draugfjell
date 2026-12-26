// Scripts are packed on their own (tools/pack_scripts.py), so a script fix does not need the models to be built again.
class CfgPatches
{
	class DFB_Scripts
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] = {"DZ_Data", "DZ_Scripts"};
	};
};
class CfgMods
{
	class DFB
	{
		dir = "DFB";
		name = "Draugfjell Bunker";
		type = "mod";
		inputs = "DFB/scripts/data/inputs.xml";
		dependencies[] = {"Game", "World", "Mission"};
		class defs
		{
			class gameScriptModule
			{
				value = "";
				files[] = {"DFB/scripts/3_Game"};
			};
			class worldScriptModule
			{
				value = "";
				files[] = {"DFB/scripts/4_World"};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"DFB/scripts/5_Mission"};
			};
		};
	};
};
