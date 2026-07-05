[ComponentEditorProps(category: "HOB/Debug", description: "Canary — logs when prefab mesh + script chain is healthy.")]
class HOB_PrefabCanaryComponentClass : ScriptComponentClass
{
}

//! Place on canary prefabs to verify visible prop + script compile. Log line: [HOB] PrefabCanary OK
class HOB_PrefabCanaryComponent : ScriptComponent
{
	[Attribute("crate", UIWidgets.EditBox, "Label for log line")]
	protected string m_sLabel;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode())
			return;

		string label = m_sLabel;
		if (label.IsEmpty())
			label = "unknown";

		Print(string.Format("[HOB] PrefabCanary OK (%1)", label), LogLevel.NORMAL);
	}

	void ShowActionOkForPlayer(int playerId)
	{
		if (playerId < 0)
			return;

		Rpc(RpcDo_ShowActionOk, playerId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowActionOk(int playerId)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		SCR_HintManagerComponent.ShowCustomHint("Prefab canary action fired — ActionsManager prefab is valid.", "HOB Canary", 5.0);
	}
}
