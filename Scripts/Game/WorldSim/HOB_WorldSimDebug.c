//! Structured debug + profile trace for game ↔ VPS WorldSim bridge.
class HOB_WorldSimDebug
{
	static const string PROFILE_DIR = "$profile:HOB_WorldSim/";
	static const string TRACE_PATH = "$profile:HOB_WorldSim/trace.log";
	static const int MAX_TRACE_LINES = 1000;
	static const float STALL_REQUEST_MS = 15000.0;

	protected static bool s_bVerbose;
	protected static bool s_bFileTrace;
	protected static int s_iSummaryIntervalMs = 30000;
	protected static float s_fLastSummaryAt;
	protected static float s_fSessionStartedAt;

	protected static ref array<string> s_aTraceBuffer;
	protected static int s_iTraceLineCount;

	protected static int s_iRestOk;
	protected static int s_iRestErr;
	protected static int s_iRestTimeout;
	protected static int s_iRestDropped;
	protected static int s_iRestRetries;
	protected static int s_iQueueDepthPeak;

	protected static float s_fActiveRequestStartedAt;
	protected static string s_sActiveRequestId;
	protected static string s_sActiveRequestReason;
	protected static bool s_bStallLogged;

	protected static int s_iPresenceOk;
	protected static int s_iPresenceParseFail;
	protected static int s_iPresenceApplyMsPeak;
	protected static int s_iSpawnActors;
	protected static int s_iSpawnSites;
	protected static int s_iResponseActive;

	protected static bool s_bHealthy = true;
	protected static float s_fLastRestOkAt;

	static void Configure(bool verbose, bool fileTrace, int summaryIntervalSec = 30)
	{
		s_bVerbose = verbose;
		s_bFileTrace = fileTrace;
		s_iSummaryIntervalMs = Math.Max(5000, summaryIntervalSec * 1000);
		s_fSessionStartedAt = NowMs();
		s_fLastSummaryAt = s_fSessionStartedAt;

		if (!s_aTraceBuffer)
			s_aTraceBuffer = new array<string>;

		EnsureProfileDir();

		LogLifecycle("configure", string.Format("verbose=%1 fileTrace=%2 summary=%3s", verbose, fileTrace, summaryIntervalSec));
	}

	static bool IsVerbose()
	{
		return s_bVerbose;
	}

	static void Log(string category, string message, LogLevel level = LogLevel.NORMAL)
	{
		string line = string.Format("[HOB][WorldSim:%1] %2", category, message);
		Print(line, level);
		AppendTrace(category, message);
	}

	static void LogTrace(string category, string message)
	{
		if (!s_bVerbose)
			return;
		Log(category, message, LogLevel.NORMAL);
	}

	static void LogLifecycle(string eventName, string detail = "")
	{
		string msg = eventName;
		if (detail != "")
			msg = msg + " | " + detail;
		Log("lifecycle", msg);
	}

	static void LogHealth(bool healthy, int consecutiveFailures, int queueDepth)
	{
		if (healthy == s_bHealthy && queueDepth == 0)
			return;

		s_bHealthy = healthy;
		LogLevel lvl = LogLevel.NORMAL;
		if (!healthy)
			lvl = LogLevel.WARNING;
		Log("health", string.Format("healthy=%1 consecutiveFailures=%2 queue=%3", healthy, consecutiveFailures, queueDepth), lvl);
	}

	static void RestQueued(string reqId, string method, string path, string reason, int queueDepth)
	{
		if (queueDepth > s_iQueueDepthPeak)
			s_iQueueDepthPeak = queueDepth;

		LogTrace("rest", string.Format("queued %1 %2 reason=%3 depth=%4", reqId, SanitizePath(path), reason, queueDepth));
	}

	static void RestDispatched(string reqId, string method, string path, string reason)
	{
		s_sActiveRequestId = reqId;
		s_sActiveRequestReason = reason;
		s_fActiveRequestStartedAt = NowMs();
		s_bStallLogged = false;
		LogTrace("rest", string.Format("dispatch %1 %2 %3 reason=%4", reqId, method, SanitizePath(path), reason));
	}

