//! Resolves PMC facility coords from the layer SCR_SpawnPoint (move spawn in Workbench -> crates/fleet follow).
class HOB_PmcBaseAnchor
{
	protected static const string DEFAULT_FACTION = "HFB_PMC";
	protected static const vector FALLBACK = "1870.99 2 2848.34";

	static vector ResolveSpawnPosition(string factionKey = DEFAULT_FACTION)
	{
		SCR_SpawnPoint point = SCR_SpawnPoint.GetRandomSpawnPointForFaction(factionKey);
		vector pos = FALLBACK;
		if (point)
			pos = point.GetOrigin();
		else
			Print("[HOB] PmcBaseAnchor: missing HFB_PMC spawn point, using fallback position.", LogLevel.WARNING);

		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + 0.05;
		return pos;
	}

	static vector ResolveCrateCenter(string factionKey = DEFAULT_FACTION)
	{
		return ResolveSpawnPosition(factionKey);
	}

	static vector ResolveFleetCenter(string factionKey = DEFAULT_FACTION, vector fleetOffsetFromSpawn = "8 0 -8")
	{
		return ResolveSpawnPosition(factionKey) + fleetOffsetFromSpawn;
	}
}
