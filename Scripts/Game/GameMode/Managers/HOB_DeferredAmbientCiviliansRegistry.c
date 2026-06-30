//! Holds AC managers until GAME + 30s after first player join. Renegade prefabs stay stripped.
class HOB_DeferredAmbientCiviliansRegistry
{
	protected static bool s_bDefer = true;
	protected static bool s_bRenegadesDisabled = true;
	protected static ref array<Managed> s_aPending = {};

	static bool IsDeferring()
	{
		return s_bDefer;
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

		int civMgrCount;
		int vehMgrCount;
		foreach (Managed entry : s_aPending)
		{
			AC_CivilianManager civMgr = AC_CivilianManager.Cast(entry);
			if (civMgr)
			{
				civMgr.HOB_RunDeferredInit();
				civMgrCount++;
				continue;
			}

			AC_VehicleManager vehMgr = AC_VehicleManager.Cast(entry);
			if (vehMgr)
			{
				vehMgr.HOB_RunDeferredInit();
				vehMgrCount++;
			}
		}

		s_aPending.Clear();
		Print(string.Format("[HOB] DeferredAmbient: enabled %1 civilian + %2 vehicle AC managers (renegades stripped)", civMgrCount, vehMgrCount));
	}
}
