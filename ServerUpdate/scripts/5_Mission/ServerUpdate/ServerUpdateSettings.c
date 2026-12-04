/*
	$profile:ServerUpdate/settings.json, created with defaults on the first start.
	A file that loads is saved back, so options added in newer versions appear in it.
	A broken file (missing comma or quote) is NOT overwritten: the mod uses the defaults and says so in the script log.
*/
class ServerUpdateSettings
{
	int ConfigVersion = 1;

	// Workshop IDs to watch, separated by commas or spaces: "1559212036, 1828439124".
	// The number from the mod's link: steamcommunity.com/sharedfiles/filedetails/?id=THIS_NUMBER
	string WorkshopIds = "";
	// also read the IDs from $profile:ServerUpdate/mods.txt (start_server.bat from the GitHub repo copies it there)
	bool ReadModsTxt = true;

	// how often to ask Steam about updates, minutes
	int CheckMinutes = 15;
	// restart this many minutes after an update was found
	int UpdateRestartDelayMinutes = 60;

	// scheduled restarts: every N hours of uptime (0 = off) and / or at fixed times of the server's clock "00:00, 06:00, 12:00, 18:00"
	int RestartEveryHours = 0;
	string RestartTimes = "";
	// true = the mod does the scheduled restarts itself (with warnings for players)
	// false = something else does them (the start .bat, messages.xml, the host); the mod only knows about them
	//         and does not restart for an update when a scheduled restart comes sooner
	bool ScheduledRestartsByMod = true;

	// minutes before the restart at which players are warned
	string WarnMinutes = "60, 30, 15, 10, 5, 3, 1";
	bool ChatMessages = true;
	bool Notifications = true;

	// texts; {min} = minutes left, {reason} = why, {time} = server clock time of the restart, {mods} = updated mods
	string MsgWarning = "Рестарт сервера через {min} мин ({reason})";
	string MsgNow = "Рестарт сервера! ({reason})";
	string ReasonUpdate = "обновление модов";
	string ReasonScheduled = "плановый рестарт";

	// Discord webhook ("" = off) and the bot name ("" = the server name)
	string DiscordWebhook = "";
	string DiscordUsername = "";
	string DiscordUpdateTitle = "Вышло обновление модов";
	string DiscordRestartText = "Рестарт сервера в **{time}** (через {min} мин).";
	string DiscordDeferredText = "Установится на плановом рестарте в **{time}**.";

	const static string DIR = "$profile:ServerUpdate";
	const static string FILE = "$profile:ServerUpdate/settings.json";
	const static string MODS_TXT = "$profile:ServerUpdate/mods.txt";

	static ServerUpdateSettings Load()
	{
		if (!FileExist(DIR))
			MakeDirectory(DIR);

		ServerUpdateSettings settings = new ServerUpdateSettings();
		if (!FileExist(FILE))
		{
			JsonFileLoader<ServerUpdateSettings>.JsonSaveFile(FILE, settings);
			return settings;
		}

		string text = ServerUpdateUtil.ReadFile(FILE);
		string error;
		JsonSerializer json = new JsonSerializer();
		if (!json.ReadFromString(settings, text, error))
		{
			Print("[ServerUpdate] settings.json is broken, using defaults (the file is left as it is): " + error);
			return new ServerUpdateSettings();
		}

		JsonFileLoader<ServerUpdateSettings>.JsonSaveFile(FILE, settings);
		return settings;
	}

	// IDs from WorkshopIds and mods.txt, no duplicates; kept as strings (they do not fit in an int)
	array<string> GetIds()
	{
		array<string> ids = new array<string>();
		ServerUpdateUtil.AddIds(WorkshopIds, ids);

		if (ReadModsTxt && FileExist(MODS_TXT))
		{
			FileHandle file = OpenFile(MODS_TXT, FileMode.READ);
			if (file)
			{
				string line;
				while (FGets(file, line) >= 0)
				{
					line.Replace("\t", " ");
					line.TrimInPlace();
					if (line == "" || line.IndexOf("#") == 0)
						continue;

					// "ID  @Folder [server]": only the first word
					int space = line.IndexOf(" ");
					if (space > 0)
						line = line.Substring(0, space);
					// "local  @Folder": a mod built on this PC, not from the Workshop
					string first = line;
					first.ToLower();
					if (first == "local")
						continue;

					ServerUpdateUtil.AddIds(line, ids);
				}
				CloseFile(file);
			}
		}
		return ids;
	}

