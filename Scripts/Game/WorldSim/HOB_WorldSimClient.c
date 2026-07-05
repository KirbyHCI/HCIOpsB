//! WorldSim polling orchestrator (presence/state/intel).
class HOB_WorldSimClient : Managed
{
	protected static ref HOB_WorldSimClient s_Instance;

	protected bool m_bRunning;
	protected int m_iPresencePollMs = 3000;
	protected int m_iStatePollMs = 2000;
	protected int m_iOpsCacheRetentionS = 600;
	protected int m_iReplayRetentionS = 3600;
	protected string m_sSessionId;
	protected string m_sLastPresencePayload;
	protected string m_sLastStatePayload;
	protected float m_fLastSuccessAt;
	protected float m_fLastPollAt;
	protected int m_iPresenceActors;
	protected int m_iPresenceSites;
	protected int m_iPresenceActivities;
	protected int m_iPresenceOvertActors;
	protected bool m_bPresencePollEnabled = true;
	protected bool m_bPresenceApplyEnabled;
	protected bool m_bStatePollEnabled = true;
	protected bool m_bPresenceDirty;
	protected ref HOB_PresenceSnapshot m_LastPresence;
	protected ref HOB_PresenceSpawner m_PresenceSpawner;
	protected ref HOB_ResponseManager m_ResponseManager;

	void Configure(int presencePollMs, int statePollMs, int opsCacheRetentionS = 600, int replayRetentionS = 3600, bool presencePollEnabled = true, bool presenceApplyEnabled = false, bool statePollEnabled = true)
	{
		m_iPresencePollMs = Math.Max(500, presencePollMs);
		m_iStatePollMs = Math.Max(500, statePollMs);
		m_iOpsCacheRetentionS = Math.Max(60, opsCacheRetentionS);
		m_iReplayRetentionS = Math.Max(300, replayRetentionS);
		m_bPresencePollEnabled = presencePollEnabled;
		m_bPresenceApplyEnabled = presenceApplyEnabled;
		m_bStatePollEnabled = statePollEnabled;
	}

	void Start()
	{
		if (m_bRunning)
			return;

		m_bRunning = true;
		s_Instance = this;
		m_PresenceSpawner = new HOB_PresenceSpawner();
		m_ResponseManager = new HOB_ResponseManager();
		m_sSessionId = BuildSessionId();
		m_fLastSuccessAt = GetGame().GetWorld().GetWorldTime();
		SendSessionStart();
		if (m_bPresencePollEnabled)
			GetGame().GetCallqueue().CallLater(TickPresencePoll, m_iPresencePollMs, true);
		if (m_bStatePollEnabled)
			GetGame().GetCallqueue().CallLater(TickStatePoll, m_iStatePollMs, true);
		GetGame().GetCallqueue().CallLater(TickResponsePump, 500, true);
		HOB_WorldSimDebug.LogLifecycle("client", string.Format("started session=%1 presence=%2ms/%3 apply=%4 state=%5ms/%6",
			m_sSessionId, m_iPresencePollMs, m_bPresencePollEnabled, m_bPresenceApplyEnabled, m_iStatePollMs, m_bStatePollEnabled));
	}

	void Stop()
	{
		if (!m_bRunning)
			return;

		m_bRunning = false;
		if (s_Instance == this)
			s_Instance = null;
		ClearPresenceEntities();
		GetGame().GetCallqueue().Remove(TickPresencePoll);
		GetGame().GetCallqueue().Remove(TickStatePoll);
		GetGame().GetCallqueue().Remove(TickResponsePump);
		HOB_WorldSimDebug.LogLifecycle("client", "stopped");
		HOB_WorldSimDebug.FlushTraceFile();
	}

	protected void TickPresencePoll()
	{
		if (!m_bRunning || !m_bPresencePollEnabled)
			return;

		vector center = GetPlayerClusterCenter();
		string path = string.Format("/v1/worldsim/presence?x=%1&z=%2&radius=700&session=%3", center[0], center[2], m_sSessionId);
		HOB_RestClient.Get().QueueGet(path, "presence");
		m_fLastPollAt = GetGame().GetWorld().GetWorldTime();
	}

	protected void TickStatePoll()
	{
		if (!m_bRunning || !m_bStatePollEnabled)
			return;

		HOB_RestClient.Get().QueueGet(string.Format("/v1/worldsim/state?session=%1", m_sSessionId), "state");
		HOB_RestClient.Get().QueueGet(string.Format("/v1/worldsim/intel?player_id=%1", m_sSessionId), "intel");
		HOB_RestClient.Get().QueueGet(string.Format("/v1/worldsim/relations?investigated_by=%1", m_sSessionId), "relations");
		m_fLastPollAt = GetGame().GetWorld().GetWorldTime();
	}

