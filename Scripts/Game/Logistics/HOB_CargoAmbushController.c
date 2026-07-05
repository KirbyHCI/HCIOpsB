//! Plans and runs rebel/syndicate cargo ambushes along the delivery route.
class HOB_CargoAmbushController
{
	static bool TryPlanAmbush(
		HOB_CargoDeliveryJob job,
		float corridorRadiusM,
		float endpointExcludeM,
		float baseChancePct,
		float perThreatBonusPct)
	{
		if (!job || !job.m_Destination || job.m_Ambush)
			return false;

		vector from = job.m_vPickupPos;
		vector to = job.m_Destination.m_vPos;

		ref array<ref HOB_CargoRouteThreat> threats = new array<ref HOB_CargoRouteThreat>;
		HOB_PresenceSnapshot snapshot;
		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (sim)
			snapshot = sim.GetLastPresenceSnapshot();

		HOB_CargoRouteHelper.ScanRouteThreats(
			from, to, snapshot, corridorRadiusM, endpointExcludeM, threats);

		if (threats.IsEmpty())
			return false;

		float chance = baseChancePct;
		foreach (HOB_CargoRouteThreat threat : threats)
		{
			if (!threat)
				continue;
			chance += perThreatBonusPct * threat.m_iWeight;
		}
		chance = Math.Clamp(chance, 0, 85);

		if (Math.RandomFloat(0, 100) > chance)
			return false;

		HOB_CargoRouteThreat picked = PickPrimaryThreat(threats);
		if (!picked)
			return false;

		HOB_CargoAmbushKind kind = ResolveAmbushKind(threats, picked);
		float routeT = picked.m_fRouteT;
		vector ambushPos = HOB_CargoRouteHelper.PointOnSegment(from, to, routeT);
		float heading = HOB_CargoRouteHelper.RouteHeadingDeg(from, to);

		ref HOB_CargoAmbushPlan plan = new HOB_CargoAmbushPlan(kind, ambushPos, heading);
		plan.m_sSourceId = picked.m_sSourceId;
		if (kind == HOB_CargoAmbushKind.REBEL)
			plan.m_bDestroyIntent = Math.RandomFloat(0, 100) < 55;

		job.m_Ambush = plan;

		string kindLabel = "syndicate roadblock";
		if (kind == HOB_CargoAmbushKind.REBEL)
		{
			kindLabel = "rebel attack (seize)";
			if (plan.m_bDestroyIntent)
				kindLabel = "rebel attack (destroy)";
		}

		Print(string.Format(
			"[HOB] CargoAmbush: planned %1 near %2 (route %3%%)",
			kindLabel,
			picked.m_sSourceId,
			Math.Round(routeT * 100)));

		return true;
	}

	static void TickAmbush(HOB_CargoDeliveryJob job, HOB_EntityTracker tracker, HOB_CargoAmbushConfig config)
	{
		if (!job || !job.m_Ambush || !job.m_Truck || !config)
			return;

		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (plan.m_eState == HOB_CargoAmbushState.RESOLVED)
			return;

		float distToAmbush = vector.Distance(job.m_Truck.GetOrigin(), plan.m_vAmbushPos);
		if (!plan.m_bUnitsSpawned && distToAmbush <= config.m_fManifestRadiusM)
			SpawnAmbushUnits(job, tracker, config);

		if (!plan.m_bUnitsSpawned)
			return;

		if (plan.m_eState == HOB_CargoAmbushState.PENDING && distToAmbush <= config.m_fActivateRadiusM)
			ActivateAmbush(job, config);

		if (plan.m_eKind == HOB_CargoAmbushKind.SYNDICATE)
			TickSyndicateRoadblock(job, config);
		else if (plan.m_eKind == HOB_CargoAmbushKind.REBEL)
			TickRebelAmbush(job, config);
	}

