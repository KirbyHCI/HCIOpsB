//! Tracks active cargo runs: themed receiver workers at destination, auto-unload when truck parks nearby.
[ComponentEditorProps(category: "HOB/Logistics", description: "Server-side cargo delivery jobs — receiver NPCs and proximity unload.")]
class HOB_CargoDeliveryManagerComponentClass : ScriptComponentClass
{
}

class HOB_CargoDeliveryManagerComponent : ScriptComponent
{
	protected static HOB_CargoDeliveryManagerComponent s_Instance;

	[Attribute("2", UIWidgets.EditBox, "Receiver NPC count per delivery site")]
	protected int m_iReceiverWorkerCount;

	[Attribute("20", UIWidgets.EditBox, "Unload radius (m) — truck must park within this of destination")]
	protected float m_fUnloadRadiusM;

	[Attribute("8", UIWidgets.EditBox, "Unload duration (seconds)")]
	protected float m_fUnloadDurationS;

	[Attribute("1500", UIWidgets.EditBox, "Poll interval (ms)")]
	protected int m_iPollIntervalMs;

	[Attribute("220", UIWidgets.EditBox, "Route corridor width (m) for hostile scan")]
	protected float m_fAmbushCorridorRadiusM;

	[Attribute("200", UIWidgets.EditBox, "Exclude zone near pickup/dropoff (m)")]
	protected float m_fAmbushEndpointExcludeM;

	[Attribute("40", UIWidgets.EditBox, "Base ambush chance (%) when hostiles on route")]
	protected float m_fAmbushBaseChancePct;

	[Attribute("12", UIWidgets.EditBox, "Ambush chance bonus (%) per threat weight")]
	protected float m_fAmbushPerThreatBonusPct;

	[Attribute("450", UIWidgets.EditBox, "Spawn ambush assets when truck within (m)")]
	protected float m_fAmbushManifestRadiusM;

	[Attribute("90", UIWidgets.EditBox, "Activate ambush when truck within (m)")]
	protected float m_fAmbushActivateRadiusM;

	[Attribute("35", UIWidgets.EditBox, "Syndicate roadblock radius (m)")]
	protected float m_fSyndicateBlockRadiusM;

	[Attribute("3", UIWidgets.EditBox, "Stopped speed threshold (m/s)")]
	protected float m_fAmbushStopSpeedMps;

	[Attribute("7", UIWidgets.EditBox, "Run-through speed threshold (m/s)")]
	protected float m_fAmbushRunThroughSpeedMps;

	[Attribute("4", UIWidgets.EditBox, "Run-through grace before syndicate escalates (s)")]
	protected float m_fAmbushRunThroughGraceS;

	[Attribute("22", UIWidgets.EditBox, "Distance to truck for cargo seize/destroy (m)")]
	protected float m_fAmbushCargoReachM;

	[Attribute("3", UIWidgets.EditBox, "Rebel ambush unit count")]
	protected int m_iRebelAmbushUnits;

	[Attribute("2", UIWidgets.EditBox, "Syndicate roadblock associate count")]
	protected int m_iSyndicateAmbushUnits;

