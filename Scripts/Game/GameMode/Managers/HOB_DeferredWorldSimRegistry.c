//! Holds RuntimeGameModeServices until GAME + join-stable delay (light boot first).
class HOB_DeferredWorldSimRegistry
{
	protected static bool s_bDeferring = true;
	protected static bool s_bActivated;

	static bool IsDeferring()
	{
		return s_bDeferring;
	}

	static bool IsActivated()
	{
		return s_bActivated;
	}

	static void EnableDeferral()
	{
		s_bDeferring = true;
		s_bActivated = false;
	}

	static void Activate(HOB_WorldSimGameModeComponent worldSim)
	{
		if (s_bActivated)
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (gameMode)
		{
			HOB_PlaytestPlayerSpawnComponent playtest = HOB_PlaytestPlayerSpawnComponent.Cast(
				gameMode.FindComponent(HOB_PlaytestPlayerSpawnComponent));
			if (playtest && playtest.ShouldSkipRuntimeServices())
			{
				s_bDeferring = false;
				s_bActivated = true;
				Print("[HOB] DeferredWorldSim: skipped RuntimeGameModeServices (join-debug mode)");
				return;
			}
		}

		s_bDeferring = false;
		s_bActivated = true;

		if (HOB_RuntimeGameModeServicesSpawner.IsSpawned())
		{
			HOB_WorldSimDebug.LogLifecycle("worldsim", "RuntimeGameModeServices already present");
			return;
		}

		HOB_RuntimeGameModeServicesSpawner.SpawnServer(worldSim);

		string modeLabel = "STANDALONE";
		if (worldSim && worldSim.GetIntegrationMode() == HOB_IntegrationMode.VPS)
			modeLabel = "VPS";

		if (HOB_RuntimeGameModeServicesSpawner.IsSpawned())
			HOB_WorldSimDebug.LogLifecycle("worldsim", string.Format("activated integration=%1 trace=%2", modeLabel, HOB_WorldSimDebug.GetTracePath()));
		else
			HOB_WorldSimDebug.Log("worldsim", "activation failed — RuntimeGameModeServices did not spawn", LogLevel.ERROR);
	}
}
