//! Tracks HCI FM-capable vehicles (AudioSystem host — no CarRadio4All).
class HOB_VehicleBulletinRadioRegistry
{
	protected static ref array<IEntity> s_aVehicles;
	protected static ref array<ref HOB_FmRadioListenerEntry> s_aListeners;

	static void Register(IEntity vehicle)
	{
		if (!vehicle)
			return;

		if (!s_aVehicles)
			s_aVehicles = new array<IEntity>;

		if (s_aVehicles.Contains(vehicle))
			return;

		s_aVehicles.Insert(vehicle);
	}

	static void Unregister(IEntity vehicle)
	{
		if (!vehicle || !s_aVehicles)
			return;

		int idx = s_aVehicles.Find(vehicle);
		if (idx >= 0)
			s_aVehicles.Remove(idx);
	}

	static void RegisterListener(IEntity entity, float radiusM)
	{
		if (!entity)
			return;

		if (!s_aListeners)
			s_aListeners = new array<ref HOB_FmRadioListenerEntry>;

		foreach (HOB_FmRadioListenerEntry entry : s_aListeners)
		{
			if (entry && entry.m_Entity == entity)
			{
				entry.m_fRadiusM = radiusM;
				return;
			}
		}

		s_aListeners.Insert(new HOB_FmRadioListenerEntry(entity, radiusM));
	}

	static bool IsRegistered(IEntity vehicle)
	{
		if (!vehicle || !s_aVehicles)
			return false;

		return s_aVehicles.Contains(vehicle);
	}

	static IEntity GetRadioHost(IEntity listener)
	{
		if (!listener)
			return null;

		IEntity vehicle = GetListenerVehicle(listener);
		if (vehicle)
			return vehicle;

		return GetNearestListenerHost(listener);
	}

	static IEntity GetListenerVehicle(IEntity listener)
	{
		if (!listener)
			return null;

		SCR_CompartmentAccessComponent access =
			SCR_CompartmentAccessComponent.Cast(listener.FindComponent(SCR_CompartmentAccessComponent));
		if (!access)
			return null;

		IEntity vehicle = access.GetVehicle();
		if (!vehicle)
			return null;

		if (IsRegistered(vehicle))
			return vehicle;

		if (HOB_VehicleFmRadioHelper.IsRoadFmVehicle(vehicle))
			return vehicle;

		return null;
	}

	protected static IEntity GetNearestListenerHost(IEntity listener)
	{
		if (!listener || !s_aListeners)
			return null;

		vector pos = listener.GetOrigin();
		IEntity best = null;
		float bestDist = -1;

		foreach (HOB_FmRadioListenerEntry entry : s_aListeners)
		{
			if (!entry || !entry.m_Entity)
				continue;

			float radius = Math.Max(2.0, entry.m_fRadiusM);
			float dist = vector.Distance(pos, entry.m_Entity.GetOrigin());
			if (dist > radius)
				continue;

			if (!best || dist < bestDist)
			{
				best = entry.m_Entity;
				bestDist = dist;
			}
		}

		return best;
	}

	static void PurgeInvalid()
	{
		if (s_aVehicles)
		{
			for (int i = s_aVehicles.Count() - 1; i >= 0; i--)
			{
				if (!s_aVehicles[i])
					s_aVehicles.Remove(i);
			}
		}

		if (s_aListeners)
		{
			for (int j = s_aListeners.Count() - 1; j >= 0; j--)
			{
				HOB_FmRadioListenerEntry entry = s_aListeners[j];
				if (!entry || !entry.m_Entity)
					s_aListeners.Remove(j);
			}
		}
	}
}
