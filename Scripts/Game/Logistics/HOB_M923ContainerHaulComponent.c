[ComponentEditorProps(category: "HOB/Logistics", description: "Container-back M923: boarding the cab triggers a long-haul delivery to the farthest friendly base.")]
class HOB_M923ContainerHaulComponentClass : ScriptComponentClass
{
}

//! Placed alternative to the depot flow. This truck already carries a shipping-container load;
//! when a player enters the pilot seat, it auto-assigns a long-haul delivery job to the
//! farthest friendly base/outpost and hands off to HOB_CargoDeliveryManagerComponent.
class HOB_M923ContainerHaulComponent : ScriptComponent
{
	[Attribute("2500", UIWidgets.EditBox, "Minimum haul distance (m) — destination must be at least this far")]
	protected float m_fMinHaulDistanceM;

	[Attribute("1000", UIWidgets.EditBox, "Poll interval (ms) while waiting for a driver")]
	protected int m_iPollIntervalMs;

	protected bool m_bJobStarted;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(PollForDriver, Math.Max(500, m_iPollIntervalMs), true, owner);
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(PollForDriver);
		super.OnDelete(owner);
	}

	protected void PollForDriver(IEntity vehicle)
	{
		if (m_bJobStarted || !vehicle)
		{
			GetGame().GetCallqueue().Remove(PollForDriver);
			return;
		}

		if (!HasPlayerDriver(vehicle))
			return;

		m_bJobStarted = true;
		GetGame().GetCallqueue().Remove(PollForDriver);
		StartHaul(vehicle);
	}

	protected bool HasPlayerDriver(IEntity vehicle)
	{
		VehicleControllerComponent vehicleController =
			VehicleControllerComponent.Cast(vehicle.FindComponent(VehicleControllerComponent));
		if (!vehicleController)
			return false;

		PilotCompartmentSlot pilotSlot = vehicleController.GetPilotCompartmentSlot();
		if (!pilotSlot || !pilotSlot.IsOccupied())
			return false;

		IEntity pilot = pilotSlot.GetOccupant();
		if (!pilot)
			return false;

		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pilot);
		return playerId > 0;
	}

	protected void StartHaul(IEntity vehicle)
	{
		vector origin = vehicle.GetOrigin();

		HFB_M923LogisticsHelper.EnableLogisticsMode(vehicle);

		HOB_CargoDeliveryDestination dest =
			HOB_CargoDeliveryResolver.ResolveFarthest(origin, m_fMinHaulDistanceM);
		if (!dest)
		{
			SCR_HintManagerComponent.ShowCustomHint(
				"No long-haul destination available right now.",
				"HCI Logistics",
				8.0);
			return;
		}

		HOB_CargoDeliveryManagerComponent deliveryMgr = HOB_CargoDeliveryManagerComponent.Get();
		if (deliveryMgr)
		{
			deliveryMgr.RegisterDelivery(vehicle, dest, origin);
		}
		else
		{
			HOB_MapMarkerHelper.SpawnDeliveryMarker(dest.m_vPos, dest.m_sLabel);
		}

		float distKm = vector.Distance(origin, dest.m_vPos) / 1000.0;
		SCR_HintManagerComponent.ShowCustomHint(
			string.Format("Long-haul job: %1 (%2 km). Drive safe.", dest.m_sLabel, distKm.ToString(-1, 1)),
			"HCI Logistics",
			14.0);

		Print(string.Format(
			"[HOB] ContainerHaul: long-haul started -> %1 (%2 km)",
			dest.m_sSiteId,
			distKm.ToString(-1, 1)));

		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (sim)
		{
			sim.ReportEvent(
				"CARGO_LOADED",
				"container_haul",
				origin[0],
				origin[2],
				false,
				-1,
				dest.m_sSiteId,
				"");
		}
	}
}