	static void CleanupAmbush(HOB_CargoDeliveryJob job, HOB_EntityTracker tracker)
	{
		if (!job || !job.m_Ambush)
			return;

		DeleteAmbushUnits(job);
		job.m_Ambush.m_eState = HOB_CargoAmbushState.RESOLVED;
		job.m_Ambush = null;
	}

	protected static HOB_CargoRouteThreat PickPrimaryThreat(notnull array<ref HOB_CargoRouteThreat> threats)
	{
		HOB_CargoRouteThreat best;
		float bestScore = -1;
		foreach (HOB_CargoRouteThreat threat : threats)
		{
			if (!threat)
				continue;

			float routeDelta = threat.m_fRouteT - 0.5;
			if (routeDelta < 0)
				routeDelta = -routeDelta;
			float midBias = 1.0 - routeDelta * 1.6;
			float score = (threat.m_iWeight * 10) + midBias * 8 - (threat.m_fDistToRouteM * 0.05);
			if (score > bestScore)
			{
				bestScore = score;
				best = threat;
			}
		}
		return best;
	}

	protected static HOB_CargoAmbushKind ResolveAmbushKind(
		notnull array<ref HOB_CargoRouteThreat> threats,
		HOB_CargoRouteThreat picked)
	{
		int rebelWeight;
		int syndWeight;
		foreach (HOB_CargoRouteThreat threat : threats)
		{
			if (!threat)
				continue;

			string org = threat.m_sOrg;
			org.ToLower();
			if (org == "rebel")
				rebelWeight += threat.m_iWeight;
			else if (org == "syndicate")
				syndWeight += threat.m_iWeight;
		}

		if (rebelWeight <= 0 && syndWeight <= 0)
		{
			string pickedOrg = picked.m_sOrg;
			pickedOrg.ToLower();
			if (pickedOrg == "syndicate")
				return HOB_CargoAmbushKind.SYNDICATE;
			return HOB_CargoAmbushKind.REBEL;
		}

		if (syndWeight <= 0)
			return HOB_CargoAmbushKind.REBEL;
		if (rebelWeight <= 0)
			return HOB_CargoAmbushKind.SYNDICATE;

		float rebelShare = rebelWeight / (rebelWeight + syndWeight);
		if (Math.RandomFloat(0, 1) <= rebelShare * 0.65 + 0.2)
			return HOB_CargoAmbushKind.REBEL;
		return HOB_CargoAmbushKind.SYNDICATE;
	}

	protected static void SpawnAmbushUnits(
		HOB_CargoDeliveryJob job,
		HOB_EntityTracker tracker,
		HOB_CargoAmbushConfig config)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (!plan || plan.m_bUnitsSpawned)
			return;

		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		if (plan.m_eKind == HOB_CargoAmbushKind.SYNDICATE)
			SpawnSyndicateRoadblock(job, tracker, cat, config);
		else
			SpawnRebelSquad(job, tracker, cat, config);

