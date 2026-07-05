//! Picks a friendly delivery destination from WorldSim presence or static Worthy defaults.
class HOB_CargoDeliveryResolver
{
	protected static const int MARKER_ICON_DELIVER = 31;
	protected static const int MARKER_COLOR_CYAN = 8;

	protected static ref array<ref HOB_CargoDeliveryDestination> s_aFallbackDestinations;

	//! Long-haul: pure farthest friendly base/outpost, ignoring the kind score bonus.
	static HOB_CargoDeliveryDestination ResolveFarthest(vector fromPos, float minDistanceM = 400.0)
	{
		EnsureFallbacks();

		HOB_CargoDeliveryDestination best;
		float bestDist = -1;

		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (sim)
		{
			HOB_PresenceSnapshot snapshot = sim.GetLastPresenceSnapshot();
			if (snapshot)
			{
				foreach (HOB_PresenceSite site : snapshot.m_aSites)
				{
					if (!IsFriendlyDeliverySite(site))
						continue;

					vector sitePos = SurfacePos(site.GetPos());
					float dist = vector.Distance(fromPos, sitePos);
					if (dist < minDistanceM)
						continue;

					if (dist > bestDist)
					{
						bestDist = dist;
						best = new HOB_CargoDeliveryDestination(
							site.m_sId,
							BuildSiteLabel(site),
							sitePos,
							true,
							site.m_sKind,
							site.m_sOrg);
					}
				}
			}
		}

		foreach (HOB_CargoDeliveryDestination dest : s_aFallbackDestinations)
		{
			float dist = vector.Distance(fromPos, dest.m_vPos);
			if (dist < minDistanceM)
				continue;

			if (dist > bestDist)
			{
				bestDist = dist;
				best = dest;
			}
		}

		if (best)
			return best;

		return s_aFallbackDestinations.GetRandomElement();
	}

	static HOB_CargoDeliveryDestination Resolve(vector fromPos, float minDistanceM = 400.0)
	{
		EnsureFallbacks();

		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (sim)
		{
			HOB_PresenceSnapshot snapshot = sim.GetLastPresenceSnapshot();
			if (snapshot)
			{
				HOB_CargoDeliveryDestination best;
				float bestScore = -1;
				foreach (HOB_PresenceSite site : snapshot.m_aSites)
				{
					if (!IsFriendlyDeliverySite(site))
						continue;

					vector sitePos = SurfacePos(site.GetPos());
					float dist = vector.Distance(fromPos, sitePos);
					if (dist < minDistanceM)
						continue;

					float score = ScoreSite(site, dist);
					if (score > bestScore)
					{
						bestScore = score;
						best = new HOB_CargoDeliveryDestination(
							site.m_sId,
							BuildSiteLabel(site),
							sitePos,
							true,
							site.m_sKind,
							site.m_sOrg);
					}
				}

				if (best)
					return best;
			}
		}

		HOB_CargoDeliveryDestination fallbackBest;
		float fallbackBestDist = -1;
		foreach (HOB_CargoDeliveryDestination dest : s_aFallbackDestinations)
		{
			float dist = vector.Distance(fromPos, dest.m_vPos);
			if (dist < minDistanceM)
				continue;

			if (dist > fallbackBestDist)
			{
				fallbackBestDist = dist;
				fallbackBest = dest;
			}
		}

		if (fallbackBest)
			return fallbackBest;

		return s_aFallbackDestinations.GetRandomElement();
	}

	protected static bool IsFriendlyDeliverySite(HOB_PresenceSite site)
	{
		if (!site || site.m_sId.IsEmpty())
			return false;

		string org = site.m_sOrg;
		org.ToLower();
		if (org == "rebel" || org == "syndicate")
			return false;

		string kind = site.m_sKind;
		kind.ToLower();

		if (kind == "camp" || kind == "outpost" || kind == "safehouse"
			|| kind == "shell_office" || kind == "club_house")
			return false;

		if (kind == "hospital" || kind == "police_hq" || kind == "gendarmerie_post"
			|| kind == "government_hq" || kind == "military_base" || kind == "gign_base"
			|| kind == "company_hq" || kind == "pmc_base" || kind == "dock" || kind == "quarry"
			|| kind == "vip_house" || kind == "media")
			return true;

		if (site.m_Security && site.m_Security.m_iSlots > 0)
		{
			string provider = site.m_Security.m_sProvider;
			provider.ToLower();
			if (provider == "pmc" || provider == "le" || provider == "army" || provider == "gendarmerie")
				return true;
		}

		return org == "civgov" || org == "milcom" || org == "company" || org == "press";
	}

