//! PMC base wired-radio radius — anchored to faction spawn.
class HOB_PmcSafeZoneHelper
{
	protected static float s_fRadiusM = 120;

	static bool IsInPmcSafeZone(vector position)
	{
		vector center = HOB_PmcBaseAnchor.ResolveSpawnPosition();
		return vector.Distance(position, center) <= s_fRadiusM;
	}
}