		plan.m_bUnitsSpawned = true;
	}

	protected static void SpawnRebelSquad(
		HOB_CargoDeliveryJob job,
		HOB_EntityTracker tracker,
		HOB_SpawnCatalogComponent cat,
		HOB_CargoAmbushConfig config)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		ResourceName prefab = cat.m_rRebelActorPrefab;
		if (prefab == ResourceName.Empty)
			prefab = "{9A7C4D1F00000120}Prefabs/Characters/FIA/HFB_FIA_Fighter_Random.et";

		int count = Math.Max(2, config.m_iRebelUnitCount);
		for (int i = 0; i < count; i++)
		{
			float side = 1;
			if (i % 2 == 1)
				side = -1;

			vector offset = Vector(side * (2.5 + i), 0, -3 - (i * 1.2));
			offset = RotateOffset(offset, plan.m_fHeadingDeg);
			vector spawnPos = HOB_CargoRouteHelper.SurfacePos(plan.m_vAmbushPos + offset);

			IEntity unit = HOB_EntityTracker.SpawnAt(prefab, spawnPos);
			if (!unit)
				continue;

			plan.m_aUnits.Insert(unit);
			plan.m_aUnitHealthBaseline.Insert(HOB_CargoRouteHelper.GetEntityHealth01(unit));
			if (tracker)
				tracker.Register(unit, 520);
			HOB_AIHelper.KeepStationary(unit);
		}
	}

	protected static void SpawnSyndicateRoadblock(
		HOB_CargoDeliveryJob job,
		HOB_EntityTracker tracker,
		HOB_SpawnCatalogComponent cat,
		HOB_CargoAmbushConfig config)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;

		ResourceName vehiclePrefab = cat.m_rSyndicateS105BlackPrefab;
		if (vehiclePrefab == ResourceName.Empty)
			vehiclePrefab = "{9A7C4D1F0000022C}Prefabs/Vehicles/Syndicate/HFB_Syn_S105_Black.et";

		vector blockOffset = Vector(0, 0, 0);
		vector blockPos = HOB_CargoRouteHelper.SurfacePos(plan.m_vAmbushPos + blockOffset);
		plan.m_Vehicle = HOB_EntityTracker.SpawnAt(vehiclePrefab, blockPos);
		if (plan.m_Vehicle)
		{
			SetEntityYaw(plan.m_Vehicle, plan.m_fHeadingDeg + 90, blockPos);
			plan.m_aUnitHealthBaseline.Insert(HOB_CargoRouteHelper.GetEntityHealth01(plan.m_Vehicle));
			if (tracker)
				tracker.Register(plan.m_Vehicle, 520);
		}

		ResourceName associatePrefab = cat.m_rSyndicateCovertPrefab;
		if (associatePrefab == ResourceName.Empty)
			associatePrefab = "{9A7C4D1F00000135}Prefabs/Characters/Syndicate/HFB_Syn_Associate_Unarmed.et";

		int count = Math.Max(2, config.m_iSyndicateUnitCount);
		for (int i = 0; i < count; i++)
		{
			float side = 1;
			if (i % 2 == 1)
				side = -1;

			vector offset = Vector(side * 3.5, 0, 2 + (i * 1.5));
			offset = RotateOffset(offset, plan.m_fHeadingDeg);
			vector spawnPos = HOB_CargoRouteHelper.SurfacePos(plan.m_vAmbushPos + offset);

			IEntity unit = HOB_EntityTracker.SpawnAt(associatePrefab, spawnPos);
			if (!unit)
				continue;

			SetEntityYaw(unit, plan.m_fHeadingDeg + side * 20, spawnPos);
			plan.m_aUnits.Insert(unit);
			plan.m_aUnitHealthBaseline.Insert(HOB_CargoRouteHelper.GetEntityHealth01(unit));
			if (tracker)
				tracker.Register(unit, 520);
			HOB_AIHelper.KeepStationary(unit);
		}
	}

	protected static void ActivateAmbush(HOB_CargoDeliveryJob job, HOB_CargoAmbushConfig config)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (!plan || plan.m_eState != HOB_CargoAmbushState.PENDING)
			return;

		plan.m_eState = HOB_CargoAmbushState.ACTIVE;
		plan.m_fTruckHealthBaseline = HOB_CargoRouteHelper.GetEntityHealth01(job.m_Truck);

		if (plan.m_eKind == HOB_CargoAmbushKind.REBEL)
		{
			string rebelHint = "Rebel ambush — they're trying to seize the cargo!";
			if (plan.m_bDestroyIntent)
				rebelHint = "Rebel ambush — hostile force, protect the shipment!";
			SCR_HintManagerComponent.ShowCustomHint(rebelHint, "HCI Logistics", 10.0);

			foreach (IEntity unit : plan.m_aUnits)
			{
				if (!unit)
					continue;
				HOB_AIHelper.ActivateAI(unit);
				CharacterControllerComponent ctrl =
					CharacterControllerComponent.Cast(unit.FindComponent(CharacterControllerComponent));
				if (ctrl)
					ctrl.SetCanMove(true);
			}
		}
		else
		{
			SCR_HintManagerComponent.ShowCustomHint(
				"Syndicate roadblock ahead — slow down and stop for inspection.",
				"HCI Logistics",
				10.0);
			plan.m_bWarningShown = true;
		}

		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (sim)
		{
			vector p = plan.m_vAmbushPos;
			string activity = "REBEL_AMBUSH";
			if (plan.m_eKind == HOB_CargoAmbushKind.SYNDICATE)
				activity = "SYNDICATE_ROADBLOCK";
			sim.ReportEvent("CARGO_AMBUSH", activity, p[0], p[2], false, -1, plan.m_sSourceId, activity);
		}
	}

	protected static void TickRebelAmbush(HOB_CargoDeliveryJob job, HOB_CargoAmbushConfig config)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (!plan || plan.m_eState != HOB_CargoAmbushState.ACTIVE || plan.m_bCargoTaken)
			return;

		vector truckPos = job.m_Truck.GetOrigin();
		foreach (IEntity unit : plan.m_aUnits)
		{
			if (!unit)
				continue;
			HOB_AIHelper.MoveToward(unit, truckPos, 5.5);
		}

		float dist = vector.Distance(truckPos, plan.m_vAmbushPos);
		if (dist > config.m_fRebelCargoReachM)
			return;

		float speed = HOB_CargoRouteHelper.GetHorizontalSpeedMps(job.m_Truck);
		if (speed > config.m_fStopSpeedMps)
			return;

		HFB_M923LogisticsHelper.ClearCargoFromVehicle(job.m_Truck);
		plan.m_bCargoTaken = true;

		string outcome = "Rebels seized the cargo!";
		if (plan.m_bDestroyIntent)
			outcome = "Rebels destroyed the shipment!";
		SCR_HintManagerComponent.ShowCustomHint(outcome, "HCI Logistics", 12.0);
		plan.m_eState = HOB_CargoAmbushState.RESOLVED;
	}

	protected static void TickSyndicateRoadblock(HOB_CargoDeliveryJob job, HOB_CargoAmbushConfig config)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (!plan || plan.m_bCargoTaken)
			return;

		if (plan.m_bEscalated)
		{
			TickEscalatedSyndicate(job, config);
			return;
		}

		if (UnitsTookDamage(plan))
		{
			EscalateSyndicate(job, config, "Syndicate crew returned fire!");
			return;
		}

		float truckHealth = HOB_CargoRouteHelper.GetEntityHealth01(job.m_Truck);
		if (plan.m_bWarningShown && truckHealth < plan.m_fTruckHealthBaseline - 0.02)
		{
			EscalateSyndicate(job, config, "Syndicate crew returned fire!");
			return;
		}

		float dist = vector.Distance(job.m_Truck.GetOrigin(), plan.m_vAmbushPos);
		bool inBlock = dist <= config.m_fBlockRadiusM;
		float speed = HOB_CargoRouteHelper.GetHorizontalSpeedMps(job.m_Truck);
		float nowS = GetGame().GetWorld().GetWorldTime();

		if (inBlock)
		{
			if (!plan.m_bInBlockZone)
			{
				plan.m_bInBlockZone = true;
				plan.m_fBlockEnteredAtS = nowS;
			}

			if (speed <= config.m_fStopSpeedMps)
			{
				plan.m_bStoppedInBlock = true;
				plan.m_fFastThroughSinceS = -1;
				return;
			}

			if (speed >= config.m_fRunThroughSpeedMps)
			{
				if (plan.m_fFastThroughSinceS < 0)
					plan.m_fFastThroughSinceS = nowS;
				else if ((nowS - plan.m_fFastThroughSinceS) >= config.m_fRunThroughGraceS)
					EscalateSyndicate(job, config, "Syndicate crew — you didn't stop!");
			}
			else
			{
				plan.m_fFastThroughSinceS = -1;
			}
		}
		else if (plan.m_bInBlockZone && !plan.m_bStoppedInBlock && plan.m_bWarningShown)
		{
			EscalateSyndicate(job, config, "Syndicate crew — you blew through the block!");
		}
	}

	protected static void TickEscalatedSyndicate(HOB_CargoDeliveryJob job, HOB_CargoAmbushConfig config)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (!plan || !plan.m_bEscalated || plan.m_bCargoTaken)
			return;

		vector truckPos = job.m_Truck.GetOrigin();
		foreach (IEntity unit : plan.m_aUnits)
		{
			if (!unit)
				continue;
			HOB_AIHelper.MoveToward(unit, truckPos, 5.0);
		}

		float dist = vector.Distance(truckPos, plan.m_vAmbushPos);
		if (dist > config.m_fRebelCargoReachM)
			return;

		float speed = HOB_CargoRouteHelper.GetHorizontalSpeedMps(job.m_Truck);
		if (speed > config.m_fStopSpeedMps)
			return;

		HFB_M923LogisticsHelper.ClearCargoFromVehicle(job.m_Truck);
		plan.m_bCargoTaken = true;
		SCR_HintManagerComponent.ShowCustomHint("Syndicate hijacked the cargo!", "HCI Logistics", 12.0);
		plan.m_eState = HOB_CargoAmbushState.RESOLVED;
	}

	protected static bool UnitsTookDamage(HOB_CargoAmbushPlan plan)
	{
		if (!plan)
			return false;

		if (plan.m_Vehicle && plan.m_aUnitHealthBaseline.Count() > 0)
		{
			float vehicleHealth = HOB_CargoRouteHelper.GetEntityHealth01(plan.m_Vehicle);
			if (vehicleHealth < plan.m_aUnitHealthBaseline[0] - 0.02)
				return true;
		}

		int baselineOffset = 0;
		if (plan.m_Vehicle)
			baselineOffset = 1;

		for (int i = 0; i < plan.m_aUnits.Count(); i++)
		{
			IEntity unit = plan.m_aUnits[i];
			if (!unit)
				continue;

			int baselineIdx = i + baselineOffset;
			if (baselineIdx >= plan.m_aUnitHealthBaseline.Count())
				continue;

			float health = HOB_CargoRouteHelper.GetEntityHealth01(unit);
			if (health < plan.m_aUnitHealthBaseline[baselineIdx] - 0.02)
				return true;
		}

		return false;
	}

	protected static void EscalateSyndicate(
		HOB_CargoDeliveryJob job,
		HOB_CargoAmbushConfig config,
		string hint)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (!plan || plan.m_bEscalated)
			return;

		plan.m_bEscalated = true;
		plan.m_eState = HOB_CargoAmbushState.ESCALATED;

		SCR_HintManagerComponent.ShowCustomHint(hint, "HCI Logistics", 10.0);
		ReplaceSyndicateWithArmed(plan, config);

		foreach (IEntity unit : plan.m_aUnits)
		{
			if (!unit)
				continue;
			HOB_AIHelper.ActivateAI(unit);
			CharacterControllerComponent ctrl =
				CharacterControllerComponent.Cast(unit.FindComponent(CharacterControllerComponent));
			if (ctrl)
				ctrl.SetCanMove(true);
		}
	}

	protected static void ReplaceSyndicateWithArmed(HOB_CargoAmbushPlan plan, HOB_CargoAmbushConfig config)
	{
		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		ResourceName armedPrefab = cat.m_rSyndicateOvertPrefab;
		if (armedPrefab == ResourceName.Empty)
			armedPrefab = "{9A7C4D1F00000132}Prefabs/Characters/Syndicate/HFB_Syn_Enforcer_Street_PPSH.et";

		plan.m_aUnitHealthBaseline.Clear();

		if (plan.m_Vehicle)
			plan.m_aUnitHealthBaseline.Insert(HOB_CargoRouteHelper.GetEntityHealth01(plan.m_Vehicle));

		for (int i = 0; i < plan.m_aUnits.Count(); i++)
		{
			IEntity oldUnit = plan.m_aUnits[i];
			vector pos = plan.m_vAmbushPos;
			float yaw = plan.m_fHeadingDeg;
			if (oldUnit)
			{
				pos = oldUnit.GetOrigin();
				vector mat[4];
				oldUnit.GetWorldTransform(mat);
				vector angles = Math3D.MatrixToAngles(mat);
				yaw = angles[0];
				SCR_EntityHelper.DeleteEntityAndChildren(oldUnit);
			}

			IEntity armed = HOB_EntityTracker.SpawnAt(armedPrefab, pos);
			if (!armed)
				continue;

			SetEntityYaw(armed, yaw, pos);
			plan.m_aUnits[i] = armed;
			plan.m_aUnitHealthBaseline.Insert(HOB_CargoRouteHelper.GetEntityHealth01(armed));
		}
	}

	protected static void DeleteAmbushUnits(HOB_CargoDeliveryJob job)
	{
		HOB_CargoAmbushPlan plan = job.m_Ambush;
		if (!plan)
			return;

		if (plan.m_Vehicle)
			SCR_EntityHelper.DeleteEntityAndChildren(plan.m_Vehicle);
		plan.m_Vehicle = null;

		foreach (IEntity unit : plan.m_aUnits)
		{
			if (unit)
				SCR_EntityHelper.DeleteEntityAndChildren(unit);
		}

		plan.m_aUnits.Clear();
		plan.m_aUnitHealthBaseline.Clear();
	}

	protected static void SetEntityYaw(IEntity entity, float yawDeg, vector pos)
	{
		if (!entity)
			return;

		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		vector angles = Vector(yawDeg, 0, 0);
		Math3D.AnglesToMatrix(angles, mat);
		mat[3] = pos;
		entity.SetWorldTransform(mat);
	}

	protected static vector RotateOffset(vector offset, float yawDeg)
	{
		float rad = yawDeg * Math.DEG2RAD;
		float cosA = Math.Cos(rad);
		float sinA = Math.Sin(rad);
		float x = offset[0] * cosA - offset[2] * sinA;
		float z = offset[0] * sinA + offset[2] * cosA;
		return Vector(x, offset[1], z);
	}
}

