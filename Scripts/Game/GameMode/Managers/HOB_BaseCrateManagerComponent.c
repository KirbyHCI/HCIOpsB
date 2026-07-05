[EntityEditorProps(category: "HOB/Managers", description: "Spawns and maintains issued gear crates/lockers at base.")]
class HOB_BaseCrateManagerComponentClass : SCR_BaseGameModeComponentClass
{
}

enum HOB_GearCratePlacementMode
{
	AUTO,
	LAYER_PLACED
}

class HOB_BaseCrateManagerComponent : SCR_BaseGameModeComponent
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Crate/locker prefab #1", "et")]
	ResourceName m_rCratePrefabA;

	[Attribute("", UIWidgets.ResourceNamePicker, "Crate/locker prefab #2", "et")]
	ResourceName m_rCratePrefabB;

	[Attribute("", UIWidgets.ResourceNamePicker, "Crate/locker prefab #3", "et")]
	ResourceName m_rCratePrefabC;

	[Attribute("1250 0 3168", UIWidgets.EditBox, "Base center (ignored when anchor to PMC spawn is on)")]
	vector m_vBaseCenter;

	[Attribute("1", UIWidgets.CheckBox, "Use HFB_PMC SCR_SpawnPoint on layer as crate anchor")]
	bool m_bAnchorToPmcSpawn;

	[Attribute("6 0 2", UIWidgets.EditBox, "Offset A")]
	vector m_vOffsetA;

	[Attribute("9 0 -1", UIWidgets.EditBox, "Offset B")]
	vector m_vOffsetB;

	[Attribute("12 0 3", UIWidgets.EditBox, "Offset C")]
	vector m_vOffsetC;

	[Attribute("15000", UIWidgets.EditBox, "Check interval (ms)")]
	int m_iCheckIntervalMs;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_GearCratePlacementMode), desc: "AUTO = spawn at offsets from PMC spawn; LAYER_PLACED = provision layer entities with HOB Placed Gear Crate")]
	HOB_GearCratePlacementMode m_ePlacementMode;

	[Attribute("0", UIWidgets.CheckBox, "Enable base crate/locker spawning. OFF by default for boot-spike testing.")]
	bool m_bEnableCrateSpawn;

	[Attribute("", UIWidgets.ResourceNamePicker, "Glock 17 prefab", "et")]
	ResourceName m_rGlockPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Glock ammo prefab", "et")]
	ResourceName m_rGlockAmmoPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Chungus M870 prefab", "et")]
	ResourceName m_rM870Prefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "M870 ammo prefab", "et")]
	ResourceName m_rM870AmmoPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Modernized Vz61 prefab", "et")]
	ResourceName m_rVz61Prefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Vz61 ammo prefab", "et")]
	ResourceName m_rVz61AmmoPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "RHS AR-15 prefab", "et")]
	ResourceName m_rAr15Prefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "AR-15 ammo prefab", "et")]
	ResourceName m_rAr15AmmoPrefab;

	[Attribute("6", UIWidgets.EditBox, "Ammo stack count per weapon family")]
	int m_iAmmoPerFamily;

	protected ref array<ResourceName> m_aPrefabs;
	protected ref array<vector> m_aOffsets;
	protected ref array<IEntity> m_aCrates;
	protected ref array<bool> m_aProvisioned;
	protected bool m_bCrateTickScheduled;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		if (m_ePlacementMode == HOB_GearCratePlacementMode.AUTO && m_bAnchorToPmcSpawn)
		{
			m_vBaseCenter = HOB_PmcBaseAnchor.ResolveCrateCenter();
			Print(string.Format("[HOB] BaseCrates: anchor from PMC spawn -> %1", m_vBaseCenter.ToString()));
		}
		else if (m_ePlacementMode == HOB_GearCratePlacementMode.LAYER_PLACED)
		{
			Print("[HOB] BaseCrates: LAYER_PLACED — provision gear crates placed in Workbench (HOB Placed Gear Crate)");
		}

		m_aPrefabs = new array<ResourceName>;
		m_aPrefabs.Insert(m_rCratePrefabA);
		m_aPrefabs.Insert(m_rCratePrefabB);
		m_aPrefabs.Insert(m_rCratePrefabC);

		m_aOffsets = new array<vector>;
		m_aOffsets.Insert(m_vOffsetA);
		m_aOffsets.Insert(m_vOffsetB);
		m_aOffsets.Insert(m_vOffsetC);

		m_aCrates = new array<IEntity>;
		m_aProvisioned = new array<bool>;

		if (!m_bEnableCrateSpawn)
		{
			Print("[HOB] BaseCrates: spawn disabled (toggle m_bEnableCrateSpawn to test)");
			return;
		}

		StartCrateLoop();
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(SpawnOrRepairCrates);
		m_bCrateTickScheduled = false;
		super.OnDelete(owner);
	}

	void EnsureRuntimeEnabled()
	{
		if (!Replication.IsServer() || !m_bEnableCrateSpawn)
			return;

		StartCrateLoop();
	}

	protected void StartCrateLoop()
	{
		SpawnOrRepairCrates();

		if (m_bCrateTickScheduled)
			return;

		GetGame().GetCallqueue().CallLater(SpawnOrRepairCrates, Math.Max(2000, m_iCheckIntervalMs), true);
		m_bCrateTickScheduled = true;
	}

	protected void SpawnOrRepairCrates()
	{
		if (!Replication.IsServer() || !m_bEnableCrateSpawn)
			return;

		float t0 = GetGame().GetWorld().GetWorldTime();
		int spawned = 0;

		if (m_ePlacementMode == HOB_GearCratePlacementMode.LAYER_PLACED)
		{
			spawned = SyncLayerPlacedCrates();
			ProvisionCrates();
			HOB_WorldSimDebug.FeatureTiming("crate_provision", GetGame().GetWorld().GetWorldTime() - t0, spawned);
			return;
		}

		if (!m_aPrefabs || !m_aOffsets)
			return;

		if (!m_aCrates)
			m_aCrates = new array<IEntity>;

		while (m_aCrates.Count() < m_aPrefabs.Count())
			m_aCrates.Insert(null);
		while (m_aProvisioned.Count() < m_aPrefabs.Count())
			m_aProvisioned.Insert(false);

		for (int i = 0; i < m_aPrefabs.Count(); i++)
		{
			ResourceName prefab = m_aPrefabs[i];
			if (prefab == ResourceName.Empty)
				continue;

			if (i < m_aCrates.Count() && m_aCrates[i])
				continue;

			vector pos = m_vBaseCenter + m_aOffsets[i];
			pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + 0.05;
			IEntity crate = SpawnPrefab(prefab, pos);
			if (!crate)
			{
				Print(string.Format("[HOB] BaseCrates: failed to spawn prefab %1", prefab), LogLevel.WARNING);
				continue;
			}

			m_aCrates[i] = crate;
			m_aProvisioned[i] = false;
			spawned++;
			Print(string.Format("[HOB] BaseCrates: spawned crate #%1 at %2", i + 1, pos.ToString()));
		}

		ProvisionCrates();
		HOB_WorldSimDebug.FeatureTiming("crate_spawn", GetGame().GetWorld().GetWorldTime() - t0, spawned);
	}

	protected int SyncLayerPlacedCrates()
	{
		array<IEntity> placed = HOB_PlacedAmenityRegistry.GetGearCrates();
		if (!placed || placed.Count() == 0)
			return 0;

		if (!m_aCrates)
			m_aCrates = new array<IEntity>;
		if (!m_aProvisioned)
			m_aProvisioned = new array<bool>;

		int added = 0;
		foreach (IEntity crate : placed)
		{
			if (!crate)
				continue;
			if (m_aCrates.Contains(crate))
				continue;

			m_aCrates.Insert(crate);
			m_aProvisioned.Insert(false);
			added++;
		}

		return added;
	}

	protected IEntity SpawnPrefab(ResourceName prefab, vector pos)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = pos;
		return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
	}

	protected void ProvisionCrates()
	{
		if (!m_aCrates || !m_aProvisioned)
			return;

		for (int i = 0; i < m_aCrates.Count(); i++)
		{
			IEntity crate = m_aCrates[i];
			if (!crate)
				continue;
			if (i < m_aProvisioned.Count() && m_aProvisioned[i])
				continue;

			PopulateCrate(crate);
			if (i < m_aProvisioned.Count())
				m_aProvisioned[i] = true;
		}
	}

	protected void PopulateCrate(IEntity crate)
	{
		SpawnIntoStorage(crate, m_rGlockPrefab, 1);
		SpawnIntoStorage(crate, m_rGlockAmmoPrefab, Math.Max(0, m_iAmmoPerFamily));
		SpawnIntoStorage(crate, m_rM870Prefab, 1);
		SpawnIntoStorage(crate, m_rM870AmmoPrefab, Math.Max(0, m_iAmmoPerFamily));
		SpawnIntoStorage(crate, m_rVz61Prefab, 1);
		SpawnIntoStorage(crate, m_rVz61AmmoPrefab, Math.Max(0, m_iAmmoPerFamily));
		SpawnIntoStorage(crate, m_rAr15Prefab, 1);
		SpawnIntoStorage(crate, m_rAr15AmmoPrefab, Math.Max(0, m_iAmmoPerFamily));
	}

	protected void SpawnIntoStorage(IEntity owner, ResourceName prefab, int count)
	{
		if (!owner || prefab == ResourceName.Empty || count <= 0)
			return;

		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return;

		for (int i = 0; i < count; i++)
		{
			EntitySpawnParams params();
			params.TransformMode = ETransformMode.WORLD;
			params.Transform[3] = owner.GetOrigin();
			IEntity item = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
			if (!item)
				continue;

			if (!TryInsertIntoStorage(owner, item))
				SCR_EntityHelper.DeleteEntityAndChildren(item);
		}
	}

	protected bool TryInsertIntoStorage(IEntity root, IEntity item)
	{
		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(root.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		array<BaseInventoryStorageComponent> storages = new array<BaseInventoryStorageComponent>;
		inventory.GetStorages(storages);
		foreach (BaseInventoryStorageComponent storage : storages)
		{
			if (!storage)
				continue;

			int slotCount = storage.GetSlotsCount();
			for (int i = 0; i < slotCount; i++)
			{
				InventoryStorageSlot slot = storage.GetSlot(i);
				if (!slot)
					continue;
				if (inventory.TryInsertItemInStorage(item, storage, slot.GetID()))
					return true;
			}
		}

		return inventory.TryInsertItem(item);
	}
}
