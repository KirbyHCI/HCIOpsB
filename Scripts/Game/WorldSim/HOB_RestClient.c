class HOB_RestRequest : Managed
{
	string m_sMethod;
	string m_sPath;
	string m_sPayload;
	string m_sReason;
	string m_sId;
	int m_iAttempts;
	float m_fNextTryAt;
	float m_fDispatchedAt;

	void HOB_RestRequest(string method, string path, string payload, string reason, string reqId)
	{
		m_sMethod = method;
		m_sPath = path;
		m_sPayload = payload;
		m_sReason = reason;
		m_sId = reqId;
		m_iAttempts = 0;
		m_fNextTryAt = 0;
	}
}

class HOB_RestRequestCallback : RestCallback
{
	protected HOB_RestClient m_Client;
	protected ref HOB_RestRequest m_Request;

	void HOB_RestRequestCallback(HOB_RestClient client, HOB_RestRequest request)
	{
		m_Client = client;
		m_Request = request;
	}

	override void OnError(int errorCode)
	{
		if (m_Client)
			m_Client.OnRequestError(m_Request, errorCode);
	}

	override void OnTimeout()
	{
		if (m_Client)
			m_Client.OnRequestTimeout(m_Request);
	}

	override void OnSuccess(string data, int dataSize)
	{
		if (m_Client)
			m_Client.OnRequestSuccess(m_Request, data, dataSize);
	}
}

//! Async RestApi client with queued retry/backoff and replay behavior.
class HOB_RestClient : Managed
{
	protected static ref HOB_RestClient s_Instance;

	protected RestApi m_RestApi;
	protected RestContext m_Context;
	protected string m_sBaseUrl;
	protected string m_sToken;
	protected bool m_bHealthy;
	protected bool m_bQueuePumpStarted;

	protected int m_iReqCounter;
	protected ref array<ref HOB_RestRequest> m_aQueue;
	protected ref map<string, string> m_mLastResponseByReason;
	protected ref map<string, float> m_mLastResponseAtByReason;

	protected ref HOB_RestRequest m_ActiveRequest;
	protected int m_iConsecutiveFailures;

	static HOB_RestClient Get()
	{
		if (!s_Instance)
			s_Instance = new HOB_RestClient();
		return s_Instance;
	}

	void HOB_RestClient()
	{
		m_bHealthy = true;
		m_iReqCounter = 0;
		m_iConsecutiveFailures = 0;
		m_aQueue = new array<ref HOB_RestRequest>;
		m_mLastResponseByReason = new map<string, string>;
		m_mLastResponseAtByReason = new map<string, float>;
	}

	void Configure(string baseUrl)
	{
		m_sBaseUrl = baseUrl;
		if (!m_RestApi)
			m_RestApi = GetGame().GetRestApi();

		if (m_RestApi && m_sBaseUrl != "")
			m_Context = m_RestApi.GetContext(m_sBaseUrl);

		EnsureQueuePump();
	}

	void SetToken(string token)
	{
		m_sToken = token;
	}

	bool IsHealthy()
	{
		return m_bHealthy;
	}

	void QueueGet(string path, string reason = "")
	{
		QueueRequest("GET", path, "", reason);
	}

	void QueuePostJson(string path, string payload, string reason = "")
	{
		QueueRequest("POST", path, payload, reason);
	}

	bool TryConsumeResponse(string reason, out string payload)
	{
		payload = "";
		if (!m_mLastResponseByReason)
			return false;
		if (!m_mLastResponseByReason.Contains(reason))
			return false;

		payload = m_mLastResponseByReason.Get(reason);
		m_mLastResponseByReason.Remove(reason);
		m_mLastResponseAtByReason.Remove(reason);
		return true;
	}

	void QueueRequest(string method, string path, string payload, string reason = "")
	{
		if (m_sBaseUrl == "")
			return;

		if (reason == "")
			reason = "request";
		m_iReqCounter++;
		string reqId = string.Format("hob-%1", m_iReqCounter);
		ref HOB_RestRequest req = new HOB_RestRequest(method, path, payload, reason, reqId);
		m_aQueue.Insert(req);
		HOB_WorldSimDebug.RestQueued(reqId, method, path, reason, m_aQueue.Count());
	}

	int GetQueueDepth()
	{
		if (!m_aQueue)
			return 0;
		return m_aQueue.Count();
	}

	int GetConsecutiveFailures()
	{
		return m_iConsecutiveFailures;
	}

	protected void EnsureQueuePump()
	{
		if (m_bQueuePumpStarted)
			return;
		m_bQueuePumpStarted = true;
		GetGame().GetCallqueue().CallLater(PumpQueue, 250, true);
	}

	protected string BuildAuthedPath(string rawPath)
	{
		if (m_sToken == "")
			return rawPath;
		if (rawPath.Contains("?"))
			return string.Format("%1&t=%2", rawPath, m_sToken);
		return string.Format("%1?t=%2", rawPath, m_sToken);
	}

