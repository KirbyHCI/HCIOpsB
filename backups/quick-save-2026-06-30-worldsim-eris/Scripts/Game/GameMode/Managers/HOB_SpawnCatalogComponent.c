[ComponentEditorProps(category: "HOB/WorldSim", description: "Prefab catalog used by WorldSim presence/response spawners.")]
class HOB_SpawnCatalogComponentClass : ScriptComponentClass
{
}

class HOB_SpawnCatalogComponent : ScriptComponent
{
	protected static HOB_SpawnCatalogComponent s_Instance;

	// Defaults empty — HOB_FactionRegistry supplies fallbacks at runtime.
	// Non-empty Attribute() defaults force Workbench to validate hundreds of HFB prefabs on world open.
	[Attribute("", UIWidgets.ResourceNamePicker, "Site marker prefab", "et")]
	ResourceName m_rSiteMarkerPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Rebel actor prefab", "et")]
	ResourceName m_rRebelActorPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Syndicate covert actor prefab", "et")]
	ResourceName m_rSyndicateCovertPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Syndicate overt actor prefab", "et")]
	ResourceName m_rSyndicateOvertPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Syndicate boss prefab", "et")]
	ResourceName m_rSyndicateBossPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Civilian actor prefab", "et")]
	ResourceName m_rCivilianPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Business civilian prefab", "et")]
	ResourceName m_rBusinessCivilianPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "LE VIP/commander prefab", "et")]
	ResourceName m_rLeCommanderPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "LE police responder prefab", "et")]
	ResourceName m_rLePoliceResponderPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "LE gendarmerie responder prefab", "et")]
	ResourceName m_rLeGendarmerieResponderPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "LE GIGN responder prefab", "et")]
	ResourceName m_rLeGignResponderPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "EMS responder prefab", "et")]
	ResourceName m_rEmsResponderPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "PMC responder prefab", "et")]
	ResourceName m_rPmcResponderPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Close protection officer prefab", "et")]
	ResourceName m_rCpoPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Army responder prefab", "et")]
	ResourceName m_rArmyResponderPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Police response vehicle", "et")]
	ResourceName m_rPoliceVehiclePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Gendarmerie response vehicle", "et")]
	ResourceName m_rGendarmerieVehiclePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "GIGN armored response vehicle", "et")]
	ResourceName m_rGignArmoredVehiclePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "GIGN heavy response vehicle", "et")]
	ResourceName m_rGignHeavyVehiclePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "GIGN helicopter response vehicle", "et")]
	ResourceName m_rGignHeliVehiclePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "EMS response vehicle", "et")]
	ResourceName m_rEmsVehiclePrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "PMC patrol/response vehicle (black)", "et")]
	ResourceName m_rPmcGatomaBlackPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "PMC patrol/response vehicle (uparmored)", "et")]
	ResourceName m_rPmcGatomaUparmoredPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "PMC transport truck (black)", "et")]
	ResourceName m_rPmcM923BlackPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "PMC transport truck (uparmored)", "et")]
	ResourceName m_rPmcM923UparmoredPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "PMC VIP S105 (black)", "et")]
	ResourceName m_rPmcS105BlackPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "PMC VIP S105 (uparmored)", "et")]
	ResourceName m_rPmcS105UparmoredPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Syndicate S105 (black)", "et")]
	ResourceName m_rSyndicateS105BlackPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Syndicate S105 (uparmored)", "et")]
	ResourceName m_rSyndicateS105UparmoredPrefab;

	[Attribute("", UIWidgets.ResourceNamePicker, "Concealed armor vest for VIP/CPO detail", "et")]
	ResourceName m_rConcealedVestPrefab;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		s_Instance = this;
	}

	override void OnDelete(IEntity owner)
	{
		if (s_Instance == this)
			s_Instance = null;
		super.OnDelete(owner);
	}

	static HOB_SpawnCatalogComponent Get()
	{
		return s_Instance;
	}
}
