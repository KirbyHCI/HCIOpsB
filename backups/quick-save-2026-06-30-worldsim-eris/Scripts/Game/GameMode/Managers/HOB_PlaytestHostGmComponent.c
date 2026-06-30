[EntityEditorProps(category: "HOB/Managers", description: "Dedicated playtest — GM stays open; no auto-possess on connect.")]
class HOB_PlaytestHostGmComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_PlaytestHostGmComponent : SCR_BaseGameModeComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Keep Game Master open (do not auto-possess soldier on connect)")]
	bool m_bAllowGameMaster;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		if (m_bAllowGameMaster)
			Print("[HOB] PlaytestHostGm: Game Master allowed — no auto-possess on connect");
	}
}
