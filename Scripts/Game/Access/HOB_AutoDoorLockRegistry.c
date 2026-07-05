//! Tracks Breachable Doors locks, clusters nearby doors, maps WorldSim sites to keys.
class HOB_DoorClusterRuntime : Managed
{
	string m_sClusterId;
	vector m_vCentroid;
	float m_fBdLockId;
	string m_sKeyId;
	ref array<IEntity> m_aDoors;

	void HOB_DoorClusterRuntime()
	{
		m_aDoors = new array<IEntity>;
	}
}

class HOB_AutoDoorLockRegistry
{
	protected static const float CLUSTER_RADIUS_M = 22.0;
	protected static const float SITE_BIND_RADIUS_M = 48.0;

	protected static ref map<string, ref HOB_DoorClusterRuntime> s_mClusters;
	protected static ref map<string, float> s_mSiteToLockId;
	protected static ref map<string, string> s_mSiteToKeyId;
	protected static ref map<IEntity, string> s_mDoorToClusterId;
	protected static ref map<IEntity, bool> s_mProcessedDoors;
	protected static ref array<IEntity> s_aScanHits;

	protected static int s_iResidentialChance = 92;
	protected static int s_iCommercialChance = 58;
	protected static int s_iPublicChance = 18;
	protected static int s_iDefaultChance = 85;
	protected static int s_iGateChance = 5;

	static void Configure(int residentialChance, int commercialChance, int publicChance, int defaultChance, int gateChance)
	{
		s_iResidentialChance = Math.Clamp(residentialChance, 0, 100);
		s_iCommercialChance = Math.Clamp(commercialChance, 0, 100);
		s_iPublicChance = Math.Clamp(publicChance, 0, 100);
		s_iDefaultChance = Math.Clamp(defaultChance, 0, 100);
		s_iGateChance = Math.Clamp(gateChance, 0, 100);
	}

	static int ResolveLockChancePercent(IEntity doorEntity)
	{
		if (!doorEntity)
			return s_iDefaultChance;

		string prefabPath = HOB_AutoDoorLockRegistry.ResolvePrefabPath(doorEntity);
		if (prefabPath == "")
			return s_iDefaultChance;

		string upper = prefabPath;
		upper.ToUpper();

		if (IsGateOrFence(upper))
			return s_iGateChance;
		if (IsResidential(upper))
			return s_iResidentialChance;
		if (IsCommercial(upper))
			return s_iCommercialChance;
		if (IsPublicIndustrial(upper))
			return s_iPublicChance;

		IEntity parent = doorEntity.GetParent();
		if (parent)
		{
			string parentPath = ResolvePrefabPath(parent);
			parentPath.ToUpper();
			if (IsResidential(parentPath))
				return s_iResidentialChance;
			if (IsCommercial(parentPath))
				return s_iCommercialChance;
			if (IsPublicIndustrial(parentPath))
				return s_iPublicChance;
			if (IsGateOrFence(parentPath))
				return s_iGateChance;
		}

		return s_iDefaultChance;
	}

	static void ScanNearPositions(notnull array<vector> centers, float radiusM)
	{
		if (!Replication.IsServer() || SCR_Global.IsEditMode())
			return;

		EnsureMaps();
		if (!s_aScanHits)
			s_aScanHits = new array<IEntity>;

		foreach (vector center : centers)
		{
			s_aScanHits.Clear();
			GetGame().GetWorld().QueryEntitiesBySphere(
				center,
				radiusM,
				null,
				FilterBdLockEntity,
				EQueryEntitiesFlags.STATIC
			);

			foreach (IEntity doorEntity : s_aScanHits)
			{
				ICR_LockComponent lockComp = ICR_LockComponent.Cast(doorEntity.FindComponent(ICR_LockComponent));
				if (lockComp)
					OnLockComponentCreated(doorEntity, lockComp);
			}
		}
	}

