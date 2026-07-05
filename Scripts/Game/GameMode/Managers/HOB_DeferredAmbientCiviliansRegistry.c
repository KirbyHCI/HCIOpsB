//! Holds AC managers until GAME + 30s after first player join. Renegade prefabs stay stripped.
class HOB_DeferredAmbientCiviliansRegistry
{
	protected static bool s_bDefer = true;
	// Default OFF safety: AC stays disabled unless HOB component enables it.
	protected static bool s_bPermanentlyDisabled = true;
	protected static bool s_bRenegadesDisabled = true;
	protected static ref array<Managed> s_aPending = {};

	static bool IsPermanentlyDisabled()
	{
		return s_bPermanentlyDisabled;
	}

	static void DisablePermanently()
	{
		s_bPermanentlyDisabled = true;
		s_bDefer = true;
		s_aPending.Clear();
	}

	static void EnableForSession()
	{
		s_bPermanentlyDisabled = false;
		s_bDefer = true;
	}

	static bool IsDeferring()
	{
		return s_bDefer || s_bPermanentlyDisabled;
	}

	static bool AreRenegadesDisabled()
	{
		return s_bRenegadesDisabled;
	}

	static void Register(ScriptComponent comp)
	{
		if (!comp || !s_bDefer)
			return;

		s_aPending.Insert(comp);
	}

	static void ActivateAll()
	{
		if (!s_bDefer)
			return;

		s_bDefer = false;
		int pending = s_aPending.Count();
		s_aPending.Clear();
		// AC addon integration intentionally detached for stability during HOB playtests.
		Print(string.Format("[HOB] DeferredAmbient: activate requested but AC integration is detached (pending=%1)", pending));
	}
}
