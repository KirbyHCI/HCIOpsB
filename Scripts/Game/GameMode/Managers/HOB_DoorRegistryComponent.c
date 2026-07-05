[EntityEditorProps(category: "HOB/Managers", description: "Registers locked doors and site-owner key mapping.")]
class HOB_DoorRegistryComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_DoorRegistryComponent : SCR_BaseGameModeComponent
{
	protected static HOB_DoorRegistryComponent s_Instance;

	[Attribute("", UIWidgets.ResourceNamePicker, "Door key item prefab", "et")]
	ResourceName m_rDoorKeyItemPrefab;

	[Attribute("0", UIWidgets.CheckBox, "Enable door registry + key routing (OFF during amenity playtest)")]
	bool m_bEnabled;

	[Attribute("1", UIWidgets.CheckBox, "Start configured doors locked")]
	bool m_bStartLocked;

	[Attribute("", UIWidgets.Object, "Door A entity")]
	IEntity m_DoorA;
	[Attribute("timber_hq", UIWidgets.EditBox, "Door A site id")]
	string m_sDoorASiteId;
	[Attribute("door-timber-hq", UIWidgets.EditBox, "Door A key id")]
	string m_sDoorAKeyId;
	[Attribute("company", UIWidgets.EditBox, "Door A owner org")]
	string m_sDoorAOwnerOrg;

	[Attribute("", UIWidgets.Object, "Door B entity")]
	IEntity m_DoorB;
	[Attribute("north_quarry", UIWidgets.EditBox, "Door B site id")]
	string m_sDoorBSiteId;
	[Attribute("door-north-quarry", UIWidgets.EditBox, "Door B key id")]
	string m_sDoorBKeyId;
	[Attribute("company", UIWidgets.EditBox, "Door B owner org")]
	string m_sDoorBOwnerOrg;

	[Attribute("", UIWidgets.Object, "Door C entity")]
	IEntity m_DoorC;
	[Attribute("syndicate_club_central", UIWidgets.EditBox, "Door C site id")]
	string m_sDoorCSiteId;
	[Attribute("door-syn-club", UIWidgets.EditBox, "Door C key id")]
	string m_sDoorCKeyId;
	[Attribute("syndicate", UIWidgets.EditBox, "Door C owner org")]
	string m_sDoorCOwnerOrg;

	[Attribute("", UIWidgets.Object, "Door D entity")]
	IEntity m_DoorD;
	[Attribute("assembly_complex", UIWidgets.EditBox, "Door D site id")]
	string m_sDoorDSiteId;
	[Attribute("door-assembly", UIWidgets.EditBox, "Door D key id")]
	string m_sDoorDKeyId;
	[Attribute("civgov", UIWidgets.EditBox, "Door D owner org")]
	string m_sDoorDOwnerOrg;

	protected ref map<string, string> m_mSiteToKey;
	protected ref map<string, float> m_mSiteToBdLockId;

	static HOB_DoorRegistryComponent Get()
	{
		return s_Instance;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		s_Instance = this;
		m_mSiteToKey = new map<string, string>;
		m_mSiteToBdLockId = new map<string, float>;

		if (SCR_Global.IsEditMode() || !Replication.IsServer() || !m_bEnabled)
			return;

		RegisterDoor(m_DoorA, m_sDoorASiteId, m_sDoorAKeyId, m_sDoorAOwnerOrg);
		RegisterDoor(m_DoorB, m_sDoorBSiteId, m_sDoorBKeyId, m_sDoorBOwnerOrg);
		RegisterDoor(m_DoorC, m_sDoorCSiteId, m_sDoorCKeyId, m_sDoorCOwnerOrg);
		RegisterDoor(m_DoorD, m_sDoorDSiteId, m_sDoorDKeyId, m_sDoorDOwnerOrg);
	}

	override void OnDelete(IEntity owner)
	{
		if (s_Instance == this)
			s_Instance = null;
		super.OnDelete(owner);
	}

	string GetKeyForSite(string siteId)
	{
		if (!m_mSiteToKey || siteId.IsEmpty())
			return "";
		string keyId;
		if (m_mSiteToKey.Find(siteId, keyId))
			return keyId;
		return "";
	}

