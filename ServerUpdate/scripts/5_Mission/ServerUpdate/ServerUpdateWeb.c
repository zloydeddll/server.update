// Steam's answer to GetPublishedFileDetails; only the fields the mod needs (the others are skipped by the parser)
class ServerUpdateFileDetails
{
	string publishedfileid;
	int result;
	string title;
	int time_updated;
};

class ServerUpdateDetailsResponse
{
	int result;
	int resultcount;
	ref array<ref ServerUpdateFileDetails> publishedfiledetails;
};

class ServerUpdateDetailsRoot
{
	ref ServerUpdateDetailsResponse response;
};

// One request at a time, so one callback is reused (the engine keeps every callback it is given).
class ServerUpdateSteamCallback : RestCallback
{
	override void OnSuccess(string data, int dataSize)
	{
		ServerUpdate.Get().OnSteamAnswer(true, data);
	}

	override void OnError(int errorCode)
	{
		ServerUpdate.Get().OnSteamAnswer(false, "error code " + errorCode);
	}

	override void OnTimeout()
	{
		ServerUpdate.Get().OnSteamAnswer(false, "timeout");
	}
};

class ServerUpdateDiscordCallback : RestCallback
{
	override void OnSuccess(string data, int dataSize)
	{
	}

	override void OnError(int errorCode)
	{
		Print("[ServerUpdate] Discord webhook error, code " + errorCode + " (check DiscordWebhook in settings.json)");
	}

	// with ?wait=true Discord answers with a body, so this is a real timeout
	override void OnTimeout()
	{
		Print("[ServerUpdate] Discord webhook timeout");
	}
};

class ServerUpdateWeb
{
	const static string STEAM_URL = "https://api.steampowered.com/ISteamRemoteStorage/GetPublishedFileDetails/v1/";

	protected ref ServerUpdateSteamCallback m_SteamCallback;
	protected ref array<ref ServerUpdateDiscordCallback> m_DiscordCallbacks;

	void ServerUpdateWeb()
	{
		m_SteamCallback = new ServerUpdateSteamCallback();
		m_DiscordCallbacks = new array<ref ServerUpdateDiscordCallback>();
	}

	protected static RestApi Api()
	{
		RestApi api = GetRestApi();
		if (!api)
			api = CreateRestApi();

		return api;
	}

	// asks Steam about the given Workshop items; the answer comes to ServerUpdate.OnSteamAnswer
	bool RequestDetails(array<string> ids)
	{
		RestApi api = Api();
		if (!api)
			return false;

		RestContext ctx = api.GetRestContext(STEAM_URL);
		if (!ctx)
			return false;

		string body = "itemcount=" + ids.Count();
		for (int i = 0; i < ids.Count(); i++)
		{
			body += "&publishedfileids[" + i + "]=" + ids[i];
		}

		ctx.SetHeader("application/x-www-form-urlencoded");
		ctx.POST(m_SteamCallback, "", body);
		return true;
	}

	static ServerUpdateDetailsRoot ParseDetails(string data, out string error)
	{
		ServerUpdateDetailsRoot root = new ServerUpdateDetailsRoot();
		JsonSerializer json = new JsonSerializer();
		if (!json.ReadFromString(root, data, error))
			return null;

		if (!root.response || !root.response.publishedfiledetails)
		{
			error = "no publishedfiledetails in the answer";
			return null;
		}
		return root;
	}

	void SendDiscord(string url, string username, string title, string description, int color)
	{
		if (url == "")
			return;

		RestApi api = Api();
		if (!api)
			return;

		string sendUrl = url;
		// Discord answers 204 (no body) by default, which the engine takes for no answer; wait=true gives 200 + a body
		if (!sendUrl.Contains("wait=true"))
		{
			if (sendUrl.Contains("?"))
				sendUrl += "&wait=true";
			else
				sendUrl += "?wait=true";
		}

		RestContext ctx = api.GetRestContext(sendUrl);
		if (!ctx)
			return;

		string embed = "{\"title\":\"" + ServerUpdateUtil.JsonEscape(title) + "\",\"description\":\"" + ServerUpdateUtil.JsonEscape(description) + "\",\"color\":" + color + "}";
		string body = "{\"username\":\"" + ServerUpdateUtil.JsonEscape(username) + "\",\"embeds\":[" + embed + "]}";

		// a few messages per server run at most: one callback each, kept alive until shutdown
		ServerUpdateDiscordCallback callback = new ServerUpdateDiscordCallback();
		m_DiscordCallbacks.Insert(callback);
		ctx.SetHeader("application/json");
		ctx.POST(callback, "", body);
	}
};
