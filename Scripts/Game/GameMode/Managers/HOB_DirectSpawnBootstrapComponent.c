[EntityEditorProps(category: "HOB/Managers", description: "Direct server spawn at PMC spawn point (bypasses GameMode_Plain loadouts).")]
class HOB_DirectSpawnBootstrapComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_DirectSpawnBootstrapComponent : SCR_BaseGameModeComponent
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Character prefab to spawn", "et")]
	protected ResourceName m_sCharacterPrefab;

	[Attribute("HFB_PMC", UIWidgets.EditBox, "Preferred SCR_SpawnPoint faction key (falls back to HFB_PMC)")]
	protected string m_sSpawnFaction;

	[Attribute("unit", UIWidgets.EditBox, "Log label")]
	protected string m_sSpawnLabel;

	protected ref map<int, bool> m_mSpawnComplete;
	protected ref map<int, bool> m_mSpawnScheduled;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(owner);
		if (gameMode)
			gameMode.GetOnPlayerSpawned().Insert(OnPlayerSpawned);
	}

	override void OnDelete(IEntity owner)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(owner);
		if (gameMode)
			gameMode.GetOnPlayerSpawned().Remove(OnPlayerSpawned);

		super.OnDelete(owner);
	}

	override void OnPlayerConnected(int playerId)
	{
		super.OnPlayerConnected(playerId);
		ScheduleSpawnOnce(playerId);
	}

	override void OnPlayerAuditSuccess(int playerId)
	{
		super.OnPlayerAuditSuccess(playerId);
		ScheduleSpawnOnce(playerId);
	}

	protected void ScheduleSpawnOnce(int playerId)
	{
		if (!Replication.IsServer() || playerId < 0 || IsSpawnComplete(playerId))
			return;

		if (!m_sCharacterPrefab)
		{
			Print("[HOB] DirectSpawn: m_sCharacterPrefab not set", LogLevel.ERROR);
			return;
		}

		if (!m_mSpawnScheduled)
			m_mSpawnScheduled = new map<int, bool>;
		if (m_mSpawnScheduled.Contains(playerId))
			return;

		m_mSpawnScheduled.Set(playerId, true);
		GetGame().GetCallqueue().CallLater(TryDirectSpawn, 1500, false, playerId);
		GetGame().GetCallqueue().CallLater(TryDirectSpawn, 4000, false, playerId);
		GetGame().GetCallqueue().CallLater(TryDirectSpawn, 8000, false, playerId);
	}

	protected bool IsSpawnComplete(int playerId)
	{
		return m_mSpawnComplete && m_mSpawnComplete.Contains(playerId) && m_mSpawnComplete.Get(playerId);
	}

	protected void MarkSpawnComplete(int playerId)
	{
		if (!m_mSpawnComplete)
			m_mSpawnComplete = new map<int, bool>;
		m_mSpawnComplete.Set(playerId, true);
	}

	protected void OnPlayerSpawned(int playerId, IEntity entity)
	{
		if (!Replication.IsServer() || playerId <= 0)
			return;

		ApplyCharacterCredential(playerId, entity);
		MarkSpawnComplete(playerId);
		NotifyClientPossess(playerId, entity);
	}

	protected void ApplyCharacterCredential(int playerId, IEntity entity)
	{
		if (!entity)
			return;

		if (TryApplyCharacterCredential(playerId, entity))
			return;

		GetGame().GetCallqueue().CallLater(TryApplyCharacterCredentialDelayed, 800, false, playerId, entity);
		GetGame().GetCallqueue().CallLater(TryApplyCharacterCredentialDelayed, 2500, false, playerId, entity);
		GetGame().GetCallqueue().CallLater(TryApplyCharacterCredentialDelayed, 6000, false, playerId, entity);
	}

	protected void TryApplyCharacterCredentialDelayed(int playerId, IEntity entity)
	{
		if (!Replication.IsServer() || !entity)
			return;

		TryApplyCharacterCredential(playerId, entity);
	}

	protected bool TryApplyCharacterCredential(int playerId, IEntity entity)
	{
		HOB_CharacterServicesComponent services = HOB_CharacterServicesComponent.Get();
		if (!services)
			return false;

		services.EnsureSessionCharacter(playerId, m_sCharacterPrefab);
		services.ApplyCredentialToBody(playerId, entity);
		return true;
	}

	protected SCR_SpawnPoint ResolveSpawnPoint()
	{
		SCR_SpawnPoint point = SCR_SpawnPoint.GetRandomSpawnPointForFaction(m_sSpawnFaction);
		if (point)
			return point;

		point = SCR_SpawnPoint.GetRandomSpawnPointForFaction("HFB_PMC");
		return point;
	}

	protected void TryDirectSpawn(int playerId)
	{
		if (!Replication.IsServer() || playerId < 0 || IsSpawnComplete(playerId))
			return;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm || !pm.IsPlayerConnected(playerId))
			return;

		IEntity existing = pm.GetPlayerControlledEntity(playerId);
		if (existing && SCR_ChimeraCharacter.Cast(existing))
		{
			MarkSpawnComplete(playerId);
			NotifyClientPossess(playerId, existing);
			return;
		}

		SCR_SpawnPoint point = ResolveSpawnPoint();
		if (!point)
		{
			Print("[HOB] DirectSpawn: no SCR_SpawnPoint found", LogLevel.WARNING);
			return;
		}

		Resource prefab = Resource.Load(m_sCharacterPrefab);
		if (!prefab || !prefab.IsValid())
		{
			Print(string.Format("[HOB] DirectSpawn: failed to load %1", m_sCharacterPrefab), LogLevel.ERROR);
			return;
		}

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		point.GetTransform(spawnParams.Transform);

		IEntity body = GetGame().SpawnEntityPrefab(prefab, GetGame().GetWorld(), spawnParams);
		if (!body)
		{
			Print("[HOB] DirectSpawn: SpawnEntityPrefab failed", LogLevel.ERROR);
			return;
		}

		SCR_PlayerController pc = SCR_PlayerController.Cast(pm.GetPlayerController(playerId));
		if (!pc)
			return;

		pc.SetInitialMainEntity(body);
		pc.SetPossessedEntity(body);

		ApplyCharacterCredential(playerId, body);
		MarkSpawnComplete(playerId);
		Print(string.Format("[HOB] DirectSpawn: spawned %1 for player %2 at %3", m_sSpawnLabel, playerId, body.GetOrigin().ToString()));
		NotifyClientPossess(playerId, body);
	}

	protected void NotifyClientPossess(int playerId, IEntity body)
	{
		RplId bodyRplId = RplId.Invalid();
		if (body)
		{
			RplComponent rpl = RplComponent.Cast(body.FindComponent(RplComponent));
			if (rpl)
				bodyRplId = rpl.Id();
		}

		Rpc(RpcDo_ClientDirectSpawn, playerId, bodyRplId);
		GetGame().GetCallqueue().CallLater(NotifyClientPossessDelayed, 600, false, playerId, bodyRplId);
		GetGame().GetCallqueue().CallLater(NotifyClientPossessDelayed, 1800, false, playerId, bodyRplId);
	}

	protected void NotifyClientPossessDelayed(int playerId, RplId bodyRplId)
	{
		Rpc(RpcDo_ClientDirectSpawn, playerId, bodyRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ClientDirectSpawn(int playerId, RplId bodyRplId)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		HOB_PlaytestClientPossessBootstrap.BootstrapForSpawnTest(bodyRplId);
	}
}
