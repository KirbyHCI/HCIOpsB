[EntityEditorProps(category: "HOB/Managers", description: "Spawn-test: direct server spawn of vanilla civilian at CIV spawn point.")]
class HOB_SpawnTestCivBootstrapComponentClass : SCR_BaseGameModeComponentClass
{
}

//! Bypasses GameMode_Plain / LoadoutManager when base prefabs fail on dedicated (tiny rdb).
class HOB_SpawnTestCivBootstrapComponent : SCR_BaseGameModeComponent
{
	protected static const ResourceName CIV_CHARACTER =
		"{22E43956740A6794}Prefabs/Characters/Factions/CIV/GenericCivilians/Character_CIV_Randomized.et";

	[Attribute("CIV", UIWidgets.EditBox, "SCR_SpawnPoint faction key")]
	protected string m_sSpawnFaction;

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

		if (!m_mSpawnScheduled)
			m_mSpawnScheduled = new map<int, bool>;
		if (m_mSpawnScheduled.Contains(playerId))
			return;

		m_mSpawnScheduled.Set(playerId, true);
		GetGame().GetCallqueue().CallLater(TrySpawnCivilian, 1500, false, playerId);
		GetGame().GetCallqueue().CallLater(TrySpawnCivilian, 4000, false, playerId);
		GetGame().GetCallqueue().CallLater(TrySpawnCivilian, 8000, false, playerId);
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

		MarkSpawnComplete(playerId);
		Print(string.Format("[HOB] SpawnTestCiv: player %1 in body", playerId));
		NotifyClientPossess(playerId, entity);
	}

	protected void TrySpawnCivilian(int playerId)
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

		SCR_SpawnPoint point = SCR_SpawnPoint.GetRandomSpawnPointForFaction(m_sSpawnFaction);
		if (!point)
		{
			Print(string.Format("[HOB] SpawnTestCiv: no SCR_SpawnPoint for faction %1", m_sSpawnFaction), LogLevel.WARNING);
			return;
		}

		Resource prefab = Resource.Load(CIV_CHARACTER);
		if (!prefab || !prefab.IsValid())
		{
			Print("[HOB] SpawnTestCiv: failed to load Character_CIV_Randomized", LogLevel.ERROR);
			return;
		}

		EntitySpawnParams spawnParams = new EntitySpawnParams();
		spawnParams.TransformMode = ETransformMode.WORLD;
		point.GetTransform(spawnParams.Transform);

		IEntity body = GetGame().SpawnEntityPrefab(prefab, GetGame().GetWorld(), spawnParams);
		if (!body)
		{
			Print("[HOB] SpawnTestCiv: SpawnEntityPrefab failed", LogLevel.ERROR);
			return;
		}

		SCR_PlayerController pc = SCR_PlayerController.Cast(pm.GetPlayerController(playerId));
		if (!pc)
			return;

		pc.SetInitialMainEntity(body);
		pc.SetPossessedEntity(body);

		MarkSpawnComplete(playerId);
		Print(string.Format("[HOB] SpawnTestCiv: spawned vanilla civilian for player %1 at %2", playerId, body.GetOrigin().ToString()));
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

		Rpc(RpcDo_ClientPossessCiv, playerId, bodyRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ClientPossessCiv(int playerId, RplId bodyRplId)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		HOB_PlaytestClientPossessBootstrap.BootstrapForSpawnTest(bodyRplId);
	}
}
