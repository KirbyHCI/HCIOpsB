//! WorldSim death reports + Editor GM playtest: skip respawn init when SpawnLogic child failed to load.
modded class SCR_RespawnSystemComponent
{
	override void OnInit(IEntity owner)
	{
		// GameMode_Editor prefab children (MenuSpawnLogic) can fail during prefab load on dedicated
		// clients; vanilla OnInit null-derefs. GM deploy does not need MenuSpawnLogic.
		SCR_BaseGameMode gm = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!GetSpawnLogic() && gm)
		{
			if (SCR_GameModeEditor.Cast(gm))
			{
				Print("[HOB] Playtest: Editor GM — respawn init skipped (no SpawnLogic; deploy via J)", LogLevel.WARNING);
				return;
			}

			if (HOB_SpawnTestModeComponent.Cast(gm.FindComponent(HOB_SpawnTestModeComponent)))
			{
				Print("[HOB] SpawnTest: respawn init skipped (direct civ bootstrap)", LogLevel.WARNING);
				return;
			}
		}

		super.OnInit(owner);
	}

	override void OnPlayerKilled_S(int playerId, IEntity playerEntity, IEntity killerEntity, notnull Instigator killer)
	{
		super.OnPlayerKilled_S(playerId, playerEntity, killerEntity, killer);

		if (!Replication.IsServer())
			return;

		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (!sim || !playerEntity)
			return;

		vector p = playerEntity.GetOrigin();
		sim.ReportEvent("KILL_MEMBER", string.Format("player-%1", playerId), p[0], p[2], false);
	}
}