	protected static float ScoreSite(HOB_PresenceSite site, float distanceM)
	{
		float score = distanceM;

		string kind = site.m_sKind;
		kind.ToLower();
		if (kind == "hospital")
			score += 800;
		else if (kind == "police_hq" || kind == "government_hq")
			score += 600;
		else if (kind == "company_hq" || kind == "pmc_base")
			score += 500;
		else if (kind == "dock" || kind == "quarry")
			score += 400;
		else if (kind == "gendarmerie_post" || kind == "military_base")
			score += 350;

		if (site.m_Security && site.m_Security.m_iSlots > 0)
			score += 120;

		return score;
	}

	protected static string BuildSiteLabel(HOB_PresenceSite site)
	{
		string prettyId = HumanizeToken(site.m_sId);
		string kind = site.m_sKind;
		kind.ToLower();

		if (kind == "hospital")
			return string.Format("Deliver to %1 (Hospital)", prettyId);
		if (kind == "police_hq")
			return string.Format("Deliver to %1 (Police HQ)", prettyId);
		if (kind == "government_hq")
			return string.Format("Deliver to %1 (Government)", prettyId);
		if (kind == "military_base")
			return string.Format("Deliver to %1 (Military Base)", prettyId);
		if (kind == "company_hq")
			return string.Format("Deliver to %1 (Company HQ)", prettyId);
		if (kind == "pmc_base")
			return string.Format("Deliver to %1 (PMC Base)", prettyId);
		if (kind == "dock")
			return string.Format("Deliver to %1 (Dock)", prettyId);
		if (kind == "quarry")
			return string.Format("Deliver to %1 (Quarry)", prettyId);

		return string.Format("Deliver to %1", prettyId);
	}

	protected static string HumanizeToken(string token)
	{
		if (token.IsEmpty())
			return token;

		string outLabel = token;
		outLabel.Replace("_", " ");
		return outLabel;
	}

	protected static vector SurfacePos(vector pos)
	{
		float y = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		return Vector(pos[0], y + 0.05, pos[2]);
	}

	protected static void EnsureFallbacks()
	{
		if (s_aFallbackDestinations)
			return;

		vector pmcBase = HOB_PmcBaseAnchor.ResolveSpawnPosition();
		vector pmcOpsPad = SurfacePos(pmcBase + Vector(14, 0, 18));

		s_aFallbackDestinations = new array<ref HOB_CargoDeliveryDestination>;
		s_aFallbackDestinations.Insert(new HOB_CargoDeliveryDestination(
			"pmc_base_ops", "Deliver to PMC Base Ops", pmcOpsPad, false, "pmc_base", "company"));
		s_aFallbackDestinations.Insert(new HOB_CargoDeliveryDestination(
			"police_hq_central", "Deliver to Police HQ Central", SurfacePos(Vector(1540, 0, 710)), false, "police_hq", "civgov"));
		s_aFallbackDestinations.Insert(new HOB_CargoDeliveryDestination(
			"hospital_main", "Deliver to Main Hospital", SurfacePos(Vector(1420, 0, 980)), false, "hospital", "civgov"));
		s_aFallbackDestinations.Insert(new HOB_CargoDeliveryDestination(
			"milcom_base_north", "Deliver to Milcom Base North", SurfacePos(Vector(2625, 0, 420)), false, "military_base", "milcom"));
		s_aFallbackDestinations.Insert(new HOB_CargoDeliveryDestination(
			"timber_hq", "Deliver to Timber HQ", SurfacePos(Vector(1680, 0, 2100)), false, "company_hq", "company"));
		s_aFallbackDestinations.Insert(new HOB_CargoDeliveryDestination(
			"assembly_complex", "Deliver to Assembly Complex", SurfacePos(Vector(1500, 0, 620)), false, "government_hq", "civgov"));
	}
}
