//! Dedicated playtest — optional client possess (never fights Game Master).
class HOB_PlaytestClientPossessBootstrap
{
	protected static bool s_bSucceeded;
	protected static bool s_bRespectGameMaster = true;
	protected static int s_iAttempts;
	protected static bool s_bTickActive;
	protected static RplId s_PendingBodyRplId;

	protected static const int RETRY_MS = 1200;
	protected static const int MAX_ATTEMPTS = 50;

	static void BootstrapFromGameMode(IEntity gameModeEntity)
	{
		BootstrapWithBodyRplId(RplId.Invalid());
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

		Print("[HOB] PlaytestClientPossess: active — entering PMC soldier");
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
			Print("[HOB] PlaytestClientPossess: gave up after max attempts", LogLevel.WARNING);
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

		pc.SetInitialMainEntity(target);
		pc.SetPossessedEntity(target);

		if (pc.GetControlledEntity() != target)
			return false;

		s_bSucceeded = true;
		s_PendingBodyRplId = RplId.Invalid();
		Print(string.Format("[HOB] PlaytestClientPossess: in body at %1 (attempt %2)", target.GetOrigin().ToString(), s_iAttempts));
		return true;
	}

	protected static bool TryPossessOnce(bool forceHint)
	{
		if (s_bRespectGameMaster && HOB_PlaytestEditorHelper.IsGameMasterOpen())
			return false;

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
			s_bSucceeded = true;
			return true;
		}

		if (!HOB_PlaytestEditorHelper.EnsureClosed())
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
