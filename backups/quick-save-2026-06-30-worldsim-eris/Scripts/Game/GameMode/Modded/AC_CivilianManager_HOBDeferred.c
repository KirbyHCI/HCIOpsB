modded class AC_CivilianManager
{
	protected bool m_bHobDeferredInit;

	protected void HOB_StripRenegadePools()
	{
		if (!HOB_DeferredAmbientCiviliansRegistry.AreRenegadesDisabled())
			return;

		HOB_AmbientRenegadesFilter.StripRenegadePrefabs(m_aCivilianPrefabs);
	}

	void HOB_RunDeferredInit()
	{
		if (m_bHobDeferredInit)
			return;

		m_bHobDeferredInit = true;
		HOB_StripRenegadePools();
		super.OnPostInit(GetOwner());
	}

	override void OnPostInit(IEntity owner)
	{
		if (HOB_DeferredAmbientCiviliansRegistry.IsDeferring())
		{
			HOB_DeferredAmbientCiviliansRegistry.Register(this);
			return;
		}

		m_bHobDeferredInit = true;
		HOB_StripRenegadePools();
		super.OnPostInit(owner);
	}
}
