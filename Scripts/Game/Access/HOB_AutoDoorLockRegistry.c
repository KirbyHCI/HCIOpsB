//! Breachable Doors registry disabled for dedicated-join bisect.
//! These no-op methods keep WorldSim/key code compiling while the ICR/Breachable Doors stack is off.
class HOB_AutoDoorLockRegistry
{
	static void Configure(int residentialChance, int commercialChance, int publicChance, int defaultChance, int gateChance)
	{
	}

	static void ScanNearPositions(notnull array<vector> centers, float radiusM)
	{
	}

	static void ApplyPresenceSites(notnull array<ref HOB_PresenceSite> sites)
	{
	}

	static bool TryGetSiteLock(string siteId, out string keyId, out float lockId)
	{
		keyId = "";
		lockId = 0;
		return false;
	}

	static bool FindNearestClusterKey(vector pos, out float lockId, out string keyId)
	{
		lockId = 0;
		keyId = "";
		return false;
	}
}
