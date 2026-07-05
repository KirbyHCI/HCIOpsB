[EntityEditorProps(category: "HOB/Managers", description: "Playtest layer gate — skip deferred RuntimeGameModeServices on join-debug only.")]
class HOB_PlaytestPlayerSpawnComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_PlaytestPlayerSpawnComponent : SCR_BaseGameModeComponent
{
	[Attribute("0", UIWidgets.CheckBox, "Join-debug only: skip HOB_RuntimeGameModeServices spawn")]
	bool m_bSkipRuntimeServices;

	bool ShouldSkipRuntimeServices()
	{
		return m_bSkipRuntimeServices;
	}
}
