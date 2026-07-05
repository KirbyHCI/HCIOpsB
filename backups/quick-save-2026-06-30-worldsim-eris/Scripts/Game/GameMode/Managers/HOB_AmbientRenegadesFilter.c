//! Strip Ambient Renegades prefab pool entries while keeping Ambient Civilians addon loaded.
class HOB_AmbientRenegadesFilter
{
	static bool IsRenegadePrefab(ResourceName prefab)
	{
		string path = prefab;
		if (path.IsEmpty())
			return false;

		if (path.Contains("Character_FIA_EO"))
			return true;
		if (path.Contains("Character_FIA_AC"))
			return true;
		if (path.Contains("Character_CIV_EO_"))
			return true;
		if (path.Contains("/FIA/Special Units/"))
			return true;

		return false;
	}

	static void StripRenegadePrefabs(inout array<ResourceName> prefabs)
	{
		if (!prefabs)
			return;

		array<ResourceName> kept();
		foreach (ResourceName prefab : prefabs)
		{
			if (!IsRenegadePrefab(prefab))
				kept.Insert(prefab);
		}

		prefabs = kept;
	}
}
