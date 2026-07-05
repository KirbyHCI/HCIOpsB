//! Maps delivery site theme to receiver NPC prefabs (EMS at hospital, police at HQ, etc.).
class HOB_CargoReceiverThemeHelper
{
	static ResourceName ResolveWorkerPrefab(HOB_CargoDeliveryDestination destination)
	{
		if (!destination)
			return DefaultWorker();

		string kind = destination.m_sThemeKind;
		kind.ToLower();
		string org = destination.m_sOrg;
		org.ToLower();
		string siteId = destination.m_sSiteId;
		siteId.ToLower();

		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();

		if (kind == "hospital" || siteId.Contains("hospital"))
			return Pick(cat.m_rEmsResponderPrefab, "{9A7C4D1F00000142}Prefabs/Characters/Civ/HFB_Civ_EMT.et");

		if (kind == "police_hq" || siteId.Contains("police"))
			return Pick(cat.m_rLePoliceResponderPrefab, "{9A7C4D1F00000100}Prefabs/Characters/Law/HFB_LE_Police_870.et");

		if (kind == "gendarmerie_post" || siteId.Contains("gendarmerie"))
			return Pick(cat.m_rLeGendarmerieResponderPrefab, "{9A7C4D1F00000102}Prefabs/Characters/Law/HFB_LE_Gendarme_870.et");

		if (kind == "gign_base" || siteId.Contains("gign"))
			return Pick(cat.m_rLeGignResponderPrefab, "{9A7C4D1F00000103}Prefabs/Characters/Law/HFB_LE_GIGN_M4.et");

		if (kind == "military_base" || org == "milcom" || siteId.Contains("milcom"))
			return Pick(cat.m_rArmyResponderPrefab, "{9A7C4D1F00000110}Prefabs/Characters/Army/HFB_Army_Rifleman_AKM.et");

		if (kind == "pmc_base" || siteId.Contains("pmc"))
			return Pick(cat.m_rPmcResponderPrefab, "{9A7C4D1F00000180}Prefabs/Characters/PMC/HFB_PMC_Basic_Sidearm.et");

		if (kind == "dock" || kind == "quarry" || kind == "company_hq" || org == "company")
			return Pick(cat.m_rBusinessCivilianPrefab, "{9A7C4D1F00000141}Prefabs/Characters/Civ/HFB_Civ_Local_Business.et");

		if (kind == "government_hq" || org == "civgov")
			return Pick(cat.m_rLeCommanderPrefab, "{9A7C4D1F00000161}Prefabs/Characters/Law/HFB_LE_Commander_Field.et");

		if (kind == "media" || org == "press")
			return Pick(cat.m_rBusinessCivilianPrefab, "{9A7C4D1F00000141}Prefabs/Characters/Civ/HFB_Civ_Local_Business.et");

		return DefaultWorker();
	}

	protected static ResourceName DefaultWorker()
	{
		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		return Pick(cat.m_rBusinessCivilianPrefab, "{9A7C4D1F00000141}Prefabs/Characters/Civ/HFB_Civ_Local_Business.et");
	}

	protected static ResourceName Pick(ResourceName candidate, ResourceName fallback)
	{
		if (candidate != ResourceName.Empty)
			return candidate;
		return fallback;
	}
}
