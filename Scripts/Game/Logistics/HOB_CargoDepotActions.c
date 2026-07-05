class HOB_LoadCargoAction : ScriptedUserAction
{
	override bool GetActionNameScript(out string outName)
	{
		outName = "Load cargo";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return CanBePerformedScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!Replication.IsServer() || !user)
			return false;

		HOB_CargoDepotComponent depot = HOB_CargoDepotComponent.FindOn(GetOwner());
		if (!depot)
			return false;

		IEntity truck;
		return depot.CanStartLoad(user, truck);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity)
			return;

		HOB_CargoDepotComponent depot = HOB_CargoDepotComponent.FindOn(pOwnerEntity);
		if (!depot)
			return;

		IEntity truck;
		if (!depot.CanStartLoad(pUserEntity, truck))
		{
			SCR_HintManagerComponent.ShowCustomHint(
				"Park an M923 transport within range of the depot.",
				"HCI Logistics",
				5.0);
			return;
		}

		if (!depot.BeginLoad(pUserEntity, truck))
			return;

		SCR_HintManagerComponent.ShowCustomHint(
			"Workers loading the truck — stand by for delivery orders.",
			"HCI Logistics",
			6.0);
	}
}
