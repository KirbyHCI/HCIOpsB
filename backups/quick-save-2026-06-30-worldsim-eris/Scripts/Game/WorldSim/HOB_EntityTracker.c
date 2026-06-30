//! Shared proximity despawn tracker for presence/response runtime entities.
class HOB_EntityTracker
{
	protected ref array<IEntity> m_aEntities;
	protected ref array<int> m_aKeepAliveM;
	protected ref array<float> m_aFarSinceS;
	protected float m_fSoftDespawnDistM;
	protected float m_fHardKeepAliveM;
	protected float m_fFarGraceS;

	void HOB_EntityTracker(float softDespawnDistM = 700, float hardKeepAliveM = 400, float farGraceS = 60)
	{
		m_aEntities = new array<IEntity>;
		m_aKeepAliveM = new array<int>;
		m_aFarSinceS = new array<float>;
		m_fSoftDespawnDistM = softDespawnDistM;
		m_fHardKeepAliveM = hardKeepAliveM;
		m_fFarGraceS = farGraceS;
	}

	void Register(IEntity entity, int keepAliveM = 400)
	{
		if (!entity)
			return;
		if (m_aEntities.Contains(entity))
			return;

		m_aEntities.Insert(entity);
		m_aKeepAliveM.Insert(keepAliveM);
		m_aFarSinceS.Insert(-1);
	}

	void Unregister(IEntity entity)
	{
		int idx = m_aEntities.Find(entity);
		if (idx < 0)
			return;
		RemoveIndex(idx);
	}

	void DeleteAll()
	{
		for (int i = m_aEntities.Count() - 1; i >= 0; i--)
		{
			IEntity ent = m_aEntities[i];
			if (ent)
				SCR_EntityHelper.DeleteEntityAndChildren(ent);
		}
		m_aEntities.Clear();
		m_aKeepAliveM.Clear();
		m_aFarSinceS.Clear();
	}

	void Tick()
	{
		float nowS = GetGame().GetWorld().GetWorldTime();
		for (int i = m_aEntities.Count() - 1; i >= 0; i--)
		{
			IEntity ent = m_aEntities[i];
			if (!ent)
			{
				RemoveIndex(i);
				continue;
			}

			vector pos = ent.GetOrigin();
			int keepAliveM = m_aKeepAliveM[i];
			if (IsAnyPlayerWithin(pos, keepAliveM))
			{
				m_aFarSinceS[i] = -1;
				continue;
			}

			if (IsAnyPlayerWithin(pos, m_fSoftDespawnDistM))
			{
				m_aFarSinceS[i] = -1;
				continue;
			}

			if (m_aFarSinceS[i] < 0)
				m_aFarSinceS[i] = nowS;
			if ((nowS - m_aFarSinceS[i]) < m_fFarGraceS)
				continue;

			if (!IsAnyPlayerWithin(pos, m_fHardKeepAliveM))
			{
				SCR_EntityHelper.DeleteEntityAndChildren(ent);
				RemoveIndex(i);
			}
		}
	}

	protected void RemoveIndex(int idx)
	{
		m_aEntities.Remove(idx);
		m_aKeepAliveM.Remove(idx);
		m_aFarSinceS.Remove(idx);
	}

	static bool IsAnyPlayerWithin(vector position, float radiusM)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return false;

		autoptr array<int> ids = new array<int>;
		pm.GetPlayers(ids);
		foreach (int id : ids)
		{
			IEntity player = pm.GetPlayerControlledEntity(id);
			if (!player)
				continue;
			if (vector.Distance(position, player.GetOrigin()) <= radiusM)
				return true;
		}

		return false;
	}

	static IEntity SpawnAt(ResourceName prefab, vector position)
	{
		if (prefab == ResourceName.Empty)
			return null;

		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = position;
		IEntity entity = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (entity)
			HFB_VehiclePoliceLightsHelper.TryEnableAlwaysOn(entity);
		return entity;
	}
}

