[EntityEditorProps(category: "HOB/Managers", description: "Maintains PMC base fleet (mixed HFB vehicles) with destroy/idle respawn rules.")]
class HOB_VehicleRespawnManagerComponentClass : SCR_BaseGameModeComponentClass
{
}

enum HOB_FleetPlacementMode
{
	AUTO,
	LAYER_PLACED
}

class HOB_VehicleRespawnManagerComponent : SCR_BaseGameModeComponent
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Legacy single prefab (used only when fleet slots empty)", "et")]
	ResourceName m_rVehiclePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Fleet slot 1 — Gatoma", "et")]
	ResourceName m_rFleetSlot0;

	[Attribute("", UIWidgets.ResourceNamePicker, "Fleet slot 2 — Gatoma", "et")]
	ResourceName m_rFleetSlot1;

	[Attribute("", UIWidgets.ResourceNamePicker, "Fleet slot 3 — S105 sedan", "et")]
	ResourceName m_rFleetSlot2;

	[Attribute("", UIWidgets.ResourceNamePicker, "Fleet slot 4 — transport truck", "et")]
	ResourceName m_rFleetSlot3;

	[Attribute("1250 0 3168", UIWidgets.EditBox, "Fleet center (ignored when anchor to PMC spawn is on)")]
	vector m_vFleetCenter;

	[Attribute("1", UIWidgets.CheckBox, "Use HFB_PMC SCR_SpawnPoint + fleet offset")]
	bool m_bAnchorToPmcSpawn;

	[Attribute("8 0 -8", UIWidgets.EditBox, "Fleet center offset from PMC spawn")]
	vector m_vFleetOffsetFromSpawn;

	[Attribute("4", UIWidgets.EditBox, "Vehicle count")]
	int m_iVehicleCount;

	[Attribute("8", UIWidgets.EditBox, "Spacing meters")]
	float m_fSpacingM;

	[Attribute("500", UIWidgets.EditBox, "Idle radius meters")]
	float m_fIdleRadiusM;

	[Attribute("3600", UIWidgets.EditBox, "Idle respawn delay seconds")]
	float m_fIdleRespawnSeconds;

	[Attribute("15000", UIWidgets.EditBox, "Check interval milliseconds")]
	int m_iCheckIntervalMs;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_FleetPlacementMode), desc: "AUTO = spawn fleet grid from PMC spawn; LAYER_PLACED = track vehicles placed in Workbench (HOB Placed Fleet Vehicle)")]
	HOB_FleetPlacementMode m_ePlacementMode;

	[Attribute("0", UIWidgets.CheckBox, "Enable base fleet spawning/respawn. OFF by default for boot-spike testing.")]
	bool m_bEnableFleetSpawn;

	[Attribute("180", UIWidgets.EditBox, "Spawn yaw degrees")]
	float m_fSpawnYaw;

	protected ref array<vector> m_aSpawnPoints;
	protected ref array<IEntity> m_aVehicles;
	protected ref array<ref HOB_PlacedFleetRecord> m_aPlacedFleet;
	protected float m_fLastPlayerNearTime;
	protected bool m_bFleetTickScheduled;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		if (m_ePlacementMode == HOB_FleetPlacementMode.AUTO && m_bAnchorToPmcSpawn)
		{
			m_vFleetCenter = HOB_PmcBaseAnchor.ResolveFleetCenter("HFB_PMC", m_vFleetOffsetFromSpawn);
			Print(string.Format("[HOB] VehicleRespawn: fleet anchor from PMC spawn -> %1", m_vFleetCenter.ToString()));
		}
		else if (m_ePlacementMode == HOB_FleetPlacementMode.LAYER_PLACED)
		{
			Print("[HOB] VehicleRespawn: LAYER_PLACED — track fleet vehicles placed in Workbench (HOB Placed Fleet Vehicle)");
		}

		m_aSpawnPoints = new array<vector>;
		m_aVehicles = new array<IEntity>;
		m_aPlacedFleet = new array<ref HOB_PlacedFleetRecord>;
		if (m_ePlacementMode == HOB_FleetPlacementMode.AUTO)
			BuildSpawnPoints();
		else
			SyncLayerPlacedFleet();
		m_fLastPlayerNearTime = GetGame().GetWorld().GetWorldTime();

		if (!m_bEnableFleetSpawn)
		{
			Print("[HOB] VehicleRespawn: fleet spawn disabled (toggle m_bEnableFleetSpawn to test)");
			return;
		}

		StartFleetLoop();
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(TickFleet);
		m_bFleetTickScheduled = false;
		super.OnDelete(owner);
	}

	void EnsureRuntimeEnabled()
	{
		if (!Replication.IsServer() || !m_bEnableFleetSpawn)
			return;

		StartFleetLoop();
	}

	protected void StartFleetLoop()
	{
		SpawnMissingVehicles();

		if (m_bFleetTickScheduled)
			return;

		GetGame().GetCallqueue().CallLater(TickFleet, Math.Max(2000, m_iCheckIntervalMs), true);
		m_bFleetTickScheduled = true;
	}

	protected void SyncLayerPlacedFleet()
	{
		array<ref HOB_PlacedFleetRecord> records = HOB_PlacedAmenityRegistry.GetFleetRecords();
		if (!records)
			return;

		m_aPlacedFleet.Clear();
		m_aSpawnPoints.Clear();
		m_aVehicles.Clear();

		foreach (HOB_PlacedFleetRecord record : records)
		{
			if (!record || !record.m_Entity)
				continue;

			m_aPlacedFleet.Insert(record);
			m_aSpawnPoints.Insert(record.m_aTransform[3]);
			m_aVehicles.Insert(record.m_Entity);
		}

		if (m_aSpawnPoints.Count() > 0)
			m_vFleetCenter = ComputeFleetCenter(m_aSpawnPoints);

		Print(string.Format("[HOB] VehicleRespawn: synced %1 layer-placed fleet vehicle(s)", m_aPlacedFleet.Count()));
	}

	protected vector ComputeFleetCenter(array<vector> points)
	{
		if (!points || points.Count() == 0)
			return m_vFleetCenter;

		vector sum = vector.Zero;
		foreach (vector point : points)
			sum = sum + point;

		return sum * (1.0 / points.Count());
	}

	protected void BuildSpawnPoints()
	{
		if (!m_aSpawnPoints)
			m_aSpawnPoints = new array<vector>;
		m_aSpawnPoints.Clear();

		int count = Math.Max(1, m_iVehicleCount);
		for (int i = 0; i < count; i++)
		{
			int lane = i - ((i / 2) * 2);
			int row = i / 2;
			vector offset = Vector(lane * m_fSpacingM, 0, row * m_fSpacingM);
			vector pos = m_vFleetCenter + offset;
			pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + 0.05;
			m_aSpawnPoints.Insert(pos);
		}
	}

	protected void TickFleet()
	{
		if (!Replication.IsServer() || !m_bEnableFleetSpawn)
			return;

		if (m_ePlacementMode == HOB_FleetPlacementMode.LAYER_PLACED)
		{
			array<ref HOB_PlacedFleetRecord> records = HOB_PlacedAmenityRegistry.GetFleetRecords();
			if (records && records.Count() != m_aPlacedFleet.Count())
				SyncLayerPlacedFleet();
		}

		SpawnMissingVehicles();

		float now = GetGame().GetWorld().GetWorldTime();
		if (IsAnyPlayerNearFleet())
		{
			m_fLastPlayerNearTime = now;
			return;
		}

		if ((now - m_fLastPlayerNearTime) < m_fIdleRespawnSeconds)
			return;

		Print("[HOB] VehicleRespawn: idle threshold reached, respawning fleet");
		RespawnEntireFleet();
		m_fLastPlayerNearTime = now;
	}

	protected bool IsAnyPlayerNearFleet()
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return false;

		autoptr array<int> ids = new array<int>;
		pm.GetPlayers(ids);

		foreach (int id : ids)
		{
			IEntity player = pm.GetPlayerControlledEntity(id);
			if (!player)
				continue;

			if (vector.Distance(player.GetOrigin(), m_vFleetCenter) <= m_fIdleRadiusM)
				return true;
		}

		return false;
	}

	protected void RespawnEntireFleet()
	{
		if (!m_bEnableFleetSpawn || !m_aVehicles)
			return;

		if (m_ePlacementMode == HOB_FleetPlacementMode.LAYER_PLACED)
		{
			for (int i = 0; i < m_aVehicles.Count(); i++)
			{
				IEntity vehicle = m_aVehicles[i];
				if (vehicle)
					SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
				m_aVehicles[i] = null;
			}
			SpawnMissingVehicles();
			return;
		}

		foreach (IEntity vehicle : m_aVehicles)
		{
			if (vehicle)
				SCR_EntityHelper.DeleteEntityAndChildren(vehicle);
		}
		m_aVehicles.Clear();
		SpawnMissingVehicles();
	}

	protected void SpawnMissingVehicles()
	{
		if (!m_bEnableFleetSpawn)
			return;

		float t0 = GetGame().GetWorld().GetWorldTime();
		int spawned = 0;

		if (!m_aVehicles)
			m_aVehicles = new array<IEntity>;

		while (m_aVehicles.Count() < m_aSpawnPoints.Count())
			m_aVehicles.Insert(null);

		for (int i = 0; i < m_aSpawnPoints.Count(); i++)
		{
			IEntity tracked = m_aVehicles[i];
			if (tracked && IsVehicleDestroyed(tracked))
			{
				SCR_EntityHelper.DeleteEntityAndChildren(tracked);
				m_aVehicles[i] = null;
				tracked = null;
			}

			if (tracked)
				continue;

			ResourceName prefab = ResolveFleetPrefab(i);
			if (prefab == ResourceName.Empty)
				continue;

			vector spawnPos = m_aSpawnPoints[i];
			vector spawnTransform[4];
			if (m_ePlacementMode == HOB_FleetPlacementMode.LAYER_PLACED && i < m_aPlacedFleet.Count() && m_aPlacedFleet[i])
				HOB_PlacedAmenityRegistry.CopyMatrix4(m_aPlacedFleet[i].m_aTransform, spawnTransform);
			else
			{
				Math3D.MatrixIdentity4(spawnTransform);
				spawnTransform[3] = spawnPos;
			}

			IEntity vehicle = SpawnVehicleAtTransform(spawnTransform, prefab);
			if (!vehicle)
				continue;

			m_aVehicles[i] = vehicle;
			if (m_ePlacementMode == HOB_FleetPlacementMode.LAYER_PLACED && i < m_aPlacedFleet.Count() && m_aPlacedFleet[i])
				m_aPlacedFleet[i].m_Entity = vehicle;

			spawned++;
		}

		HOB_WorldSimDebug.FeatureTiming("fleet_spawn", GetGame().GetWorld().GetWorldTime() - t0, spawned);
	}

	protected ResourceName ResolveFleetPrefab(int slotIndex)
	{
		if (m_ePlacementMode == HOB_FleetPlacementMode.LAYER_PLACED && m_aPlacedFleet && slotIndex >= 0 && slotIndex < m_aPlacedFleet.Count())
		{
			HOB_PlacedFleetRecord record = m_aPlacedFleet[slotIndex];
			if (record && record.m_Prefab != ResourceName.Empty)
				return record.m_Prefab;
		}

		ResourceName prefab = ResourceName.Empty;
		switch (slotIndex)
		{
			case 0:
				prefab = m_rFleetSlot0;
				break;
			case 1:
				prefab = m_rFleetSlot1;
				break;
			case 2:
				prefab = m_rFleetSlot2;
				break;
			case 3:
				prefab = m_rFleetSlot3;
				break;
		}

		if (prefab != ResourceName.Empty)
			return prefab;

		prefab = DefaultFleetPrefab(slotIndex);
		if (prefab != ResourceName.Empty)
			return prefab;

		return m_rVehiclePrefab;
	}

	protected ResourceName DefaultFleetPrefab(int slotIndex)
	{
		switch (slotIndex)
		{
			case 0:
			case 1:
				return "{9A7C4D1F00000233}Prefabs/Vehicles/PMC/HFB_PMC_Gatoma_Base_Uparmored.et";
			case 2:
				return "{9A7C4D1F0000022B}Prefabs/Vehicles/PMC/HFB_PMC_S105_Uparmored.et";
			case 3:
				return "{9A7C4D1F00000229}Prefabs/Vehicles/PMC/HFB_PMC_M923_Transport_Uparmored.et";
		}

		return ResourceName.Empty;
	}

	protected IEntity SpawnVehicleAt(vector position, ResourceName prefab)
	{
		vector transform[4];
		Math3D.MatrixIdentity4(transform);
		transform[3] = position;
		return SpawnVehicleAtTransform(transform, prefab);
	}

	protected IEntity SpawnVehicleAtTransform(vector transform[4], ResourceName prefab)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print(string.Format("[HOB] VehicleRespawn: invalid vehicle prefab %1", prefab), LogLevel.WARNING);
			return null;
		}

		vector position = transform[3];
		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = position;

		IEntity vehicle = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!vehicle)
			return null;

		vector spawnTransform[4];
		HOB_PlacedAmenityRegistry.CopyMatrix4(transform, spawnTransform);
		if (m_ePlacementMode == HOB_FleetPlacementMode.AUTO)
		{
			vector angles = Math3D.MatrixToAngles(spawnTransform);
			angles[0] = m_fSpawnYaw;
			Math3D.AnglesToMatrix(angles, spawnTransform);
		}
		spawnTransform[3] = position;
		vehicle.SetWorldTransform(spawnTransform);

		HOB_VehicleFmRadioHelper.NotifyVehicleSpawned(vehicle);

		Print(string.Format("[HOB] VehicleRespawn: spawned %1 at %2", prefab, position.ToString()));
		return vehicle;
	}

	protected bool IsVehicleDestroyed(IEntity vehicle)
	{
		if (!vehicle)
			return true;

		SCR_DamageManagerComponent damage =
			SCR_DamageManagerComponent.Cast(vehicle.FindComponent(SCR_DamageManagerComponent));
		if (!damage)
			return false;
		return damage.GetState() == EDamageState.DESTROYED;
	}
}