	array<int> GetWarnMinutes()
	{
		array<int> result = new array<int>();
		array<string> parts = ServerUpdateUtil.SplitList(WarnMinutes);
		foreach (string part : parts)
		{
			int minutes = part.ToInt();
			if (minutes > 0 && result.Find(minutes) < 0)
				result.Insert(minutes);
		}
		result.Sort();
		return result;
	}

	// "HH:MM" -> minutes since midnight
	array<int> GetRestartTimes()
	{
		array<int> result = new array<int>();
		array<string> parts = ServerUpdateUtil.SplitList(RestartTimes);
		foreach (string part : parts)
		{
			array<string> hm = new array<string>();
			part.Split(":", hm);
			if (hm.Count() != 2)
			{
				Print("[ServerUpdate] RestartTimes: cannot read \"" + part + "\", expected HH:MM");
				continue;
			}

			int h = hm[0].ToInt();
			int m = hm[1].ToInt();
			if (h < 0 || h > 23 || m < 0 || m > 59)
			{
				Print("[ServerUpdate] RestartTimes: wrong time \"" + part + "\"");
				continue;
			}
			result.Insert(h * 60 + m);
		}
		return result;
	}
};

class ServerUpdateUtil
{
	static string ReadFile(string path)
	{
		string all = "";
		FileHandle file = OpenFile(path, FileMode.READ);
		if (!file)
			return all;

		string line;
		while (FGets(file, line) >= 0)
		{
			all += line + "\n";
		}
		CloseFile(file);
		return all;
	}

	// "a, b; c d" -> [a, b, c, d]
	static array<string> SplitList(string text)
	{
		text.Replace(";", ",");
		text.Replace(" ", ",");
		text.Replace("\t", ",");
		array<string> raw = new array<string>();
		text.Split(",", raw);
		array<string> result = new array<string>();
		foreach (string item : raw)
		{
			item.TrimInPlace();
			if (item != "")
				result.Insert(item);
		}
		return result;
	}

	static void AddIds(string text, array<string> ids)
	{
		array<string> parts = SplitList(text);
		foreach (string id : parts)
		{
			if (!IsDigits(id))
			{
				Print("[ServerUpdate] not a Workshop ID, skipped: " + id);
				continue;
			}
			if (ids.Find(id) < 0)
				ids.Insert(id);
		}
	}

	static bool IsDigits(string text)
	{
		if (text == "")
			return false;

		string digits = "0123456789";
		for (int i = 0; i < text.Length(); i++)
		{
			string c = text.Get(i);
			if (digits.IndexOf(c) < 0)
				return false;
		}
		return true;
	}

	// minutes since midnight on the server's clock (with seconds as a fraction)
	static float ClockMinutes()
	{
		int h;
		int m;
		int s;
		GetHourMinuteSecond(h, m, s);
		return h * 60 + m + s / 60.0;
	}

	// server clock time in N minutes, "HH:MM"
	static string ClockIn(float minutes)
	{
		int total = Math.Round(ClockMinutes() + minutes);
		total = total % 1440;
		int h = total / 60;
		int m = total % 60;
		return h.ToStringLen(2) + ":" + m.ToStringLen(2);
	}

	static string JsonEscape(string text)
	{
		text.Replace("\\", "\\\\");
		text.Replace("\"", "\\\"");
		text.Replace("\r", "");
		text.Replace("\n", "\\n");
		text.Replace("\t", " ");
		return text;
	}
};