	static void RestCompleted(string reqId, string reason, bool success, int errorCode, int dataSize, float latencyMs)
	{
		if (reqId == s_sActiveRequestId)
		{
			s_sActiveRequestId = "";
			s_sActiveRequestReason = "";
			s_fActiveRequestStartedAt = 0;
		}

		if (success)
		{
			s_iRestOk++;
			s_fLastRestOkAt = NowMs();
			LogTrace("rest", string.Format("ok %1 reason=%2 %3ms size=%4", reqId, reason, Math.Round(latencyMs), dataSize));
			return;
		}

		if (errorCode > 0)
			s_iRestErr++;
		else
			s_iRestTimeout++;

		Log("rest", string.Format("fail %1 reason=%2 err=%3 %4ms", reqId, reason, errorCode, Math.Round(latencyMs)), LogLevel.WARNING);
	}

	static void RestRetry(string reqId, string reason, int attempt, string cause)
	{
		s_iRestRetries++;
		LogTrace("rest", string.Format("retry %1 reason=%2 attempt=%3 cause=%4", reqId, reason, attempt, cause));
	}

	static void RestDropped(string reqId, string reason, string cause)
	{
		s_iRestDropped++;
		Log("rest", string.Format("dropped %1 reason=%2 cause=%3", reqId, reason, cause), LogLevel.ERROR);
	}

	static void RestDispatchFailed(string reqId, string path, string reason)
	{
		s_iRestErr++;
		Log("rest", string.Format("dispatch_failed %1 %2 reason=%3", reqId, SanitizePath(path), reason), LogLevel.WARNING);
	}

	static void TickRestStallWatch()
	{
		if (s_sActiveRequestId == "" || s_fActiveRequestStartedAt <= 0 || s_bStallLogged)
			return;

		float elapsed = NowMs() - s_fActiveRequestStartedAt;
		if (elapsed < STALL_REQUEST_MS)
			return;

		s_bStallLogged = true;
		Log("stall", string.Format("in-flight REST >%1ms req=%2 reason=%3 (possible VPS hang or main-thread block)",
			Math.Round(STALL_REQUEST_MS), s_sActiveRequestId, s_sActiveRequestReason), LogLevel.ERROR);
	}

	static void PresenceParsed(int actors, int sites, int activities, int overt, float parseApplyMs)
	{
		s_iPresenceOk++;
		if (parseApplyMs > s_iPresenceApplyMsPeak)
			s_iPresenceApplyMsPeak = parseApplyMs;

		LogTrace("presence", string.Format("snapshot actors=%1 overt=%2 sites=%3 activities=%4 parse=%5ms",
			actors, overt, sites, activities, Math.Round(parseApplyMs)));
	}

	static void FeatureTiming(string feature, float tickMs, int count = -1)
	{
		string msg = string.Format("%1 %2ms", feature, Math.Round(tickMs));
		if (count >= 0)
			msg = msg + string.Format(" count=%1", count);

		if (tickMs > 200)
		{
			Log("perf", msg, LogLevel.WARNING);
			return;
		}

		LogTrace("perf", msg);
	}

	static void PresenceParseFailed(string hint = "")
	{
		s_iPresenceParseFail++;
		string msg = "JSON parse failed";
		if (hint != "")
		 msg = msg + " | " + hint;
		Log("presence", msg, LogLevel.WARNING);
	}

	static void SpawnStats(int actorEntities, int siteEntities, float tickMs)
	{
		s_iSpawnActors = actorEntities;
		s_iSpawnSites = siteEntities;
		if (tickMs > 500)
		{
			Log("spawn", string.Format("heavy tick actors=%1 sites=%2 %3ms", actorEntities, siteEntities, Math.Round(tickMs)), LogLevel.WARNING);
			return;
		}
		LogTrace("spawn", string.Format("tick actors=%1 sites=%2 %3ms", actorEntities, siteEntities, Math.Round(tickMs)));
	}

	static void ResponseStats(int activeRuntimes, int spawnedThisTick)
	{
		s_iResponseActive = activeRuntimes;
		if (spawnedThisTick > 0)
			LogTrace("response", string.Format("active=%1 spawned=%2", activeRuntimes, spawnedThisTick));
	}

