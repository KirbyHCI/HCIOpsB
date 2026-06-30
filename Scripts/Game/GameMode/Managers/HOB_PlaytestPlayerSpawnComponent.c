[EntityEditorProps(category: "HOB/Managers", description: "Dedicated playtest: auto-spawn HFB_PMC at PMC spawn point.")]
class HOB_PlaytestPlayerSpawnComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_PlaytestPlayerSpawnComponent : SCR_BaseGameModeComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Enable automatic PMC spawn on connect")]
	bool m_bEnabled;

	[Attribute("HFB_PMC", UIWidgets.EditBox, "Faction key for SCR_SpawnPoint lookup")]
	string m_sSpawnFaction;

	[Attribute("0", UIWidgets.CheckBox, "Auto-spawn PMC soldier on connect (off when using Game Master)")]
	bool m_bAutoSpawnOnConnect;

	[Attribute("1", UIWidgets.CheckBox, "Keep Game Master open (do not RPC client possess)")]
	bool m_bAllowGameMaster;

	[Attribute("0", UIWidgets.CheckBox, "Join-debug only: skip HOB_RuntimeGameModeServices spawn")]
	bool m_bSkipRuntimeServices;

	bool ShouldSkipRuntimeServices()
	{
		return m_bSkipRuntimeServices;
	}

	protected ref map<int, int> m_mRetryCount;
	protected ref map<int, bool> m_mSpawnComplete;
	protected ref map<int, bool> m_mSpawnScheduled;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(owner);
		if (gameMode)
		{
			gameMode.GetOnControllableSpawned().Insert(HandleControllableSpawned);
			gameMode.GetOnPlayerSpawned().Insert(OnPlayerSpawned);
		}
	}

	override void OnDelete(IEntity owner)
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(owner);
		if (gameMode)
		{
			gameMode.GetOnControllableSpawned().Remove(HandleControllableSpawned);
			gameMode.GetOnPlayerSpawned().Remove(OnPlayerSpawned);
		}

		super.OnDelete(owner);
	}

	protected void ScheduleSpawnOnce(int playerId)
	{
		if (!m_mSpawnScheduled)
			m_mSpawnScheduled = new map<int, bool>;
		if (m_mSpawnScheduled.Contains(playerId))
			return;

		m_mSpawnScheduled.Set(playerId, true);
		ScheduleSpawnAttempts(playerId);
	}

	override void OnPlayerConnected(int playerId)
	{
		super.OnPlayerConnected(playerId);

		if (!ShouldRunFor(playerId))
			return;

		ScheduleSpawnOnce(playerId);
	}

	override void OnPlayerAuditSuccess(int playerId)
	{
		super.OnPlayerAuditSuccess(playerId);

		if (!ShouldRunFor(playerId))
			return;

		ScheduleSpawnOnce(playerId);
	}

	protected bool ShouldRunFor(int playerId)
	{
		return m_bEnabled && m_bAutoSpawnOnConnect && Replication.IsServer() && playerId >= 0 && !SCR_Global.IsEditMode();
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

	protected void ScheduleSpawnAttempts(int playerId)
	{
		GetGame().GetCallqueue().CallLater(TryEnsureSpawned, 1500, false, playerId);
		GetGame().GetCallqueue().CallLater(TryEnsureSpawned, 4000, false, playerId);
		GetGame().GetCallqueue().CallLater(TryEnsureSpawned, 8000, false, playerId);
		GetGame().GetCallqueue().CallLater(TryEnsureSpawned, 14000, false, playerId);
	}

	protected void TryEnsureSpawned(int playerId)
	{
		if (!ShouldRunFor(playerId) || IsSpawnComplete(playerId))
			return;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm || !pm.IsPlayerConnected(playerId))
			return;

		IEntity controlled = pm.GetPlayerControlledEntity(playerId);
		if (controlled && SCR_ChimeraCharacter.Cast(controlled))
		{
			MarkSpawnComplete(playerId);
			NotifyClientPossessBody(playerId, controlled);
			return;
		}

		if (!m_mRetryCount)
			m_mRetryCount = new map<int, int>;

		int attempts = 0;
		if (m_mRetryCount.Contains(playerId))
			attempts = m_mRetryCount.Get(playerId);
		if (attempts >= 3)
			return;

		attempts++;
		m_mRetryCount.Set(playerId, attempts);

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode)
			return;

		SCR_RespawnSystemComponent respawn = gameMode.GetRespawnSystemComponent();
		if (!respawn || !respawn.GetSpawnLogic())
			return;

		SCR_SpawnPoint point = SCR_SpawnPoint.GetRandomSpawnPointForFaction(m_sSpawnFaction);
		if (!point)
		{
			Print(string.Format("[HOB] PlaytestSpawn: no SCR_SpawnPoint for faction %1", m_sSpawnFaction), LogLevel.WARNING);
			return;
		}

		Print(string.Format("[HOB] PlaytestSpawn: requesting soldier spawn for player %1 (attempt %2)", playerId, attempts));
		respawn.OnPlayerAuditSuccess_S(playerId);
	}

	protected void OnPlayerSpawned(int playerId, IEntity entity)
	{
		if (!Replication.IsServer() || playerId <= 0)
			return;

		MarkSpawnComplete(playerId);
		Print(string.Format("[HOB] PlaytestSpawn: player %1 spawned as soldier", playerId));
		NotifyClientPossessBody(playerId, entity);
	}

	protected void NotifyClientPossessBody(int playerId, IEntity body)
	{
		if (m_bAllowGameMaster)
			return;

		RplId bodyRplId = RplId.Invalid();
		if (body)
		{
			RplComponent rpl = RplComponent.Cast(body.FindComponent(RplComponent));
			if (rpl)
				bodyRplId = rpl.Id();
		}

		Rpc(RpcDo_TriggerClientPossess, playerId, bodyRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_TriggerClientPossess(int playerId, RplId bodyRplId)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		HOB_PlaytestClientPossessBootstrap.BootstrapWithBodyRplId(bodyRplId);
		HOB_PlaytestClientPossessBootstrap.PossessNow(null);
	}

	protected void HandleControllableSpawned(IEntity entity)
	{
		if (!Replication.IsServer() || !entity)
			return;

		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(entity);
		if (playerId <= 0 || IsSpawnComplete(playerId))
			return;

		if (!SCR_ChimeraCharacter.Cast(entity))
			return;

		NotifyClientPossessBody(playerId, entity);
	}
}