	static void OnLockComponentCreated(IEntity doorEntity, ICR_LockComponent lockComponent)
	{
		if (!Replication.IsServer() || SCR_Global.IsEditMode() || !doorEntity || !lockComponent)
			return;

		if (s_mProcessedDoors && s_mProcessedDoors.Contains(doorEntity))
			return;

		// DoorComponent is engine-native (not moddable). BD creates the lock first; we keep it only if policy allows.
		int chance = ResolveLockChancePercent(doorEntity);
		if (PolicyRollBucket(doorEntity) >= chance)
		{
			HOB_BreachableDoorBridge.NotifyUnlocked(doorEntity, "hob_policy");
			MarkDoorProcessed(doorEntity);
			return;
		}

		EnsureMaps();
		vector pos = doorEntity.GetOrigin();
		ref HOB_DoorClusterRuntime cluster = FindOrCreateCluster(pos);
		if (!cluster)
		{
			MarkDoorProcessed(doorEntity);
			return;
		}

		lockComponent.HOB_AssignLockId(cluster.m_fBdLockId);
		if (cluster.m_aDoors.Find(doorEntity) < 0)
			cluster.m_aDoors.Insert(doorEntity);
		s_mDoorToClusterId.Set(doorEntity, cluster.m_sClusterId);
		MarkDoorProcessed(doorEntity);
	}

	protected static bool FilterBdLockEntity(IEntity entity)
	{
		if (!entity)
			return false;

		if (s_mProcessedDoors && s_mProcessedDoors.Contains(entity))
			return false;

		if (!ICR_LockComponent.Cast(entity.FindComponent(ICR_LockComponent)))
			return false;

		if (!s_aScanHits)
			s_aScanHits = new array<IEntity>;

		s_aScanHits.Insert(entity);
		return true;
	}

	protected static void MarkDoorProcessed(IEntity doorEntity)
	{
		EnsureMaps();
		if (!s_mProcessedDoors)
			s_mProcessedDoors = new map<IEntity, bool>;
		s_mProcessedDoors.Set(doorEntity, true);
	}

	static void ApplyPresenceSites(notnull array<ref HOB_PresenceSite> sites)
	{
		if (!Replication.IsServer() || SCR_Global.IsEditMode())
			return;

		EnsureMaps();
		HOB_DoorRegistryComponent registry = HOB_DoorRegistryComponent.Get();
		if (!registry)
			return;

		foreach (HOB_PresenceSite site : sites)
		{
			if (!site || site.m_sId.IsEmpty())
				continue;

			float lockId;
			string keyId;
			if (!FindNearestClusterKey(site.GetPos(), lockId, keyId))
				continue;

			keyId = string.Format("site-%1", site.m_sId);
			s_mSiteToLockId.Set(site.m_sId, lockId);
			s_mSiteToKeyId.Set(site.m_sId, keyId);
			registry.RegisterSiteBdKey(site.m_sId, keyId, lockId);
		}
	}

	static bool TryGetSiteLock(string siteId, out string keyId, out float lockId)
	{
		keyId = "";
		lockId = 0;
		if (!s_mSiteToKeyId || siteId.IsEmpty())
			return false;

		if (!s_mSiteToKeyId.Find(siteId, keyId) || keyId == "")
			return false;
		if (!s_mSiteToLockId.Find(siteId, lockId))
			return false;
		return true;
	}

	static bool FindNearestClusterKey(vector pos, out float lockId, out string keyId)
	{
		lockId = 0;
		keyId = "";
		if (!s_mClusters || s_mClusters.Count() == 0)
			return false;

		float bestDist = SITE_BIND_RADIUS_M;
		ref HOB_DoorClusterRuntime bestCluster;

		foreach (string clusterId, HOB_DoorClusterRuntime cluster : s_mClusters)
		{
			if (!cluster)
				continue;
			float dist = vector.DistanceXZ(pos, cluster.m_vCentroid);
			if (dist > bestDist)
				continue;
			bestDist = dist;
			bestCluster = cluster;
		}

		if (!bestCluster)
			return false;

		lockId = bestCluster.m_fBdLockId;
		keyId = bestCluster.m_sKeyId;
		return true;
	}

	protected static void EnsureMaps()
	{
		if (!s_mClusters)
			s_mClusters = new map<string, ref HOB_DoorClusterRuntime>;
		if (!s_mSiteToLockId)
			s_mSiteToLockId = new map<string, float>;
		if (!s_mSiteToKeyId)
			s_mSiteToKeyId = new map<string, string>;
		if (!s_mDoorToClusterId)
			s_mDoorToClusterId = new map<IEntity, string>;
		if (!s_mProcessedDoors)
			s_mProcessedDoors = new map<IEntity, bool>;
	}

