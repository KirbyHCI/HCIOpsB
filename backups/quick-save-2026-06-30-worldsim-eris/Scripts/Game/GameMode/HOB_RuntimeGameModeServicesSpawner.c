//! Spawns HOB runtime managers after game start — keeps default.layer thin for Workbench F5 (~4% hang fix).
class HOB_RuntimeGameModeServicesSpawner
{
	protected static const ResourceName PREFAB_GUID = "{8F3C91D400000122}Prefabs/Systems/HOB_RuntimeGameModeServices.et";
	protected static const ResourceName PREFAB_OPSB = "$HCIOpsB:Prefabs/Systems/HOB_RuntimeGameModeServices.et";
	protected static const ResourceName PREFAB_REL = "Prefabs/Systems/HOB_RuntimeGameModeServices.et";
	protected static IEntity s_ServicesEntity;

	protected static Resource ResolveRuntimePrefabResource()
	{
		array<ResourceName> candidates();
		candidates.Insert(PREFAB_GUID);
		candidates.Insert(PREFAB_OPSB);
		candidates.Insert(PREFAB_REL);

		foreach (ResourceName candidate : candidates)
		{
			Resource res = Resource.Load(candidate);
			if (res && res.IsValid())
				return res;
		}

		return null;
	}

	static void RegisterPlaced(IEntity entity)
	{
		if (!entity)
			return;

		s_ServicesEntity = entity;
		Print("[HOB] RuntimeGameModeServices: present on layer");
	}

	static void SpawnServer(HOB_WorldSimGameModeComponent worldSimCfg = null)
	{
		if (SCR_Global.IsEditMode())
			return;
		if (!Replication.IsServer())
			return;
		if (s_ServicesEntity)
			return;

		Resource res = ResolveRuntimePrefabResource();
		if (!res || !res.IsValid())
		{
			Print("[HOB] RuntimeGameModeServices: invalid prefab (missing HCIOpsB resourceDatabase.rdb? F7 compile once, re-run Start-HCIOpsBWorldSim)", LogLevel.ERROR);
			return;
		}

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = HOB_PmcBaseAnchor.ResolveSpawnPosition();

		s_ServicesEntity = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!s_ServicesEntity)
		{
			Print("[HOB] RuntimeGameModeServices: spawn failed", LogLevel.WARNING);
			return;
		}

		if (worldSimCfg)
		{
			HOB_IntegrationConfigComponent integration = HOB_IntegrationConfigComponent.Cast(
				s_ServicesEntity.FindComponent(HOB_IntegrationConfigComponent));
			if (integration)
			{
				integration.m_eMode = worldSimCfg.GetIntegrationMode();
				string modeLabel = "STANDALONE";
				if (integration.m_eMode == HOB_IntegrationMode.VPS)
					modeLabel = "VPS";
				Print(string.Format("[HOB] RuntimeGameModeServices: integration mode = %1 (from WorldSimGameMode)", modeLabel));
			}
		}

		Print("[HOB] RuntimeGameModeServices: spawned deferred (F5-safe layer)");
	}

	static void DestroyServer()
	{
		if (!s_ServicesEntity)
			return;

		SCR_EntityHelper.DeleteEntityAndChildren(s_ServicesEntity);
		s_ServicesEntity = null;
	}

	static bool IsSpawned()
	{
		return s_ServicesEntity != null;
	}
}
