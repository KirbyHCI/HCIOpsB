//! Spawn-test client possess — no Game Master dependency.
class HOB_PlaytestClientPossessBootstrap
{
	protected static bool s_bSucceeded;
	protected static bool s_bRespectGameMaster = true;
	protected static int s_iAttempts;
	protected static bool s_bTickActive;
	protected static RplId s_PendingBodyRplId;

	protected static const int RETRY_MS = 1200;
	protected static const int MAX_ATTEMPTS = 50;

	static void BootstrapForSpawnTest(RplId bodyRplId)
	{
		if (s_bSucceeded && IsAlreadyControlling(bodyRplId))
			return;

		s_bRespectGameMaster = false;
		s_bSucceeded = false;
		BootstrapWithBodyRplId(bodyRplId);
		GetGame().GetCallqueue().CallLater(PossessNowDeferred, 200, false);
		GetGame().GetCallqueue().CallLater(PossessNowDeferred, 800, false);
	}

	protected static bool IsAlreadyControlling(RplId bodyRplId)
	{
		if (bodyRplId == RplId.Invalid())
			return false;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return false;

		int localId = SCR_PlayerController.GetLocalPlayerId();
		if (localId < 0)
			return false;

		SCR_PlayerController pc = SCR_PlayerController.Cast(pm.GetPlayerController(localId));
		if (!pc)
			return false;

		IEntity current = pc.GetControlledEntity();
		if (!current)
			return false;

		RplComponent rpl = RplComponent.Cast(current.FindComponent(RplComponent));
		return rpl && rpl.Id() == bodyRplId;
	}

	protected static void PossessNowDeferred()
	{
		if (s_bSucceeded)
			return;
		PossessNow(null);
	}

	static void BootstrapWithBodyRplId(RplId bodyRplId)
	{
		if (SCR_Global.IsEditMode() || Replication.IsServer())
			return;

		if (s_bRespectGameMaster && HOB_PlaytestEditorHelper.IsGameMasterOpen())
			return;

		if (s_bSucceeded)
			return;

		if (bodyRplId != RplId.Invalid())
			s_PendingBodyRplId = bodyRplId;

		s_iAttempts = 0;
		if (!s_bTickActive)
		{
			s_bTickActive = true;
			GetGame().GetCallqueue().CallLater(PossessTick, RETRY_MS, true);
		}

		Print("[HOB] SpawnTestClientPossess: active — entering civilian body");
	}

	static bool PossessNow(IEntity gameModeEntity)
	{
		if (Replication.IsServer())
			return false;

		if (s_bRespectGameMaster && HOB_PlaytestEditorHelper.IsGameMasterOpen())
			return false;

		return TryPossessOnce(true);
	}

	protected static void StopTick()
	{
		s_bTickActive = false;
		GetGame().GetCallqueue().Remove(PossessTick);
	}

	protected static void PossessTick()
	{
		if (s_bRespectGameMaster && HOB_PlaytestEditorHelper.IsGameMasterOpen())
		{
			StopTick();
			return;
		}

		if (s_bSucceeded)
		{
			StopTick();
			return;
		}

		if (TryPossessOnce(false))
		{
			StopTick();
			return;
		}

		s_iAttempts++;
		if (s_iAttempts >= MAX_ATTEMPTS)
		{
			StopTick();
			Print("[HOB] SpawnTestClientPossess: gave up after max attempts", LogLevel.WARNING);
		}
	}

	protected static IEntity ResolvePendingBody()
	{
		if (s_PendingBodyRplId == RplId.Invalid())
			return null;

		RplComponent rplComp = RplComponent.Cast(Replication.FindItem(s_PendingBodyRplId));
		if (!rplComp)
			return null;

		IEntity entity = rplComp.GetEntity();
		if (!entity || !SCR_ChimeraCharacter.Cast(entity))
			return null;

		return entity;
	}

	protected static bool TryPossessEntity(SCR_PlayerController pc, IEntity target)
	{
		if (!pc || !target)
			return false;

		HOB_PlaytestEditorHelper.EnsureClosed();

		if (pc.GetControlledEntity() != target)
		{
			pc.SetInitialMainEntity(target);
			pc.SetPossessedEntity(target);

			if (pc.GetControlledEntity() != target)
				return false;
		}

		SCR_CharacterControllerComponent charCtrl = SCR_CharacterControllerComponent.Cast(
			target.FindComponent(SCR_CharacterControllerComponent));
		if (charCtrl)
		{
			charCtrl.SetDisableViewControls(false);
			charCtrl.SetDisableMovementControls(false);
			charCtrl.SetDisableWeaponControls(false);
		}

		s_bSucceeded = true;
		s_PendingBodyRplId = RplId.Invalid();
		Print(string.Format("[HOB] SpawnTestClientPossess: in body at %1 (attempt %2)", target.GetOrigin().ToString(), s_iAttempts));
		return true;
	}

	protected static bool TryPossessOnce(bool forceHint)
	{
		if (s_bRespectGameMaster && HOB_PlaytestEditorHelper.IsGameMasterOpen())
			return false;

		HOB_PlaytestEditorHelper.EnsureClosed();

		int localId = SCR_PlayerController.GetLocalPlayerId();
		if (localId < 0)
			return false;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return false;

		SCR_PlayerController pc = SCR_PlayerController.Cast(pm.GetPlayerController(localId));
		if (!pc)
			return false;

		IEntity current = pc.GetControlledEntity();
		if (current && SCR_ChimeraCharacter.Cast(current))
		{
			if (!HOB_PlaytestEditorHelper.EnsureClosed())
				return false;
			return TryPossessEntity(pc, current);
		}

		if (s_bRespectGameMaster && !HOB_PlaytestEditorHelper.EnsureClosed())
			return false;

		IEntity assigned = pm.GetPlayerControlledEntity(localId);
		if (assigned && SCR_ChimeraCharacter.Cast(assigned))
			return TryPossessEntity(pc, assigned);

		IEntity fromRpc = ResolvePendingBody();
		if (fromRpc)
			return TryPossessEntity(pc, fromRpc);

		return false;
	}
}