	protected void TickResponsePump()
	{
		if (!m_bRunning)
			return;

		float pumpStart = GetGame().GetWorld().GetWorldTime();

		HOB_RestClient rest = HOB_RestClient.Get();
		string payload;
		if (rest.TryConsumeResponse("presence", payload))
		{
			m_sLastPresencePayload = payload;
			m_fLastSuccessAt = GetGame().GetWorld().GetWorldTime();
			ProcessPresencePayload(payload);
		}

		if (rest.TryConsumeResponse("state", payload))
		{
			m_sLastStatePayload = payload;
			m_fLastSuccessAt = GetGame().GetWorld().GetWorldTime();
			HOB_WorldSimDebug.LogTrace("state", string.Format("payload_bytes=%1", payload.Length()));
		}

		if (!rest.IsHealthy())
		{
			float now = GetGame().GetWorld().GetWorldTime();
			float outageS = (now - m_fLastSuccessAt) / 1000.0;
			if (outageS > m_iOpsCacheRetentionS)
			{
				HOB_WorldSimDebug.Log("health", string.Format("VPS degraded beyond ops cache window (%1s)", Math.Round(outageS)), LogLevel.WARNING);
			}
		}

		if (m_bPresenceDirty)
			ApplyPresenceFanout();

		float pumpMs = GetGame().GetWorld().GetWorldTime() - pumpStart;
		if (pumpMs > 200)
			HOB_WorldSimDebug.Log("pump", string.Format("TickResponsePump slow %1ms", Math.Round(pumpMs)), LogLevel.WARNING);

		HOB_WorldSimDebug.TickSummaryIfDue(rest.GetQueueDepth(), rest.GetConsecutiveFailures(), rest.IsHealthy(), m_sSessionId);
	}

	protected void ProcessPresencePayload(string payload)
	{
		float t0 = GetGame().GetWorld().GetWorldTime();
		m_LastPresence = HOB_PresenceJson.Parse(payload);
		if (!m_LastPresence)
		{
			m_iPresenceActors = 0;
			m_iPresenceSites = 0;
			m_iPresenceActivities = 0;
			m_iPresenceOvertActors = 0;
			HOB_WorldSimDebug.PresenceParseFailed(string.Format("bytes=%1", payload.Length()));
			return;
		}

		m_iPresenceActors = m_LastPresence.m_aActors.Count();
		m_iPresenceSites = m_LastPresence.m_aSites.Count();
		m_iPresenceActivities = m_LastPresence.m_aActivities.Count();
		m_iPresenceOvertActors = 0;
		foreach (HOB_PresenceActor actor : m_LastPresence.m_aActors)
		{
			if (!actor)
				continue;
			string cover = actor.m_sCoverState;
			cover.ToUpper();
			if (cover == "OVERT")
				m_iPresenceOvertActors++;
		}

		m_bPresenceDirty = true;

		float parseMs = GetGame().GetWorld().GetWorldTime() - t0;
		HOB_WorldSimDebug.PresenceParsed(m_iPresenceActors, m_iPresenceSites, m_iPresenceActivities, m_iPresenceOvertActors, parseMs);
	}

	protected void ApplyPresenceFanout()
	{
		if (!m_LastPresence)
		{
			m_bPresenceDirty = false;
			return;
		}

		if (!m_bPresenceApplyEnabled)
		{
			m_bPresenceDirty = false;
			HOB_WorldSimDebug.FeatureTiming("presence_apply_skipped", 0, m_iPresenceActors + m_iPresenceSites);
			return;
		}

		float t0 = GetGame().GetWorld().GetWorldTime();
		if (m_PresenceSpawner)
			m_PresenceSpawner.ApplySnapshot(m_LastPresence);
		if (m_ResponseManager)
			m_ResponseManager.ApplySnapshot(m_LastPresence);
		HOB_OnCallDispatchComponent dispatchComp = HOB_OnCallDispatchComponent.GetInstance();
		if (dispatchComp)
			dispatchComp.ApplySnapshot(m_LastPresence);
		HOB_AutoDoorLockManagerComponent autoDoors = HOB_AutoDoorLockManagerComponent.Get();
		if (autoDoors && autoDoors.m_bEnableDoorIntegration && autoDoors.m_bEnablePresenceSiteBinding)
			autoDoors.ApplyPresenceSnapshot(m_LastPresence);

		m_bPresenceDirty = false;
		float applyMs = GetGame().GetWorld().GetWorldTime() - t0;
		HOB_WorldSimDebug.FeatureTiming("presence_apply", applyMs, m_iPresenceActors + m_iPresenceSites);
	}

