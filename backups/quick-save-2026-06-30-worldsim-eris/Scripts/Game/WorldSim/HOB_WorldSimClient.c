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
	protected ref HOB_PresenceSnapshot m_LastPresence;
	protected ref HOB_PresenceSpawner m_PresenceSpawner;
	protected ref HOB_ResponseManager m_ResponseManager;

	void Configure(int presencePollMs, int statePollMs, int opsCacheRetentionS = 600, int replayRetentionS = 3600)
	{
		m_iPresencePollMs = Math.Max(500, presencePollMs);
		m_iStatePollMs = Math.Max(500, statePollMs);
		m_iOpsCacheRetentionS = Math.Max(60, opsCacheRetentionS);
		m_iReplayRetentionS = Math.Max(300, replayRetentionS);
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
		SendSessionStart();
		GetGame().GetCallqueue().CallLater(TickPresencePoll, m_iPresencePollMs, true);
		GetGame().GetCallqueue().CallLater(TickStatePoll, m_iStatePollMs, true);
		GetGame().GetCallqueue().CallLater(TickResponsePump, 500, true);
		Print(string.Format("[HOB] WorldSimClient started (presence=%1ms state=%2ms)", m_iPresencePollMs, m_iStatePollMs));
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
		Print("[HOB] WorldSimClient stopped");
	}

	protected void TickPresencePoll()
	{
		if (!m_bRunning)
			return;

		vector center = GetPlayerClusterCenter();
		string path = string.Format("/v1/worldsim/presence?x=%1&z=%2&radius=700&session=%3", center[0], center[2], m_sSessionId);
		HOB_RestClient.Get().QueueGet(path, "presence");
		m_fLastPollAt = GetGame().GetWorld().GetWorldTime();
	}

	protected void TickStatePoll()
	{
		if (!m_bRunning)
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
		}

		if (!rest.IsHealthy())
		{
			float now = GetGame().GetWorld().GetWorldTime();
			float outageS = (now - m_fLastSuccessAt) / 1000.0;
			if (outageS > m_iOpsCacheRetentionS)
			{
				Print("[HOB] WorldSimClient: VPS degraded beyond ops cache retention window", LogLevel.WARNING);
			}
		}

		if (m_LastPresence)
		{
			if (m_PresenceSpawner)
				m_PresenceSpawner.ApplySnapshot(m_LastPresence);
			if (m_ResponseManager)
				m_ResponseManager.ApplySnapshot(m_LastPresence);
			HOB_OnCallDispatchComponent dispatchComp = HOB_OnCallDispatchComponent.GetInstance();
			if (dispatchComp)
				dispatchComp.ApplySnapshot(m_LastPresence);
			HOB_AutoDoorLockManagerComponent autoDoors = HOB_AutoDoorLockManagerComponent.Get();
			if (autoDoors)
				autoDoors.ApplyPresenceSnapshot(m_LastPresence);
		}
	}

	protected void ProcessPresencePayload(string payload)
	{
		m_LastPresence = HOB_PresenceJson.Parse(payload);
		if (!m_LastPresence)
		{
			m_iPresenceActors = 0;
			m_iPresenceSites = 0;
			m_iPresenceActivities = 0;
			m_iPresenceOvertActors = 0;
			Print("[HOB] Presence snapshot parse failed", LogLevel.WARNING);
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

		if (m_PresenceSpawner)
			m_PresenceSpawner.ApplySnapshot(m_LastPresence);
		if (m_ResponseManager)
			m_ResponseManager.ApplySnapshot(m_LastPresence);
		HOB_OnCallDispatchComponent dispatchComp = HOB_OnCallDispatchComponent.GetInstance();
		if (dispatchComp)
			dispatchComp.ApplySnapshot(m_LastPresence);
		HOB_AutoDoorLockManagerComponent autoDoors = HOB_AutoDoorLockManagerComponent.Get();
		if (autoDoors)
			autoDoors.ApplyPresenceSnapshot(m_LastPresence);

		Print(
			string.Format(
				"[HOB] Presence snapshot actors=%1 overt=%2 sites=%3 activities=%4",
				m_iPresenceActors,
				m_iPresenceOvertActors,
				m_iPresenceSites,
				m_iPresenceActivities
			)
		);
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
	}

	string GetSessionId()
	{
		return m_sSessionId;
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
