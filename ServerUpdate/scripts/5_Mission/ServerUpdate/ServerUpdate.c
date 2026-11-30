/*
	Server Update: watches the server's Workshop mods and restarts the server when one of them is updated.

	- At start it remembers the version (time_updated in Steam) of every watched mod.
	- Every CheckMinutes it asks Steam again; a newer version means the mod was updated while the server runs.
	- It then announces a restart in UpdateRestartDelayMinutes (chat + notification + Discord), warns players
	  at WarnMinutes and shuts the server down. The start .bat (SteamCMD) downloads the new versions and starts it again.
	- If a scheduled restart comes sooner anyway, there is no extra restart: the update is installed on that one.

	Scripts cannot download files, so the server must be started by something that updates the mods
	(start_server.bat from the GitHub repo, or a host with Workshop auto-update).
*/
class ServerUpdate
{
	const static int TICK_MS = 10000;
	// a scheduled restart closer than this to the server start is skipped (the server was just restarted)
	const static float MIN_UPTIME_FOR_SCHEDULE = 10.0;

	protected static ref ServerUpdate s_Instance;

	protected ref ServerUpdateSettings m_Settings;
	protected ref ServerUpdateWeb m_Web;
	protected ref array<string> m_Ids;
	protected ref array<int> m_WarnMinutes;
	protected ref array<int> m_RestartTimes;

	// Workshop ID -> time_updated when the server started
	protected ref map<string, int> m_Baseline;
	protected bool m_HaveBaseline;
	protected bool m_SteamBusy;
	protected float m_NextCheckMin;
	// updates already reported as "installed on the scheduled restart"
	protected string m_DeferredKey;

	protected bool m_Countdown;
	protected float m_TargetMin;
	protected string m_Reason;
	protected ref array<int> m_Warned;
	protected bool m_ShuttingDown;

	static ServerUpdate Get()
	{
		if (!s_Instance)
			s_Instance = new ServerUpdate();

		return s_Instance;
	}