	protected void ClearPresenceEntities()
	{
		if (m_PresenceSpawner)
			m_PresenceSpawner.Shutdown();
		if (m_ResponseManager)
			m_ResponseManager.Shutdown();
		HOB_OnCallDispatchComponent dispatchComp = HOB_OnCallDispatchComponent.GetInstance();
		if (dispatchComp)
			dispatchComp.ClearRuntime();
		m_LastPresence = null;
		m_bPresenceDirty = false;
	}

	protected string BuildSessionId()
	{
		int worldTime = 0;
		BaseWorld world = GetGame().GetWorld();
		if (world)
			worldTime = world.GetWorldTime();
		return string.Format("hob-session-%1", worldTime);
	}

	protected void SendSessionStart()
	{
		string body = string.Format("{\"mission_id\":\"hciopsb\",\"map_id\":\"worthy_islands\",\"server_id\":\"%1\"}", m_sSessionId);
		HOB_RestClient.Get().QueuePostJson("/v1/worldsim/session/start", body, "session_start");
		HOB_WorldSimDebug.LogTrace("rest", "session/start queued");
	}

	string GetSessionId()
	{
		return m_sSessionId;
	}

	HOB_PresenceSnapshot GetLastPresenceSnapshot()
	{
		return m_LastPresence;
	}

	static HOB_WorldSimClient Get()
	{
		return s_Instance;
	}

	void ReportEvent(string eventType, string playerId, float x, float z, bool proof = false, int actorUid = -1, string siteId = "", string activityId = "")
	{
		string idem = string.Format("%1-%2-%3", m_sSessionId, eventType, GetGame().GetWorld().GetWorldTime());
		string actorField = "null";
		if (actorUid >= 0)
			actorField = actorUid.ToString();
		string siteField = "null";
		if (siteId != "")
			siteField = string.Format("\"%1\"", siteId);
		string activityField = "null";
		if (activityId != "")
			activityField = string.Format("\"%1\"", activityId);

		string payload = string.Format(
			"{\"idem_key\":\"%1\",\"type\":\"%2\",\"actor_uid\":%3,\"site_id\":%4,\"activity_id\":%5,\"player_id\":\"%6\",\"x\":%7,\"z\":%8,\"proof\":%9,\"details\":{}}",
			idem,
			eventType,
			actorField,
			siteField,
			activityField,
			playerId,
			x,
			z,
			proof
		);
		HOB_RestClient.Get().QueuePostJson("/v1/worldsim/events/report", payload, "event_report");
		HOB_WorldSimDebug.LogTrace("event", string.Format("report type=%1 player=%2", eventType, playerId));
	}

	void ReportObserve(string playerId, string note, int actorUid = -1, string activityId = "")
	{
		string actorField = "null";
		if (actorUid >= 0)
			actorField = actorUid.ToString();
		string activityField = "null";
		if (activityId != "")
			activityField = string.Format("\"%1\"", activityId);
		string payload = string.Format(
			"{\"player_id\":\"%1\",\"activity_id\":%2,\"actor_uid\":%3,\"note\":\"%4\"}",
			playerId,
			activityField,
			actorField,
			note
		);
		HOB_RestClient.Get().QueuePostJson("/v1/worldsim/intel/observe", payload, "observe");
	}

	void ReportSeizedPhone(string playerId, int actorUid)
	{
		string payload = string.Format("{\"actor_uid\":%1,\"player_id\":\"%2\"}", actorUid, playerId);
		HOB_RestClient.Get().QueuePostJson("/v1/worldsim/intel/seized-phone", payload, "seized_phone");
	}

	protected vector GetPlayerClusterCenter()
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return vector.Zero;

		autoptr array<int> ids = new array<int>;
		pm.GetPlayers(ids);
		if (ids.IsEmpty())
			return vector.Zero;

		vector center = vector.Zero;
		int counted = 0;
		foreach (int playerId : ids)
		{
			IEntity player = pm.GetPlayerControlledEntity(playerId);
			if (!player)
				continue;

			center += player.GetOrigin();
			counted++;
		}

		if (counted == 0)
			return vector.Zero;
		return center * (1.0 / counted);
	}
}
