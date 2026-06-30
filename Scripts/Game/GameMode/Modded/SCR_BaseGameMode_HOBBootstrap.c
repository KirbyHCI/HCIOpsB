//! Deferred runtime bootstrap + Workbench GM spawn safety.
modded class SCR_BaseGameMode
{
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (SCR_Global.IsEditMode())
			return;

		// Replication.IsServer() is often false here on dedicated; defer bootstrap tick.
		GetGame().GetCallqueue().CallLater(DeferredBootstrapTick, 1500, false, owner);
	}

	protected void DeferredBootstrapTick(IEntity owner)
	{
		if (SCR_Global.IsEditMode())
			return;

		if (Replication.IsServer())
		{
			if (!SpawnRuntimeServicesDeferred())
				GetGame().GetCallqueue().CallLater(DeferredBootstrapTick, 500, false, owner);
			return;
		}

		// Joining client — never retry; possess bootstrap no-ops on server internally.
		if (!System.IsConsoleApp())
		{
			if (owner)
				HOB_PlaytestClientPossessBootstrap.BootstrapFromGameMode(owner);
			return;
		}

		// Dedicated headless: Replication.IsServer() often false at first tick.
		GetGame().GetCallqueue().CallLater(DeferredBootstrapTick, 500, false, owner);
	}

	protected bool SpawnRuntimeServicesDeferred()
	{
		if (!Replication.IsServer())
			return false;

		if (HOB_SpawnTestModeComponent.IsSpawnTestActive())
			return true;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode)
			return false;

		HOB_PlaytestPlayerSpawnComponent playtest = HOB_PlaytestPlayerSpawnComponent.Cast(
			gameMode.FindComponent(HOB_PlaytestPlayerSpawnComponent));
		if (playtest && playtest.ShouldSkipRuntimeServices())
		{
			Print("[HOB] Playtest: skipping deferred RuntimeGameModeServices (join-debug mode)");
			return true;
		}

		if (HOB_DeferredWorldSimRegistry.IsDeferring())
			return true;

		HOB_WorldSimGameModeComponent worldSim = HOB_WorldSimGameModeComponent.Cast(
			gameMode.FindComponent(HOB_WorldSimGameModeComponent));

		if (HOB_RuntimeGameModeServicesSpawner.IsSpawned())
			return true;

		HOB_RuntimeGameModeServicesSpawner.SpawnServer(worldSim);
		return HOB_RuntimeGameModeServicesSpawner.IsSpawned();
	}

	override bool CanPlayerSpawn_S(
		SCR_SpawnRequestComponent requestComponent,
		SCR_SpawnHandlerComponent handlerComponent,
		SCR_SpawnData data,
		out SCR_ESpawnResult result = SCR_ESpawnResult.SPAWN_NOT_ALLOWED)
	{
		if (!requestComponent || !handlerComponent || !data)
		{
			result = SCR_ESpawnResult.SPAWN_NOT_ALLOWED;
			return false;
		}

		// Workbench GM deploy uses incomplete spawn requests; vanilla timer path can null-deref.
		if (SCR_GameModeEditor.Cast(GetGame().GetGameMode()))
		{
			result = SCR_ESpawnResult.OK;
			return true;
		}

		SCR_PlayerLoadoutComponent loadoutComp;
		PlayerController pc = requestComponent.GetPlayerController();
		if (pc)
			loadoutComp = SCR_PlayerLoadoutComponent.Cast(pc.FindComponent(SCR_PlayerLoadoutComponent));

		if (Replication.IsServer() && (!loadoutComp || !loadoutComp.GetLoadout()))
		{
			result = SCR_ESpawnResult.OK;
			return true;
		}

		return super.CanPlayerSpawn_S(requestComponent, handlerComponent, data, result);
	}

	override void OnPlayerSpawnOnPoint_S(
		SCR_SpawnRequestComponent requestComponent,
		SCR_SpawnHandlerComponent handlerComponent,
		IEntity entity,
		SCR_SpawnPointSpawnData spawnPointData)
	{
		if (!requestComponent || !requestComponent.GetPlayerController())
			return;

		SCR_PlayerLoadoutComponent loadoutComp = SCR_PlayerLoadoutComponent.Cast(
			requestComponent.GetPlayerController().FindComponent(SCR_PlayerLoadoutComponent));

		if (Replication.IsServer() && (!loadoutComp || !loadoutComp.GetLoadout()))
			return;

		super.OnPlayerSpawnOnPoint_S(requestComponent, handlerComponent, entity, spawnPointData);
	}
}
