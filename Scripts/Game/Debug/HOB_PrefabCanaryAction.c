//! Canary scroll-wheel action — if this shows and runs, RadioSmall + ActionsManager prefabs are valid.
class HOB_PrefabCanaryAction : ScriptedUserAction
{
	override bool GetActionNameScript(out string outName)
	{
		outName = "Canary: test action";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return user && SCR_ChimeraCharacter.Cast(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return Replication.IsServer() && CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity || !pOwnerEntity)
			return;

		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		if (playerId < 0)
			return;

		HOB_PrefabCanaryComponent canary = HOB_PrefabCanaryComponent.Cast(pOwnerEntity.FindComponent(HOB_PrefabCanaryComponent));
		if (canary)
			canary.ShowActionOkForPlayer(playerId);
	}
}
