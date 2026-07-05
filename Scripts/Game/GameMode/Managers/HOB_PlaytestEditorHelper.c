//! Game Master editor — used only when playtest auto-possess is explicitly enabled.
class HOB_PlaytestEditorHelper
{
	static bool IsGameMasterOpen()
	{
		if (Replication.IsServer())
			return false;

		int localId = SCR_PlayerController.GetLocalPlayerId();
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (core && localId >= 0)
		{
			SCR_EditorManagerEntity playerMgr = core.GetEditorManager(localId);
			if (playerMgr && playerMgr.IsOpened())
				return true;
		}

		if (SCR_EditorManagerEntity.IsOpenedInstance(true))
			return true;

		SCR_EditorManagerEntity mgr = SCR_EditorManagerEntity.GetInstance();
		return mgr && mgr.IsOpened();
	}

	static bool EnsureClosed()
	{
		if (Replication.IsServer())
			return true;

		int localId = SCR_PlayerController.GetLocalPlayerId();
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (core && localId >= 0)
		{
			SCR_EditorManagerEntity playerMgr = core.GetEditorManager(localId);
			if (playerMgr && playerMgr.IsOpened())
			{
				playerMgr.Close(false);
				if (!playerMgr.IsOpened())
					return true;
			}
		}

		if (!SCR_EditorManagerEntity.IsOpenedInstance(true))
			return true;

		if (SCR_EditorManagerEntity.CanCloseInstance())
		{
			if (SCR_EditorManagerEntity.CloseInstance())
				return true;
		}

		SCR_EditorManagerEntity mgr = SCR_EditorManagerEntity.GetInstance();
		if (mgr && mgr.IsOpened())
		{
			mgr.Close(false);
			return !mgr.IsOpened();
		}

		return false;
	}
}
