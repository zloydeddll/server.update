class CfgPatches
{
	class ServerUpdate
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		// server-side only (-servermod), no other mods needed
		requiredAddons[] = {"DZ_Data", "DZ_Scripts"};
	};
};

class CfgMods
{
	class ServerUpdate
	{
		dir = "ServerUpdate";
		name = "Server Update";
		credits = "";
		author = "ZloyDed.dll";
		authorID = "0";
		version = "1.0.0";
		extra = 0;
		type = "mod";
		hideName = 1;
		hidePicture = 1;
		picture = "";
		action = "";
		dependencies[] = {"Mission"};

		class defs
		{
			class missionScriptModule
			{
				value = "";
				files[] = {"ServerUpdate/scripts/5_Mission"};
			};
		};
	};
};