	bool GiveSiteOwnerKey(IEntity ownerActor, string siteId)
	{
		if (!m_bEnabled || !Replication.IsServer() || !ownerActor || siteId.IsEmpty())
			return false;

		string keyId;
		float bdLockId;
		if (TryGetSiteBdKey(siteId, keyId, bdLockId))
			return GiveBdKey(ownerActor, keyId, bdLockId);

		keyId = GetKeyForSite(siteId);
		if (keyId.IsEmpty())
			return false;
		return GiveKey(ownerActor, keyId);
	}

	bool GiveNearestClusterKey(IEntity ownerActor, vector pos)
	{
		if (!m_bEnabled || !Replication.IsServer() || !ownerActor)
			return false;

		float bdLockId;
		string keyId;
		if (!HOB_AutoDoorLockRegistry.FindNearestClusterKey(pos, bdLockId, keyId))
			return false;

		return GiveBdKey(ownerActor, keyId, bdLockId);
	}

	void RegisterSiteBdKey(string siteId, string keyId, float bdLockId)
	{
		if (siteId.IsEmpty() || keyId.IsEmpty() || bdLockId == 0)
			return;

		m_mSiteToKey.Set(siteId, keyId);
		m_mSiteToBdLockId.Set(siteId, bdLockId);
	}

	protected bool TryGetSiteBdKey(string siteId, out string keyId, out float bdLockId)
	{
		keyId = "";
		bdLockId = 0;
		if (!m_mSiteToKey || !m_mSiteToBdLockId || siteId.IsEmpty())
			return false;

		if (!m_mSiteToKey.Find(siteId, keyId) || keyId == "")
			return false;
		if (!m_mSiteToBdLockId.Find(siteId, bdLockId) || bdLockId == 0)
			return false;
		return true;
	}

	protected ResourceName ResolveDoorKeyPrefab()
	{
		if (m_rDoorKeyItemPrefab != ResourceName.Empty)
			return m_rDoorKeyItemPrefab;
		return "{8F3C91D400000400}Prefabs/Items/HOB_DoorKey.et";
	}

	protected ResourceName ResolveBdDoorKeyPrefab()
	{
		return ResolveDoorKeyPrefab();
	}

	protected void RegisterDoor(IEntity door, string siteId, string keyId, string ownerOrg)
	{
		if (!door || keyId.IsEmpty())
			return;

		HOB_DoorLockComponent lockComp = HOB_DoorLockComponent.Cast(door.FindComponent(HOB_DoorLockComponent));
		if (!lockComp)
		{
			Print(string.Format("[HOB] DoorRegistry: door %1 missing HOB_DoorLockComponent", door), LogLevel.WARNING);
			return;
		}

		lockComp.SetKeyId(keyId);
		lockComp.SetOwnerOrg(ownerOrg);
		lockComp.SetLocked(m_bStartLocked);

		if (!siteId.IsEmpty())
			m_mSiteToKey.Set(siteId, keyId);
	}

	protected bool GiveKey(IEntity ownerActor, string keyId)
	{
		return GiveKey(ownerActor, keyId, 0);
	}

	protected bool GiveBdKey(IEntity ownerActor, string keyId, float bdLockId)
	{
		return GiveKey(ownerActor, keyId, bdLockId);
	}

	protected bool GiveKey(IEntity ownerActor, string keyId, float bdLockId)
	{
		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(ownerActor.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		autoptr array<IEntity> items = new array<IEntity>;
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (!item)
				continue;
			HOB_KeyItemComponent existing = HOB_KeyItemComponent.Cast(item.FindComponent(HOB_KeyItemComponent));
			if (!existing)
				continue;
			if (existing.GetKeyId() == keyId)
				return true;
			if (bdLockId != 0 && existing.GetBdLockId() == bdLockId)
				return true;
		}

		ResourceName prefab = ResolveDoorKeyPrefab();
		if (bdLockId != 0)
			prefab = ResolveBdDoorKeyPrefab();

		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print("[HOB] DoorRegistry: invalid key item prefab", LogLevel.WARNING);
			return false;
		}

		EntitySpawnParams params();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = ownerActor.GetOrigin();
		IEntity keyItem = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!keyItem)
			return false;

		HOB_KeyItemComponent keyComp = HOB_KeyItemComponent.Cast(keyItem.FindComponent(HOB_KeyItemComponent));
		if (keyComp)
		{
			keyComp.SetKeyId(keyId);
			if (bdLockId != 0)
				keyComp.SetBdLockId(bdLockId);
		}

		if (inventory.TryInsertItem(keyItem))
			return true;

		SCR_EntityHelper.DeleteEntityAndChildren(keyItem);
		return false;
	}
}