	void Start()
	{
		m_Settings = ServerUpdateSettings.Load();
		m_Web = new ServerUpdateWeb();
		m_Ids = m_Settings.GetIds();
		m_WarnMinutes = m_Settings.GetWarnMinutes();
		m_RestartTimes = m_Settings.GetRestartTimes();
		m_Baseline = new map<string, int>();
		m_Warned = new array<int>();

		string schedule = "off";
		if (m_Settings.RestartEveryHours > 0)
			schedule = "every " + m_Settings.RestartEveryHours + " h";

		if (m_RestartTimes.Count() > 0)
			schedule += ", at " + m_Settings.RestartTimes;

		if (!m_Settings.ScheduledRestartsByMod)
			schedule += " (done by something else)";

		Print("[ServerUpdate] started: " + m_Ids.Count() + " mod(s) watched, check every " + CheckMinutes() + " min, restart " + DelayMinutes() + " min after an update, scheduled restarts: " + schedule);
		if (m_Ids.Count() == 0)
			Print("[ServerUpdate] no Workshop IDs: fill WorkshopIds in " + ServerUpdateSettings.FILE + " (or let start_server.bat copy mods.txt there)");

		// the first answer from Steam is the baseline
		m_NextCheckMin = 0.5;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Tick, TICK_MS, true);
	}

	protected int CheckMinutes()
	{
		return Math.Max(1, m_Settings.CheckMinutes);
	}

	protected int DelayMinutes()
	{
		return Math.Max(1, m_Settings.UpdateRestartDelayMinutes);
	}

	protected int FirstWarning()
	{
		if (m_WarnMinutes.Count() == 0)
			return 1;

		return m_WarnMinutes[m_WarnMinutes.Count() - 1];
	}

	static float UptimeMinutes()
	{
		return GetGame().GetTime() / 60000.0;
	}

	// minutes until the next scheduled restart, -1 = none
	protected float MinutesToScheduled()
	{
		float uptime = UptimeMinutes();
		float best = -1;

		if (m_Settings.RestartEveryHours > 0)
		{
			best = m_Settings.RestartEveryHours * 60 - uptime;
			if (best < 0)
				best = 0;
		}

		float clock = ServerUpdateUtil.ClockMinutes();
		foreach (int timeMin : m_RestartTimes)
		{
			float left = timeMin - clock;
			if (left <= 0)
				left += 1440;

			// the server was started right before this time: the next one
			if (uptime + left < MIN_UPTIME_FOR_SCHEDULE)
				left += 1440;

			if (best < 0 || left < best)
				best = left;
		}
		return best;
	}

	protected void Tick()
	{
		if (m_ShuttingDown)
			return;

		float now = UptimeMinutes();

		if (!m_Countdown && m_Settings.ScheduledRestartsByMod)
		{
			float scheduled = MinutesToScheduled();
			if (scheduled >= 0 && scheduled <= FirstWarning())
			{
				if (scheduled < 1)
					scheduled = 1;

				StartCountdown(now + scheduled, m_Settings.ReasonScheduled);
			}
		}

		if (!m_Countdown && !m_SteamBusy && now >= m_NextCheckMin && m_Ids.Count() > 0)
		{
			m_NextCheckMin = now + CheckMinutes();
			m_SteamBusy = m_Web.RequestDetails(m_Ids);
			if (!m_SteamBusy)
				Print("[ServerUpdate] RestApi is not available, cannot ask Steam");
		}

		if (m_Countdown)
			CountdownTick(now);
	}

	// ---------------------------------------------------------------- Steam

	void OnSteamAnswer(bool ok, string data)
	{
		m_SteamBusy = false;
		if (!ok)
		{
			Print("[ServerUpdate] Steam did not answer (" + data + "), next try in " + CheckMinutes() + " min");
			return;
		}

		string error;
		ServerUpdateDetailsRoot root = ServerUpdateWeb.ParseDetails(data, error);
		if (!root)
		{
			Print("[ServerUpdate] cannot read Steam's answer: " + error);
			return;
		}

		array<string> updatedIds = new array<string>();
		array<string> updatedTitles = new array<string>();
		foreach (ServerUpdateFileDetails details : root.response.publishedfiledetails)
		{
			if (!details)
				continue;

			if (details.result != 1)
			{
				if (!m_HaveBaseline)
					Print("[ServerUpdate] Steam has no details for " + details.publishedfileid + " (result " + details.result + "): wrong ID, private or friends-only mod");

				continue;
			}

			if (!m_Baseline.Contains(details.publishedfileid))
			{
				m_Baseline.Set(details.publishedfileid, details.time_updated);
				continue;
			}

			if (details.time_updated > m_Baseline.Get(details.publishedfileid))
			{
				updatedIds.Insert(details.publishedfileid);
				string title = details.title;
				if (title == "")
					title = details.publishedfileid;

				updatedTitles.Insert(title);
			}
		}

		if (!m_HaveBaseline)
		{
			m_HaveBaseline = true;
			Print("[ServerUpdate] versions remembered for " + m_Baseline.Count() + " mod(s)");
			return;
		}

		if (updatedIds.Count() == 0)
			return;

		OnModsUpdated(updatedIds, updatedTitles);
	}

	protected void OnModsUpdated(array<string> ids, array<string> titles)
	{
		string names = "";
		string list = "";
		for (int i = 0; i < ids.Count(); i++)
		{
			if (i > 0)
			{
				names += ", ";
				list += "\n";
			}
			names += titles[i];
			list += "• [" + titles[i] + "](https://steamcommunity.com/sharedfiles/filedetails/?id=" + ids[i] + ")";
		}

		float now = UptimeMinutes();
		int delay = DelayMinutes();
		float scheduled = MinutesToScheduled();

		if (scheduled >= 0 && scheduled <= delay)
		{
			// a scheduled restart comes first: the update is installed on it
			string key = names;
			if (m_DeferredKey == key)
				return;

			m_DeferredKey = key;
			string deferredAt = ServerUpdateUtil.ClockIn(scheduled);
			int deferredMin = Math.Ceil(scheduled);
			Print("[ServerUpdate] updated: " + names + ". Installed on the scheduled restart at " + deferredAt);
			Discord(list + "\n\n" + Fill(m_Settings.DiscordDeferredText, deferredMin, "", deferredAt, names));
			return;
		}

		string restartAt = ServerUpdateUtil.ClockIn(delay);
		Print("[ServerUpdate] updated: " + names + ". Restart at " + restartAt + " (in " + delay + " min)");
		Discord(list + "\n\n" + Fill(m_Settings.DiscordRestartText, delay, "", restartAt, names));
		StartCountdown(now + delay, m_Settings.ReasonUpdate);
	}

	// ---------------------------------------------------------------- restart

	protected void StartCountdown(float targetMin, string reason)
	{
		m_Countdown = true;
		m_TargetMin = targetMin;
		m_Reason = reason;
		m_Warned.Clear();
		int minutes = Math.Ceil(targetMin - UptimeMinutes());
		Print("[ServerUpdate] restart in " + minutes + " min: " + reason);
	}

	protected void CountdownTick(float now)
	{
		float left = m_TargetMin - now;
		if (left <= 0)
		{
			m_Countdown = false;
			m_ShuttingDown = true;
			Announce(Fill(m_Settings.MsgNow, 0, m_Reason, ServerUpdateUtil.ClockIn(0), ""));
			Print("[ServerUpdate] shutting the server down: " + m_Reason);
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Shutdown, 5000, false);
			return;
		}

		// the smallest warning step not reached yet; steps that were skipped (countdown started late) are not repeated
		foreach (int step : m_WarnMinutes)
		{
			if (left > step)
				continue;

			if (m_Warned.Find(step) < 0)
			{
				foreach (int bigger : m_WarnMinutes)
				{
					if (bigger >= step && m_Warned.Find(bigger) < 0)
						m_Warned.Insert(bigger);
				}

				int minutesLeft = Math.Ceil(left);
				Announce(Fill(m_Settings.MsgWarning, minutesLeft, m_Reason, ServerUpdateUtil.ClockIn(left), ""));
			}
			break;
		}
	}

	protected void Shutdown()
	{
		GetGame().RequestExit(0);
	}

	// ---------------------------------------------------------------- output

	protected string Fill(string text, int minutes, string reason, string time, string mods)
	{
		text.Replace("{min}", minutes.ToString());
		text.Replace("{reason}", reason);
		text.Replace("{time}", time);
		text.Replace("{mods}", mods);
		return text;
	}

	protected void Announce(string text)
	{
		Print("[ServerUpdate] to players: " + text);

		array<Man> players = new array<Man>();
		GetGame().GetPlayers(players);
		foreach (Man player : players)
		{
			if (!player)
				continue;

			PlayerIdentity identity = player.GetIdentity();
			if (!identity)
				continue;

			if (m_Settings.ChatMessages)
				GetGame().RPCSingleParam(player, ERPCs.RPC_USER_ACTION_MESSAGE, new Param1<string>(text), true, identity);

			if (m_Settings.Notifications)
				NotificationSystem.SendNotificationToPlayerIdentityExtended(identity, 10, "Server", text);
		}
	}

	protected void Discord(string description)
	{
		string username = m_Settings.DiscordUsername;
		if (username == "")
			username = GetGame().GetServerName();

		m_Web.SendDiscord(m_Settings.DiscordWebhook, username, m_Settings.DiscordUpdateTitle, description, 15105570);
	}
};
