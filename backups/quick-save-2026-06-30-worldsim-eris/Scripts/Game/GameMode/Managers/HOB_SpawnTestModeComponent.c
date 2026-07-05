[EntityEditorProps(category: "HOB/Managers", description: "Spawn-test mission: skip deferred WorldSim/runtime services.")]
class HOB_SpawnTestModeComponentClass : SCR_BaseGameModeComponentClass
{
}

//! Marks lightweight spawn-test sessions (GameMode_Plain, no GM / no HOB_RuntimeGameModeServices).
class HOB_SpawnTestModeComponent : SCR_BaseGameModeComponent
{
	protected static bool s_bActive;

	static bool IsSpawnTestActive()
	{
		return s_bActive;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		s_bActive = true;
		Print("[HOB] SpawnTest: plain spawn mission (no GM, no deferred runtime services)");
	}

	override void OnDelete(IEntity owner)
	{
		s_bActive = false;
		super.OnDelete(owner);
	}
}
