//! Future clearance gating — v1 allows contractors (and everyone) full access.
class HOB_ClearanceGateHelper
{
	static bool CanAccess(HOB_CharacterRecord character, int requiredClearance)
	{
		// No gating yet — all contractors and employees have full access.
		return true;
	}

	static bool CanAccessQuartermasterEntry(HOB_CharacterRecord character, int minClearance)
	{
		return true;
	}

	static int GetEffectiveClearance(HOB_CharacterRecord character)
	{
		if (!character)
			return HOB_SecurityClearance.UNCLASSIFIED;

		return character.m_iClearanceLevel;
	}
}
