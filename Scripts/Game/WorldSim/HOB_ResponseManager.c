//! Spawns and advances emergency/PMC response activities from worldsim presence data.
class HOB_ResponseRuntime : Managed
{
	string m_sActivityId;
	string m_sStatus;
	vector m_vFrom;
	vector m_vTarget;
	ref array<IEntity> m_aResponders;
	IEntity m_Vehicle;

	void HOB_ResponseRuntime()
	{
		m_aResponders = new array<IEntity>;
	}
}

class HOB_ResponseManager
{
	protected ref HOB_EntityTracker m_Tracker;
	protected ref map<string, ref HOB_ResponseRuntime> m_mRuntimes;
	protected float m_fManifestRadiusM = 950.0;

	void HOB_ResponseManager()
	{
		m_Tracker = new HOB_EntityTracker(1100, 520, 70);
		m_mRuntimes = new map<string, ref HOB_ResponseRuntime>;
	}

	void Shutdown()
	{
		foreach (string id, HOB_ResponseRuntime runtime : m_mRuntimes)
			DeleteRuntime(runtime);
		m_mRuntimes.Clear();
		m_Tracker.DeleteAll();
	}

	void ApplySnapshot(HOB_PresenceSnapshot snapshot)
	{
		if (!snapshot)
			return;

		int respondersBefore = CountResponders();

		autoptr array<string> activeResponseIds = new array<string>;
		foreach (HOB_PresenceActivity act : snapshot.m_aActivities)
		{
			if (!act || !act.IsResponse())
				continue;
			if (act.m_sStatus != "scheduled" && act.m_sStatus != "active")
				continue;

			activeResponseIds.Insert(act.m_sId);
			EnsureRuntime(act);
		}

		autoptr array<string> existingKeys = new array<string>;
		foreach (string existingId, HOB_ResponseRuntime existingRt : m_mRuntimes)
			existingKeys.Insert(existingId);
		foreach (string existing : existingKeys)
		{
			if (activeResponseIds.Find(existing) >= 0)
				continue;

			HOB_ResponseRuntime staleRt;
			if (m_mRuntimes.Find(existing, staleRt))
				DeleteRuntime(staleRt);
			m_mRuntimes.Remove(existing);
		}

		foreach (string rtId, HOB_ResponseRuntime rt : m_mRuntimes)
			TickRuntime(rt);

		m_Tracker.Tick();
		HOB_WorldSimDebug.ResponseStats(m_mRuntimes.Count(), CountResponders() - respondersBefore);
	}

	protected int CountResponders()
	{
		int total = 0;
		foreach (string id, HOB_ResponseRuntime rt : m_mRuntimes)
		{
			if (!rt || !rt.m_aResponders)
				continue;
			total += rt.m_aResponders.Count();
		}
		return total;
	}

	protected void EnsureRuntime(HOB_PresenceActivity act)
	{
		vector actPos = SurfacePos(act.GetPos());
		if (!HOB_EntityTracker.IsAnyPlayerWithin(actPos, m_fManifestRadiusM))
			return;

		HOB_ResponseRuntime rt;
		if (!m_mRuntimes.Find(act.m_sId, rt) || !rt)
		{
			rt = new HOB_ResponseRuntime();
			rt.m_sActivityId = act.m_sId;
			m_mRuntimes.Set(act.m_sId, rt);
		}

		rt.m_sStatus = act.m_sStatus;
		rt.m_vTarget = actPos;
		if (act.m_Responder)
			rt.m_vFrom = SurfacePos(Vector(act.m_Responder.m_fFromX, 0, act.m_Responder.m_fFromZ));
		else
			rt.m_vFrom = actPos;

		if (rt.m_aResponders.Count() > 0 || rt.m_Vehicle)
			return;

		string kind = act.m_sType;
		string vehicleHint = "";
		int threatTier = 1;
		int unitCount = 2;
		if (act.m_Responder)
		{
			if (!act.m_Responder.m_sKind.IsEmpty())
				kind = act.m_Responder.m_sKind;
			vehicleHint = act.m_Responder.m_sVehicleKind;
			threatTier = Math.Clamp(act.m_Responder.m_iThreatTier, 1, 5);
			if (act.m_Responder.m_iUnitCount > 0)
				unitCount = Math.Clamp(act.m_Responder.m_iUnitCount, 1, 8);
		}

		ResourceName vehiclePrefab;
		ResourceName unitPrefab;
		if (!HOB_FactionRegistry.ResolveResponder(kind, vehicleHint, threatTier, vehiclePrefab, unitPrefab))
			return;

		vector spawnCenter = rt.m_vFrom;
		if (vehiclePrefab != ResourceName.Empty)
		{
			rt.m_Vehicle = HOB_EntityTracker.SpawnAt(vehiclePrefab, spawnCenter);
			if (rt.m_Vehicle)
				m_Tracker.Register(rt.m_Vehicle, 520);
		}

		if (unitPrefab == ResourceName.Empty)
			return;

		for (int i = 0; i < unitCount; i++)
		{
			vector offset = Vector(Math.RandomFloat(-4, 4), 0, Math.RandomFloat(-4, 4));
			vector spawn = SurfacePos(spawnCenter + offset);
			IEntity responder = HOB_EntityTracker.SpawnAt(unitPrefab, spawn);
			if (!responder)
				continue;

			HOB_AIHelper.ActivateAI(responder);
			m_Tracker.Register(responder, 500);
			rt.m_aResponders.Insert(responder);
		}
	}

	protected void TickRuntime(HOB_ResponseRuntime rt)
	{
		if (!rt)
			return;

		if (rt.m_Vehicle && rt.m_sStatus == "active")
			HOB_AIHelper.MoveToward(rt.m_Vehicle, rt.m_vTarget, 6.0);

		foreach (IEntity responder : rt.m_aResponders)
		{
			if (!responder)
				continue;
			if (rt.m_sStatus == "active")
				HOB_AIHelper.MoveToward(responder, rt.m_vTarget, 5.0);
			else
				HOB_AIHelper.MoveToward(responder, rt.m_vFrom, 3.0);
		}
	}

	protected void DeleteRuntime(HOB_ResponseRuntime rt)
	{
		if (!rt)
			return;

		if (rt.m_Vehicle)
			SCR_EntityHelper.DeleteEntityAndChildren(rt.m_Vehicle);
		rt.m_Vehicle = null;

		foreach (IEntity responder : rt.m_aResponders)
		{
			if (responder)
				SCR_EntityHelper.DeleteEntityAndChildren(responder);
		}
		rt.m_aResponders.Clear();
	}

	protected vector SurfacePos(vector pos)
	{
		float y = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		return Vector(pos[0], y + 0.05, pos[2]);
	}
}

