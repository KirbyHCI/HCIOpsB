//! Server-side unlock keys for hidden quartermaster lines (grenades, etc.).
class HOB_QuartermasterUnlockRegistry
{
	protected static ref set<string> s_UnlockedKeys;

	static void Unlock(string key)
	{
		if (key.IsEmpty())
			return;

		EnsureSet();
		s_UnlockedKeys.Insert(key);
		Print(string.Format("[HOB] Quartermaster: unlocked requisition key '%1'", key));
	}

	static bool IsUnlocked(string key)
	{
		if (key.IsEmpty())
			return true;

		EnsureSet();
		return s_UnlockedKeys.Contains(key);
	}

	static void ClearAll()
	{
		if (s_UnlockedKeys)
			s_UnlockedKeys.Clear();
	}

	protected static void EnsureSet()
	{
		if (!s_UnlockedKeys)
			s_UnlockedKeys = new set<string>;
	}
}
