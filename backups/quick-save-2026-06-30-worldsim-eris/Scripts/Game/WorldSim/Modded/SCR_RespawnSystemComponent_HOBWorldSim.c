//! Reports player death outcomes into worldsim when VPS integration is active.
modded class SCR_RespawnSystemComponent
{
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