	static void TickSummaryIfDue(int queueDepth, int consecutiveFailures, bool healthy, string sessionId)
	{
		float now = NowMs();
		if (now - s_fLastSummaryAt < s_iSummaryIntervalMs)
			return;

		s_fLastSummaryAt = now;
		float uptimeS = (now - s_fSessionStartedAt) / 1000.0;
		float sinceOkS = -1;
		if (s_fLastRestOkAt > 0)
			sinceOkS = (now - s_fLastRestOkAt) / 1000.0;

		string summary = string.Format(
			"uptime=%1s session=%2 rest_ok=%3 err=%4 timeout=%5 drop=%6 retry=%7",
			Math.Round(uptimeS),
			sessionId,
			s_iRestOk,
			s_iRestErr,
			s_iRestTimeout,
			s_iRestDropped,
			s_iRestRetries);
		summary = summary + string.Format(
			" queue_peak=%1 q_now=%2 healthy=%3 fail_streak=%4 last_ok=%5s",
			s_iQueueDepthPeak,
			queueDepth,
			healthy,
			consecutiveFailures,
			Math.Round(sinceOkS));
		summary = summary + string.Format(
			" presence_ok=%1 parse_fail=%2 apply_peak=%3ms spawn_a=%4 spawn_s=%5 responses=%6",
			s_iPresenceOk,
			s_iPresenceParseFail,
			s_iPresenceApplyMsPeak,
			s_iSpawnActors,
			s_iSpawnSites,
			s_iResponseActive);

		Log("summary", summary);

		if (!healthy || s_iRestDropped > 0 || s_iPresenceParseFail > 0)
			FlushTraceFile();
	}

	static string SanitizePath(string path)
	{
		if (path == "")
			return "";

		int tokenIdx = path.IndexOf("&t=");
		if (tokenIdx < 0)
			tokenIdx = path.IndexOf("?t=");
		if (tokenIdx >= 0)
			return path.Substring(0, tokenIdx) + "?t=***";

		return path;
	}

	static string GetTracePath()
	{
		return TRACE_PATH;
	}

	protected static void EnsureProfileDir()
	{
		if (!FileIO.FileExists(PROFILE_DIR))
			FileIO.MakeDirectory(PROFILE_DIR);
	}

	protected static void AppendTrace(string category, string message)
	{
		if (!s_bFileTrace)
			return;

		if (!s_aTraceBuffer)
			s_aTraceBuffer = new array<string>;

		float t = (NowMs() - s_fSessionStartedAt) / 1000.0;
		string line = string.Format("%1s [%2] %3", Math.Round(t * 10) / 10.0, category, message);
		s_aTraceBuffer.Insert(line);
		s_iTraceLineCount++;

		if (s_iTraceLineCount >= 50)
			FlushTraceFile();
	}

	static void FlushTraceFile()
	{
		if (!s_bFileTrace || !s_aTraceBuffer || s_aTraceBuffer.IsEmpty())
			return;

		EnsureProfileDir();

		array<string> lines = new array<string>;
		if (FileIO.FileExists(TRACE_PATH))
		{
			array<string> existing = SCR_FileIOHelper.ReadFileContent(TRACE_PATH, false);
			if (existing)
			{
				int start = 0;
				if (existing.Count() > MAX_TRACE_LINES - s_aTraceBuffer.Count())
					start = existing.Count() - (MAX_TRACE_LINES - s_aTraceBuffer.Count());
				for (int i = start; i < existing.Count(); i++)
					lines.Insert(existing[i]);
			}
		}

		foreach (string pending : s_aTraceBuffer)
			lines.Insert(pending);

		while (lines.Count() > MAX_TRACE_LINES)
			lines.Remove(0);

		SCR_FileIOHelper.WriteFileContent(TRACE_PATH, lines);
		s_aTraceBuffer.Clear();
		s_iTraceLineCount = 0;
	}

	protected static float NowMs()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return 0;
		return world.GetWorldTime();
	}
}