class HOB_CargoAmbushConfig : Managed
{
	float m_fManifestRadiusM;
	float m_fActivateRadiusM;
	float m_fBlockRadiusM;
	float m_fStopSpeedMps;
	float m_fRunThroughSpeedMps;
	float m_fRunThroughGraceS;
	float m_fRebelCargoReachM;
	int m_iRebelUnitCount;
	int m_iSyndicateUnitCount;

	void HOB_CargoAmbushConfig(
		float manifestRadiusM,
		float activateRadiusM,
		float blockRadiusM,
		float stopSpeedMps,
		float runThroughSpeedMps,
		float runThroughGraceS,
		float rebelCargoReachM,
		int rebelUnitCount,
		int syndicateUnitCount)
	{
		m_fManifestRadiusM = manifestRadiusM;
		m_fActivateRadiusM = activateRadiusM;
		m_fBlockRadiusM = blockRadiusM;
		m_fStopSpeedMps = stopSpeedMps;
		m_fRunThroughSpeedMps = runThroughSpeedMps;
		m_fRunThroughGraceS = runThroughGraceS;
		m_fRebelCargoReachM = rebelCargoReachM;
		m_iRebelUnitCount = rebelUnitCount;
		m_iSyndicateUnitCount = syndicateUnitCount;
	}
}