	protected static ref HOB_DoorClusterRuntime FindOrCreateCluster(vector pos)
	{
		EnsureMaps();

		foreach (string clusterId, HOB_DoorClusterRuntime cluster : s_mClusters)
		{
			if (!cluster)
				continue;
			if (vector.DistanceXZ(pos, cluster.m_vCentroid) <= CLUSTER_RADIUS_M)
			{
				cluster.m_vCentroid = LerpCentroid(cluster.m_vCentroid, pos, cluster.m_aDoors.Count());
				return cluster;
			}
		}

		ref HOB_DoorClusterRuntime created = new HOB_DoorClusterRuntime();
		created.m_sClusterId = BuildClusterId(pos);
		created.m_vCentroid = pos;
		created.m_fBdLockId = HashPosToLockId(pos);
		created.m_sKeyId = string.Format("cluster-%1", created.m_sClusterId);
		s_mClusters.Set(created.m_sClusterId, created);
		return created;
	}

	protected static vector LerpCentroid(vector current, vector sample, int existingDoorCount)
	{
		float weight = 1.0 / (existingDoorCount + 1);
		return Vector(
			current[0] + (sample[0] - current[0]) * weight,
			current[1] + (sample[1] - current[1]) * weight,
			current[2] + (sample[2] - current[2]) * weight
		);
	}

	protected static string BuildClusterId(vector pos)
	{
		int cellX = Math.Round(pos[0] / 32.0);
		int cellZ = Math.Round(pos[2] / 32.0);
		return string.Format("%1_%2", cellX, cellZ);
	}

	protected static int ModPositive(int value, int modulus)
	{
		if (modulus <= 0)
			return 0;

		int remainder = value - (value / modulus) * modulus;
		if (remainder < 0)
			remainder = remainder + modulus;
		return remainder;
	}

	protected static float HashPosToLockId(vector pos)
	{
		int cellX = Math.Round(pos[0] / 8.0);
		int cellZ = Math.Round(pos[2] / 8.0);
		int hash = cellX * 73856093 + cellZ * 19349663;
		if (hash < 0)
			hash = -hash;
		float lockId = ModPositive(hash, 59000) + 1000;
		return lockId;
	}

	//! Stable 0–99 bucket per door entity for lock-chance policy (independent of BD prefab defaults).
	protected static int PolicyRollBucket(IEntity doorEntity)
	{
		vector pos = doorEntity.GetOrigin();
		int cellX = Math.Round(pos[0] * 4.0);
		int cellZ = Math.Round(pos[2] * 4.0);
		int cellY = Math.Round(pos[1] * 4.0);
		int hash = cellX * 73856093 + cellZ * 19349663 + cellY * 83492791;
		if (hash < 0)
			hash = -hash;
		return ModPositive(hash, 100);
	}

	protected static string ResolvePrefabPath(IEntity entity)
	{
		if (!entity)
			return "";

		EntityPrefabData prefabData = entity.GetPrefabData();
		if (!prefabData)
			return "";

		ResourceName prefab = prefabData.GetPrefabName();
		if (prefab == ResourceName.Empty)
			return "";

		return prefab;
	}

	protected static bool IsGateOrFence(string upperPath)
	{
		return upperPath.Contains("GATE") || upperPath.Contains("FENCE") || upperPath.Contains("BARGATE");
	}

	protected static bool IsResidential(string upperPath)
	{
		return upperPath.Contains("HOUSE") || upperPath.Contains("HOME") || upperPath.Contains("VILLA")
			|| upperPath.Contains("APART") || upperPath.Contains("RESID") || upperPath.Contains("CABIN")
			|| upperPath.Contains("COTTAGE") || upperPath.Contains("LODGE") || upperPath.Contains("HAYLOFT");
	}

	protected static bool IsCommercial(string upperPath)
	{
		return upperPath.Contains("OFFICE") || upperPath.Contains("SHOP") || upperPath.Contains("STORE")
			|| upperPath.Contains("CLUB") || upperPath.Contains("BAR") || upperPath.Contains("HOTEL")
			|| upperPath.Contains("BANK") || upperPath.Contains("_HQ") || upperPath.Contains("COMPANY")
			|| upperPath.Contains("TIMBER") || upperPath.Contains("MEDIA");
	}

	protected static bool IsPublicIndustrial(string upperPath)
	{
		return upperPath.Contains("INDUST") || upperPath.Contains("FACTORY") || upperPath.Contains("WAREHOUSE")
			|| upperPath.Contains("GARAGE") || upperPath.Contains("MILITARY") || upperPath.Contains("BUNKER")
			|| upperPath.Contains("HOSPITAL") || upperPath.Contains("SCHOOL") || upperPath.Contains("CHURCH")
			|| upperPath.Contains("ASSEMBLY");
	}
}
