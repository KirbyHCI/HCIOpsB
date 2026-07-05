[ComponentEditorProps(category: "HOB/Logistics", description: "Cargo pickup depot — loitering workers, load M923 when parked nearby, WorldSim delivery assignment.")]
class HOB_CargoDepotComponentClass : ScriptComponentClass
{
}

class HOB_CargoDepotComponent : ScriptComponent
{
	protected static const ResourceName s_rCargoProp =
		"{0527710F8BE6CB02}Prefabs/Props/Military/SupplyBox/SupplyStack/SupplyStack_Small_01/SupplyStack_Small_01_Vehicle_CanvasTruck.et";

	[Attribute("2", UIWidgets.EditBox, "Number of loader NPCs to spawn")]
	protected int m_iWorkerCount;

	[Attribute("18", UIWidgets.EditBox, "Max distance (m) from depot to parked M923")]
	protected float m_fTruckRadiusM;

	[Attribute("8", UIWidgets.EditBox, "Loading duration (seconds)")]
	protected float m_fLoadDurationS;

	[Attribute("", UIWidgets.ResourceNamePicker, "Optional worker prefab override", "et")]
	protected ResourceName m_rWorkerPrefab;

	protected bool m_bLoading;
	protected ref array<IEntity> m_aWorkers;
	protected ref array<vector> m_aWorkerHomePos;
	protected IEntity m_rActiveTruck;
	protected ref HOB_CargoDeliveryDestination m_ActiveDelivery;
	protected SCR_MapMarkerBase m_DeliveryMarker;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		m_aWorkers = new array<IEntity>;
		m_aWorkerHomePos = new array<vector>;

		GetGame().GetCallqueue().CallLater(SpawnWorkersDeferred, 900, false, owner);
	}

	override void OnDelete(IEntity owner)
	{
		CleanupWorkers();
		ClearDeliveryMarker();
		super.OnDelete(owner);
	}

	static HOB_CargoDepotComponent FindOn(IEntity entity)
	{
		if (!entity)
			return null;

		return HOB_CargoDepotComponent.Cast(entity.FindComponent(HOB_CargoDepotComponent));
	}

	bool CanStartLoad(IEntity user, out IEntity outTruck)
	{
		outTruck = null;
		if (!Replication.IsServer() || m_bLoading || !GetOwner())
			return false;

		IEntity truck = HOB_VehicleProximityHelper.ResolvePlayerVehicle(
			user, GetOwner().GetOrigin(), m_fTruckRadiusM);
		if (!truck)
			return false;

		outTruck = truck;
		return true;
	}

	bool BeginLoad(IEntity user, IEntity truck)
	{
		if (!Replication.IsServer() || m_bLoading || !truck || !GetOwner())
			return false;

		m_bLoading = true;
		m_rActiveTruck = truck;

		vector truckLoadPos = truck.GetOrigin();
		truckLoadPos[2] = truckLoadPos[2] - 3.0;
		truckLoadPos[1] = GetGame().GetWorld().GetSurfaceY(truckLoadPos[0], truckLoadPos[2]) + 0.05;

		HOB_CargoDepotWorkerHelper.BeginLoadingVisual(m_aWorkers, truckLoadPos);

		int delayMs = Math.Max(2000, Math.Round(m_fLoadDurationS * 1000.0));
		GetGame().GetCallqueue().CallLater(FinishLoad, delayMs, false, user, truck, truckLoadPos);
		return true;
	}

	protected void FinishLoad(IEntity user, IEntity truck, vector truckLoadPos)
	{
		m_bLoading = false;

		if (!truck || !GetOwner())
			return;

		HFB_M923LogisticsHelper.EnableLogisticsMode(truck);
		HFB_M923LogisticsHelper.TryInsertCargoItem(truck, s_rCargoProp);

		m_ActiveDelivery = HOB_CargoDeliveryResolver.Resolve(GetOwner().GetOrigin());
		if (m_ActiveDelivery)
		{
			HOB_CargoDeliveryManagerComponent deliveryMgr = HOB_CargoDeliveryManagerComponent.Get();
			if (deliveryMgr)
			{
				deliveryMgr.RegisterDelivery(truck, m_ActiveDelivery, GetOwner().GetOrigin());
			}
			else
			{
				ClearDeliveryMarker();
				m_DeliveryMarker = HOB_MapMarkerHelper.SpawnDeliveryMarker(
					m_ActiveDelivery.m_vPos, m_ActiveDelivery.m_sLabel);
			}
		}

		HOB_CargoDepotWorkerHelper.ReturnWorkersHome(m_aWorkers, m_aWorkerHomePos);

		string hint = "Cargo loaded.";
		if (m_ActiveDelivery)
			hint = m_ActiveDelivery.m_sLabel;
		SCR_HintManagerComponent.ShowCustomHint(hint, "HCI Logistics", 12.0);

		if (user)
		{
			int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(user);
			string destSite = "fallback";
			if (m_ActiveDelivery)
				destSite = m_ActiveDelivery.m_sSiteId;
			Print(string.Format(
				"[HOB] CargoDepot: player %1 loaded truck — destination %2",
				playerId,
				destSite));
		}

		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (sim && m_ActiveDelivery)
		{
			vector p = truck.GetOrigin();
			sim.ReportEvent(
				"CARGO_LOADED",
				"depot",
				p[0],
				p[2],
				false,
				-1,
				m_ActiveDelivery.m_sSiteId,
				"");
		}
	}

	protected void SpawnWorkersDeferred(IEntity owner)
	{
		if (!owner)
			return;

		HOB_CargoDepotWorkerHelper.SpawnLoiterWorkers(
			owner,
			Math.Max(1, m_iWorkerCount),
			m_rWorkerPrefab,
			m_aWorkers,
			m_aWorkerHomePos);
	}

	protected void CleanupWorkers()
	{
		if (!m_aWorkers)
			return;

		foreach (IEntity worker : m_aWorkers)
		{
			if (worker)
				SCR_EntityHelper.DeleteEntityAndChildren(worker);
		}

		m_aWorkers.Clear();
	}

	protected void ClearDeliveryMarker()
	{
		if (m_DeliveryMarker)
		{
			HOB_MapMarkerHelper.RemoveMarker(m_DeliveryMarker);
			m_DeliveryMarker = null;
		}
	}
}