	protected ref array<ref HOB_CargoDeliveryJob> m_aJobs;
	protected ref HOB_EntityTracker m_AmbushTracker;
	protected ref HOB_CargoAmbushConfig m_AmbushConfig;
	protected bool m_bPollScheduled;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		s_Instance = this;
		m_aJobs = new array<ref HOB_CargoDeliveryJob>;
		m_AmbushTracker = new HOB_EntityTracker(900, 450, 50);
		RebuildAmbushConfig();
		SchedulePoll();
	}

	override void OnDelete(IEntity owner)
	{
		if (Replication.IsServer())
			CancelAllJobs();

		if (s_Instance == this)
			s_Instance = null;

		super.OnDelete(owner);
	}

	static HOB_CargoDeliveryManagerComponent Get()
	{
		return s_Instance;
	}

	void RegisterDelivery(IEntity truck, HOB_CargoDeliveryDestination destination, vector pickupPos)
	{
		if (!Replication.IsServer() || !truck || !destination)
			return;

		CancelJobForTruck(truck);

		SCR_MapMarkerBase marker = HOB_MapMarkerHelper.SpawnDeliveryMarker(
			destination.m_vPos, destination.m_sLabel);

		vector routeStart = pickupPos;
		if (routeStart == vector.Zero)
			routeStart = truck.GetOrigin();

		HOB_CargoDeliveryJob job = new HOB_CargoDeliveryJob(truck, destination, marker, routeStart);
		m_aJobs.Insert(job);

		HOB_CargoAmbushController.TryPlanAmbush(
			job,
			m_fAmbushCorridorRadiusM,
			m_fAmbushEndpointExcludeM,
			m_fAmbushBaseChancePct,
			m_fAmbushPerThreatBonusPct);

		SpawnReceiverWorkers(job);

		if (job.m_Ambush)
		{
			string ambushLabel = "syndicate roadblock";
			if (job.m_Ambush.m_eKind == HOB_CargoAmbushKind.REBEL)
				ambushLabel = "rebel intercept";
			SCR_HintManagerComponent.ShowCustomHint(
				string.Format("Intel: possible %1 along your route.", ambushLabel),
				"HCI Logistics",
				8.0);
		}

		string ambushNote = "";
		if (job.m_Ambush)
			ambushNote = " [ambush planned]";

		Print(string.Format(
			"[HOB] CargoDelivery: registered truck -> %1 (%2)%3",
			destination.m_sSiteId,
			destination.m_sThemeKind,
			ambushNote));
	}

	protected void SpawnReceiverWorkers(HOB_CargoDeliveryJob job)
	{
		if (!job || !job.m_Destination || job.m_bReceiverWorkersSpawned)
			return;

		vector pos = job.m_Destination.m_vPos;
		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + 0.05;

		ResourceName prefab = HOB_CargoReceiverThemeHelper.ResolveWorkerPrefab(job.m_Destination);
		HOB_CargoDepotWorkerHelper.SpawnLoiterWorkersAtPos(
			pos,
			0,
			Math.Max(1, m_iReceiverWorkerCount),
			prefab,
			job.m_aReceiverWorkers,
			job.m_aReceiverHomePos);

		job.m_bReceiverWorkersSpawned = true;
	}

	protected void SchedulePoll()
	{
		if (m_bPollScheduled)
			return;

		m_bPollScheduled = true;
		GetGame().GetCallqueue().CallLater(PollJobs, Math.Max(500, m_iPollIntervalMs), true);
	}

	protected void PollJobs()
	{
		if (!Replication.IsServer() || !m_aJobs)
			return;

		for (int i = m_aJobs.Count() - 1; i >= 0; i--)
		{
			HOB_CargoDeliveryJob job = m_aJobs[i];
			if (!job || job.m_eState != HOB_CargoDeliveryState.IN_TRANSIT)
				continue;

			if (!job.m_Truck)
			{
				CleanupJobAmbush(job);
				CompleteJob(job, false);
				m_aJobs.Remove(i);
				continue;
			}

			if (job.m_Ambush && job.m_Ambush.m_eState != HOB_CargoAmbushState.RESOLVED)
				HOB_CargoAmbushController.TickAmbush(job, m_AmbushTracker, m_AmbushConfig);

			if (job.m_Ambush && job.m_Ambush.m_bCargoTaken)
			{
				SCR_HintManagerComponent.ShowCustomHint(
					"Cargo lost — return to depot for a new load.",
					"HCI Logistics",
					10.0);
				CleanupJobAmbush(job);
				CompleteJob(job, false);
				m_aJobs.Remove(i);
				continue;
			}

			if (!IsTruckNearDestination(job))
				continue;

			BeginUnload(job);
		}

		if (m_AmbushTracker)
			m_AmbushTracker.Tick();
	}

	protected void RebuildAmbushConfig()
	{
		m_AmbushConfig = new HOB_CargoAmbushConfig(
			m_fAmbushManifestRadiusM,
			m_fAmbushActivateRadiusM,
			m_fSyndicateBlockRadiusM,
			m_fAmbushStopSpeedMps,
			m_fAmbushRunThroughSpeedMps,
			m_fAmbushRunThroughGraceS,
			m_fAmbushCargoReachM,
			m_iRebelAmbushUnits,
			m_iSyndicateAmbushUnits);
	}

	protected bool IsTruckNearDestination(HOB_CargoDeliveryJob job)
	{
		if (!job || !job.m_Truck || !job.m_Destination)
			return false;

		vector truckPos = job.m_Truck.GetOrigin();
		vector destPos = job.m_Destination.m_vPos;
		destPos[1] = truckPos[1];

		return vector.Distance(truckPos, destPos) <= m_fUnloadRadiusM;
	}

	protected void BeginUnload(HOB_CargoDeliveryJob job)
	{
		if (!job || !job.m_Truck || job.m_eState != HOB_CargoDeliveryState.IN_TRANSIT)
			return;

		job.m_eState = HOB_CargoDeliveryState.UNLOADING;

		string siteLabel = "delivery site";
		if (job.m_Destination)
			siteLabel = job.m_Destination.m_sLabel;

		SCR_HintManagerComponent.ShowCustomHint(
			string.Format("Receiver crew unloading at %1.", siteLabel),
			"HCI Logistics",
			6.0);

		vector truckUnloadPos = job.m_Truck.GetOrigin();
		truckUnloadPos[2] = truckUnloadPos[2] - 3.0;
		truckUnloadPos[1] = GetGame().GetWorld().GetSurfaceY(truckUnloadPos[0], truckUnloadPos[2]) + 0.05;

		HOB_CargoDepotWorkerHelper.BeginUnloadVisual(job.m_aReceiverWorkers, truckUnloadPos);

		int delayMs = Math.Max(2000, Math.Round(m_fUnloadDurationS * 1000.0));
		GetGame().GetCallqueue().CallLater(FinishUnload, delayMs, false, job);
	}

	protected void FinishUnload(HOB_CargoDeliveryJob job)
	{
		if (!job)
			return;

		IEntity truck = job.m_Truck;
		if (truck)
			HFB_M923LogisticsHelper.ClearCargoFromVehicle(truck);

		string label = "Delivery complete.";
		if (job.m_Destination)
			label = string.Format("Delivered — %1", job.m_Destination.m_sLabel);

		SCR_HintManagerComponent.ShowCustomHint(label, "HCI Logistics", 12.0);

		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (sim && job.m_Destination && truck)
		{
			vector p = truck.GetOrigin();
			sim.ReportEvent(
				"CARGO_DELIVERED",
				"delivery",
				p[0],
				p[2],
				false,
				-1,
				job.m_Destination.m_sSiteId,
				job.m_Destination.m_sThemeKind);
		}

		HOB_CargoDepotWorkerHelper.ReturnWorkersHome(job.m_aReceiverWorkers, job.m_aReceiverHomePos);
		CompleteJob(job, true);

		if (m_aJobs)
		{
			int idx = m_aJobs.Find(job);
			if (idx >= 0)
				m_aJobs.Remove(idx);
		}

		string destId = "unknown";
		if (job.m_Destination)
			destId = job.m_Destination.m_sSiteId;

		Print(string.Format(
			"[HOB] CargoDelivery: unload complete -> %1",
			destId));
	}

	protected void CompleteJob(HOB_CargoDeliveryJob job, bool success)
	{
		if (!job)
			return;

		CleanupJobAmbush(job);
		job.m_eState = HOB_CargoDeliveryState.COMPLETE;

		if (job.m_Marker)
		{
			HOB_MapMarkerHelper.RemoveMarker(job.m_Marker);
			job.m_Marker = null;
		}
	}

	protected void CancelJobForTruck(IEntity truck)
	{
		if (!truck || !m_aJobs)
			return;

		for (int i = m_aJobs.Count() - 1; i >= 0; i--)
		{
			HOB_CargoDeliveryJob job = m_aJobs[i];
			if (!job || job.m_Truck != truck)
				continue;

			CleanupJobWorkers(job);
			CleanupJobAmbush(job);
			CompleteJob(job, false);
			m_aJobs.Remove(i);
		}
	}

	protected void CancelAllJobs()
	{
		if (!m_aJobs)
			return;

		foreach (HOB_CargoDeliveryJob job : m_aJobs)
		{
			if (!job)
				continue;

			CleanupJobWorkers(job);
			CleanupJobAmbush(job);
			CompleteJob(job, false);
		}

		m_aJobs.Clear();
		if (m_AmbushTracker)
			m_AmbushTracker.DeleteAll();
		GetGame().GetCallqueue().Remove(PollJobs);
		m_bPollScheduled = false;
	}

	protected void CleanupJobAmbush(HOB_CargoDeliveryJob job)
	{
		if (!job || !job.m_Ambush)
			return;

		HOB_CargoAmbushController.CleanupAmbush(job, m_AmbushTracker);
	}

	protected void CleanupJobWorkers(HOB_CargoDeliveryJob job)
	{
		if (!job || !job.m_aReceiverWorkers)
			return;

		foreach (IEntity worker : job.m_aReceiverWorkers)
		{
			if (worker)
				SCR_EntityHelper.DeleteEntityAndChildren(worker);
		}

		job.m_aReceiverWorkers.Clear();
	}
}
