//! Resolves worldsim org/role/response semantics to concrete HFB prefabs.
class HOB_FactionRegistry
{
	static ResourceName ResolveActorPrefab(HOB_PresenceActor actor)
	{
		if (!actor)
			return ResourceName.Empty;

		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		string org = Lower(actor.m_sOrg);
		string role = Lower(actor.m_sRole);
		string cover = Lower(actor.m_sCoverState);

		if (org == "rebel")
			return Pick(cat.m_rRebelActorPrefab, "{9A7C4D1F00000120}Prefabs/Characters/FIA/HFB_FIA_Fighter_Random.et");

		if (org == "syndicate")
		{
			if (role == "boss" || role == "capo")
				return Pick(cat.m_rSyndicateBossPrefab, "{9A7C4D1F00000130}Prefabs/Characters/Syndicate/HFB_Syn_Boss_Suit_Thompson.et");
			if (cover == "civilian")
				return Pick(cat.m_rSyndicateCovertPrefab, "{9A7C4D1F00000135}Prefabs/Characters/Syndicate/HFB_Syn_Associate_Unarmed.et");
			return Pick(cat.m_rSyndicateOvertPrefab, "{9A7C4D1F00000132}Prefabs/Characters/Syndicate/HFB_Syn_Enforcer_Street_PPSH.et");
		}

		if (org == "civgov")
			return Pick(cat.m_rLeCommanderPrefab, "{9A7C4D1F00000161}Prefabs/Characters/Law/HFB_LE_Commander_Field.et");

		if (org == "milcom")
			return Pick(cat.m_rArmyResponderPrefab, "{9A7C4D1F00000110}Prefabs/Characters/Army/HFB_Army_Rifleman_AKM.et");

		if (org == "company")
			return Pick(cat.m_rBusinessCivilianPrefab, "{9A7C4D1F00000141}Prefabs/Characters/Civ/HFB_Civ_Local_Business.et");

		if (org == "press")
			return Pick(cat.m_rBusinessCivilianPrefab, "{9A7C4D1F00000141}Prefabs/Characters/Civ/HFB_Civ_Local_Business.et");

		if (org == "civpop")
			return Pick(cat.m_rCivilianPrefab, "{9A7C4D1F00000140}Prefabs/Characters/Civ/HFB_Civ_Local_Random.et");

		if (org == "pmc")
		{
			if (role == "close_protection" || role == "cpo")
				return Pick(cat.m_rCpoPrefab, "{9A7C4D1F00000187}Prefabs/Characters/PMC/HFB_PMC_Close_Protection_Officer.et");
			return Pick(cat.m_rPmcResponderPrefab, "{9A7C4D1F00000181}Prefabs/Characters/PMC/HFB_PMC_Rifleman_M4.et");
		}

		return Pick(cat.m_rCivilianPrefab, "{9A7C4D1F00000140}Prefabs/Characters/Civ/HFB_Civ_Local_Random.et");
	}

	static ResourceName ResolveSitePrefab(HOB_PresenceSite site)
	{
		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		return Pick(cat.m_rSiteMarkerPrefab, "{8F3C91D400000138}Prefabs/Systems/HOB_SiteMarker.et");
	}

	static ResourceName ResolveSecurityGuardPrefab(string provider)
	{
		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		string p = Lower(provider);
		if (p == "pmc")
			return Pick(cat.m_rPmcResponderPrefab, "{9A7C4D1F00000181}Prefabs/Characters/PMC/HFB_PMC_Rifleman_M4.et");
		if (p == "army")
			return Pick(cat.m_rArmyResponderPrefab, "{9A7C4D1F00000110}Prefabs/Characters/Army/HFB_Army_Rifleman_AKM.et");
		return Pick(cat.m_rLePoliceResponderPrefab, "{9A7C4D1F00000100}Prefabs/Characters/Law/HFB_LE_Police_870.et");
	}

