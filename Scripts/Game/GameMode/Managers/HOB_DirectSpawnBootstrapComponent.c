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

	[Attribute("1", UIWidgets.CheckBox, "Require join/select/create before direct spawn")]
	protected bool m_bRequireCharacterSelection;

	protected static const string OPTION_CREATE = "__create__";

	protected ref map<int, bool> m_mSpawnComplete;
	protected ref map<int, bool> m_mSpawnScheduled;
	protected ref map<int, bool> m_mSelectionApproved;
	protected ref map<int, bool> m_mSelectionPrompted;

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
		HandlePlayerReadyForSpawn(playerId);
	}

	override void OnPlayerAuditSuccess(int playerId)
	{
		super.OnPlayerAuditSuccess(playerId);
		HandlePlayerReadyForSpawn(playerId);
	}

	override void OnPlayerDisconnected(int playerId, KickCauseCode cause, int timeout)
	{
		super.OnPlayerDisconnected(playerId, cause, timeout);

		if (m_mSpawnComplete)
			m_mSpawnComplete.Remove(playerId);
		if (m_mSpawnScheduled)
			m_mSpawnScheduled.Remove(playerId);
		if (m_mSelectionApproved)
			m_mSelectionApproved.Remove(playerId);
		if (m_mSelectionPrompted)
			m_mSelectionPrompted.Remove(playerId);
	}

	protected void HandlePlayerReadyForSpawn(int playerId)
	{
		if (m_bRequireCharacterSelection)
		{
			EnsureCharacterSelectionFlow(playerId);
			GetGame().GetCallqueue().CallLater(TryPromptCharacterSelectionLater, 3500, false, playerId);
			GetGame().GetCallqueue().CallLater(TryPromptCharacterSelectionLater, 7000, false, playerId);
			return;
		}

		ScheduleSpawnOnce(playerId);
	}

	protected void TryPromptCharacterSelectionLater(int playerId)
	{
		if (!Replication.IsServer() || playerId < 0 || IsSpawnComplete(playerId))
			return;
		if (!m_bRequireCharacterSelection || IsCharacterSelectionApproved(playerId))
			return;

		PromptCharacterSelection(playerId, true);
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

	protected bool IsCharacterSelectionApproved(int playerId)
	{
		return m_mSelectionApproved && m_mSelectionApproved.Contains(playerId) && m_mSelectionApproved.Get(playerId);
	}

	protected void MarkCharacterSelectionApproved(int playerId)
	{
		if (!m_mSelectionApproved)
			m_mSelectionApproved = new map<int, bool>;
		m_mSelectionApproved.Set(playerId, true);
		if (m_mSelectionPrompted)
			m_mSelectionPrompted.Remove(playerId);
	}

	protected bool WasSelectionPrompted(int playerId)
	{
		return m_mSelectionPrompted && m_mSelectionPrompted.Contains(playerId) && m_mSelectionPrompted.Get(playerId);
	}

	protected void MarkSelectionPrompted(int playerId)
	{
		if (!m_mSelectionPrompted)
			m_mSelectionPrompted = new map<int, bool>;
		m_mSelectionPrompted.Set(playerId, true);
	}

	protected void EnsureCharacterSelectionFlow(int playerId)
	{
		if (!Replication.IsServer() || playerId < 0 || IsSpawnComplete(playerId))
			return;

		if (IsCharacterSelectionApproved(playerId))
		{
			ScheduleSpawnOnce(playerId);
			return;
		}

		HOB_CharacterServicesComponent services = HOB_CharacterServicesComponent.Get();
		if (!services)
			return;

		string activeCharId = services.GetActiveCharId(playerId);
		if (!activeCharId.IsEmpty())
		{
			MarkCharacterSelectionApproved(playerId);
			ScheduleSpawnOnce(playerId);
			return;
		}

		PromptCharacterSelection(playerId);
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

		if (m_bRequireCharacterSelection)
		{
			if (services.GetActiveCharId(playerId).IsEmpty())
				return false;
		}
		else
		{
			services.EnsureSessionCharacter(playerId, m_sCharacterPrefab);
		}

		services.ApplyCredentialToBody(playerId, entity);
		return true;
	}

	protected void PromptCharacterSelection(int playerId, bool force = false)
	{
		if (!Replication.IsServer() || playerId < 0)
			return;

		if (!force && WasSelectionPrompted(playerId))
			return;

		HOB_CharacterServicesComponent services = HOB_CharacterServicesComponent.Get();
		if (!services)
			return;

		string persistentId = HOB_PlayerIdentityHelper.ResolvePersistentId(playerId);
		ref array<ref HOB_CharacterRecord> roster = HOB_PlayerAccountStore.ListCharactersForAccount(persistentId);
		array<string> labels = new array<string>;
		array<string> optionIds = new array<string>;
		if (roster)
		{
			foreach (HOB_CharacterRecord record : roster)
			{
				if (!record || record.m_sCharId.IsEmpty())
					continue;
				labels.Insert(string.Format("%1 - %2 (%3)", record.m_sHciId, record.m_sDisplayName, record.GetRoleLabel()));
				optionIds.Insert(record.m_sCharId);
			}
		}

		labels.Insert("Create new contractor");
		optionIds.Insert(OPTION_CREATE);

		RplId gameModeRplId = RplId.Invalid();
		RplComponent gameModeRpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (gameModeRpl)
			gameModeRplId = gameModeRpl.Id();

		MarkSelectionPrompted(playerId);
		Rpc(RpcDo_OpenCharacterSelect, playerId, gameModeRplId, labels, optionIds, m_sCharacterPrefab);
	}

	void ClientSubmitCharacterChoice(int playerId, string optionId, string displayName, ResourceName appearancePrefab)
	{
		if (Replication.IsServer())
		{
			HandleCharacterChoice(playerId, optionId, displayName, appearancePrefab);
			return;
		}

		Rpc(RpcDo_SubmitCharacterChoice, playerId, optionId, displayName, appearancePrefab);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_OpenCharacterSelect(
		int playerId,
		RplId gameModeRplId,
		array<string> labels,
		array<string> optionIds,
		ResourceName defaultAppearance)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		HOB_CharacterJoinMenuClient.OpenSelectDialog(gameModeRplId, labels, optionIds, defaultAppearance);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcDo_SubmitCharacterChoice(
		int playerId,
		string optionId,
		string displayName,
		ResourceName appearancePrefab)
	{
		if (!Replication.IsServer())
			return;

		HandleCharacterChoice(playerId, optionId, displayName, appearancePrefab);
	}

	protected void HandleCharacterChoice(int playerId, string optionId, string displayName, ResourceName appearancePrefab)
	{
		if (playerId < 0 || optionId.IsEmpty())
			return;

		HOB_CharacterServicesComponent services = HOB_CharacterServicesComponent.Get();
		if (!services)
			return;

		bool ok = false;
		if (optionId == OPTION_CREATE)
		{
			ResourceName prefab = appearancePrefab;
			if (prefab == ResourceName.Empty)
				prefab = m_sCharacterPrefab;

			string resolvedName = displayName;
			resolvedName.Trim();
			if (resolvedName.IsEmpty())
				resolvedName = ResolvePlayerName(playerId);

			ok = services.CreateCharacterForPlayer(playerId, resolvedName, prefab, "", "") != null;
		}
		else
		{
			ok = services.SelectCharacter(playerId, optionId);
		}

		if (!ok)
		{
			Print(string.Format("[HOB] DirectSpawn: character selection failed for player %1 (option=%2)", playerId, optionId), LogLevel.WARNING);
			PromptCharacterSelection(playerId, true);
			return;
		}

		MarkCharacterSelectionApproved(playerId);
		ScheduleSpawnOnce(playerId);
	}

	protected string ResolvePlayerName(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (pm)
		{
			string name = pm.GetPlayerName(playerId);
			if (!name.IsEmpty())
				return name;
		}

		return "Contractor";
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

		if (m_bRequireCharacterSelection && !IsCharacterSelectionApproved(playerId))
		{
			EnsureCharacterSelectionFlow(playerId);
			return;
		}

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

	protected static IEntity ResolveEntity(RplId rplId)
	{
		if (rplId == RplId.Invalid())
			return null;

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(rplId));
		if (!rpl)
			return null;

		return rpl.GetEntity();
	}

	static HOB_DirectSpawnBootstrapComponent FindByRplId(RplId gameModeRplId)
	{
		IEntity gameMode = ResolveEntity(gameModeRplId);
		if (!gameMode)
			return null;

		return HOB_DirectSpawnBootstrapComponent.Cast(gameMode.FindComponent(HOB_DirectSpawnBootstrapComponent));
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ClientDirectSpawn(int playerId, RplId bodyRplId)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		HOB_PlaytestClientPossessBootstrap.BootstrapForSpawnTest(bodyRplId);
	}
}