	protected void PumpQueue()
	{
		HOB_WorldSimDebug.TickRestStallWatch();

		if (m_sBaseUrl == "" || !m_Context || m_ActiveRequest)
			return;
		if (!m_aQueue || m_aQueue.IsEmpty())
			return;

		float now = GetGame().GetWorld().GetWorldTime();
		ref HOB_RestRequest req = m_aQueue[0];
		if (req.m_fNextTryAt > 0 && now < req.m_fNextTryAt)
			return;

		string path = BuildAuthedPath(req.m_sPath);
		ref HOB_RestRequestCallback cb = new HOB_RestRequestCallback(this, req);
		int rc = -1;
		if (req.m_sMethod == "POST")
			rc = m_Context.POST(cb, path, req.m_sPayload);
		else
			rc = m_Context.GET(cb, path);

		if (rc < 0)
		{
			HOB_WorldSimDebug.RestDispatchFailed(req.m_sId, req.m_sPath, req.m_sReason);
			ScheduleRetry(req, "dispatch_error");
			return;
		}

		req.m_fDispatchedAt = now;
		m_ActiveRequest = req;
		HOB_WorldSimDebug.RestDispatched(req.m_sId, req.m_sMethod, req.m_sPath, req.m_sReason);
	}

	protected void ScheduleRetry(HOB_RestRequest req, string reason)
	{
		if (!req)
			return;

		req.m_iAttempts++;
		if (req.m_iAttempts >= 6)
		{
			if (!m_aQueue.IsEmpty() && m_aQueue[0] == req)
				m_aQueue.Remove(0);
			m_ActiveRequest = null;
			m_iConsecutiveFailures++;
			m_bHealthy = m_iConsecutiveFailures < 4;
			HOB_WorldSimDebug.RestDropped(req.m_sId, req.m_sReason, reason);
			HOB_WorldSimDebug.LogHealth(m_bHealthy, m_iConsecutiveFailures, GetQueueDepth());
			return;
		}

		float now = GetGame().GetWorld().GetWorldTime();
		float backoffMs = Math.Pow(2, req.m_iAttempts) * 500;
		req.m_fNextTryAt = now + Math.Clamp(backoffMs, 500, 12000);
		m_iConsecutiveFailures++;
		m_bHealthy = m_iConsecutiveFailures < 4;
		m_ActiveRequest = null;
		HOB_WorldSimDebug.RestRetry(req.m_sId, req.m_sReason, req.m_iAttempts, reason);
		HOB_WorldSimDebug.LogHealth(m_bHealthy, m_iConsecutiveFailures, GetQueueDepth());
	}

	void OnRequestSuccess(HOB_RestRequest req, string data, int dataSize)
	{
		if (!req)
			return;

		float latencyMs = 0;
		if (req.m_fDispatchedAt > 0)
			latencyMs = GetGame().GetWorld().GetWorldTime() - req.m_fDispatchedAt;

		if (!m_aQueue.IsEmpty() && m_aQueue[0] == req)
			m_aQueue.Remove(0);
		m_ActiveRequest = null;
		m_iConsecutiveFailures = 0;
		m_bHealthy = true;

		HOB_WorldSimDebug.RestCompleted(req.m_sId, req.m_sReason, true, 0, dataSize, latencyMs);
		HOB_WorldSimDebug.LogHealth(m_bHealthy, m_iConsecutiveFailures, GetQueueDepth());

		if (!m_mLastResponseByReason)
			return;
		m_mLastResponseByReason.Set(req.m_sReason, data);
		m_mLastResponseAtByReason.Set(req.m_sReason, GetGame().GetWorld().GetWorldTime());
	}

	void OnRequestError(HOB_RestRequest req, int errorCode)
	{
		float latencyMs = 0;
		if (req && req.m_fDispatchedAt > 0)
			latencyMs = GetGame().GetWorld().GetWorldTime() - req.m_fDispatchedAt;

		if (req)
			HOB_WorldSimDebug.RestCompleted(req.m_sId, req.m_sReason, false, errorCode, 0, latencyMs);

		ScheduleRetry(req, "http_error");
	}

	void OnRequestTimeout(HOB_RestRequest req)
	{
		float latencyMs = 0;
		if (req && req.m_fDispatchedAt > 0)
			latencyMs = GetGame().GetWorld().GetWorldTime() - req.m_fDispatchedAt;

		if (req)
			HOB_WorldSimDebug.RestCompleted(req.m_sId, req.m_sReason, false, 0, 0, latencyMs);

		ScheduleRetry(req, "timeout");
	}

	void LogHealthProbe()
	{
		if (m_sBaseUrl == "")
		{
			HOB_WorldSimDebug.Log("rest", "base URL missing", LogLevel.WARNING);
			return;
		}

		string auth = "token from profile/env";
		if (m_sToken != "")
			auth = "token override set";
		HOB_WorldSimDebug.LogLifecycle("rest_ready", string.Format("url=%1 auth=%2", m_sBaseUrl, auth));
	}
}