	static bool ResolveResponder(string kind, string vehicleHint, int threatTier, out ResourceName vehiclePrefab, out ResourceName unitPrefab)
	{
		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		string k = Lower(kind);
		string hint = Lower(vehicleHint);
		vehiclePrefab = ResourceName.Empty;
		unitPrefab = ResourceName.Empty;

		if (k.Contains("police"))
		{
			vehiclePrefab = Pick(cat.m_rPoliceVehiclePrefab, "{9A7C4D1F00000200}Prefabs/Vehicles/Law/HFB_LE_UAZ_Police_White.et");
			unitPrefab = Pick(cat.m_rLePoliceResponderPrefab, "{9A7C4D1F00000100}Prefabs/Characters/Law/HFB_LE_Police_870.et");
			return true;
		}
		if (k.Contains("gendar"))
		{
			vehiclePrefab = Pick(cat.m_rGendarmerieVehiclePrefab, "{9A7C4D1F00000201}Prefabs/Vehicles/Law/HFB_LE_UAZ_Gendarmerie_Blue.et");
			unitPrefab = Pick(cat.m_rLeGendarmerieResponderPrefab, "{9A7C4D1F00000102}Prefabs/Characters/Law/HFB_LE_Gendarme_870.et");
			return true;
		}
		if (k.Contains("gign"))
		{
			if (threatTier >= 4)
				vehiclePrefab = Pick(cat.m_rGignHeavyVehiclePrefab, "{9A7C4D1F00000204}Prefabs/Vehicles/Law/HFB_LE_BRDM_GIGN.et");
			else
				vehiclePrefab = Pick(cat.m_rGignArmoredVehiclePrefab, "{9A7C4D1F00000207}Prefabs/Vehicles/Law/HFB_LE_Gatoma_GIGN_Armored.et");
			unitPrefab = Pick(cat.m_rLeGignResponderPrefab, "{9A7C4D1F00000103}Prefabs/Characters/Law/HFB_LE_GIGN_M4.et");
			return true;
		}
		if (k.Contains("ems"))
		{
			vehiclePrefab = Pick(cat.m_rEmsVehiclePrefab, "{9A7C4D1F00000210}Prefabs/Vehicles/Civ/HFB_CIV_Ambulance_UAZ.et");
			unitPrefab = Pick(cat.m_rEmsResponderPrefab, "{9A7C4D1F00000142}Prefabs/Characters/Civ/HFB_Civ_EMT.et");
			return true;
		}
		if (k.Contains("army"))
		{
			vehiclePrefab = Pick(cat.m_rGignHeavyVehiclePrefab, "{9A7C4D1F00000204}Prefabs/Vehicles/Law/HFB_LE_BRDM_GIGN.et");
			unitPrefab = Pick(cat.m_rArmyResponderPrefab, "{9A7C4D1F00000110}Prefabs/Characters/Army/HFB_Army_Rifleman_AKM.et");
			return true;
		}
		if (k.Contains("pmc"))
		{
			unitPrefab = Pick(cat.m_rPmcResponderPrefab, "{9A7C4D1F00000181}Prefabs/Characters/PMC/HFB_PMC_Rifleman_M4.et");
			if (hint.Contains("m923"))
			{
				if (threatTier >= 3)
					vehiclePrefab = Pick(cat.m_rPmcM923UparmoredPrefab, "{9A7C4D1F00000229}Prefabs/Vehicles/PMC/HFB_PMC_M923_Transport_Uparmored.et");
				else
					vehiclePrefab = Pick(cat.m_rPmcM923BlackPrefab, "{9A7C4D1F00000228}Prefabs/Vehicles/PMC/HFB_PMC_M923_Transport_Black.et");
			}
			else if (hint.Contains("s105"))
			{
				if (threatTier >= 3)
					vehiclePrefab = Pick(cat.m_rPmcS105UparmoredPrefab, "{9A7C4D1F0000022B}Prefabs/Vehicles/PMC/HFB_PMC_S105_Uparmored.et");
				else
					vehiclePrefab = Pick(cat.m_rPmcS105BlackPrefab, "{9A7C4D1F0000022A}Prefabs/Vehicles/PMC/HFB_PMC_S105_Black.et");
			}
			else
			{
				if (threatTier >= 3)
					vehiclePrefab = Pick(cat.m_rPmcGatomaUparmoredPrefab, "{9A7C4D1F00000227}Prefabs/Vehicles/PMC/HFB_PMC_Gatoma_Sport_Uparmored.et");
				else
					vehiclePrefab = Pick(cat.m_rPmcGatomaBlackPrefab, "{9A7C4D1F00000226}Prefabs/Vehicles/PMC/HFB_PMC_Gatoma_Sport_Black.et");
			}
			return true;
		}

		return false;
	}

	static bool ResolveVipTransport(string transportKey, string org, int threatTier, out ResourceName vehiclePrefab, out ResourceName escortPrefab)
	{
		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		string t = Lower(transportKey);
		string orgLower = Lower(org);
		vehiclePrefab = ResourceName.Empty;
		escortPrefab = ResourceName.Empty;

		if (orgLower == "syndicate")
		{
			escortPrefab = Pick(cat.m_rSyndicateOvertPrefab, "{9A7C4D1F00000132}Prefabs/Characters/Syndicate/HFB_Syn_Enforcer_Street_PPSH.et");
			if (t.Contains("uparmored") || threatTier >= 3)
				vehiclePrefab = Pick(cat.m_rSyndicateS105UparmoredPrefab, "{9A7C4D1F0000022D}Prefabs/Vehicles/Syndicate/HFB_Syn_S105_Uparmored.et");
			else
				vehiclePrefab = Pick(cat.m_rSyndicateS105BlackPrefab, "{9A7C4D1F0000022C}Prefabs/Vehicles/Syndicate/HFB_Syn_S105_Black.et");
			return true;
		}

		escortPrefab = Pick(cat.m_rCpoPrefab, "{9A7C4D1F00000187}Prefabs/Characters/PMC/HFB_PMC_Close_Protection_Officer.et");
		if (t.Contains("uparmored") || threatTier >= 3)
			vehiclePrefab = Pick(cat.m_rPmcS105UparmoredPrefab, "{9A7C4D1F0000022B}Prefabs/Vehicles/PMC/HFB_PMC_S105_Uparmored.et");
		else
			vehiclePrefab = Pick(cat.m_rPmcS105BlackPrefab, "{9A7C4D1F0000022A}Prefabs/Vehicles/PMC/HFB_PMC_S105_Black.et");
		return true;
	}

	static ResourceName ResolveConcealedVestPrefab()
	{
		HOB_SpawnCatalogComponent cat = HOB_SpawnCatalogComponent.Get();
		return Pick(cat.m_rConcealedVestPrefab, "{9A7C4D1F00002010}Prefabs/Vests/HFB_Vest_Concealed_Soft.et");
	}

	protected static ResourceName Pick(ResourceName candidate, ResourceName fallback)
	{
		if (candidate != ResourceName.Empty)
			return candidate;
		return fallback;
	}

	protected static string Lower(string value)
	{
		string lower = value;
		lower.ToLower();
		return lower;
	}
}

