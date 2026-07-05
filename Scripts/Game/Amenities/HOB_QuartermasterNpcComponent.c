[EntityEditorProps(category: "HOB/Amenities", description: "Quartermaster clerk — greeting dialog + unlock keys for hidden requisitions.")]
class HOB_QuartermasterNpcComponentClass : ScriptComponentClass
{
}

class HOB_QuartermasterNpcComponent : ScriptComponent
{
	[Attribute("Quartermaster", UIWidgets.EditBox, "Hint title / clerk name")]
	protected string m_sClerkTitle;

	[Attribute("Sign the chit, contractor. Pick a line item from the wheel — armor, sidearm, long gun, or ammo resupply.", UIWidgets.EditBox, "Opening dialog when player talks to clerk")]
	protected string m_sGreetingDialog;

	[Attribute("Extras (smoke, gas, stun) require unlock key 'extra_grenades'.", UIWidgets.EditBox, "Footer shown after greeting")]
	protected string m_sDialogFooter;

	[Attribute("0", UIWidgets.CheckBox, "Dev: show hidden grenade requisitions without unlock")]
	protected bool m_bDevUnlockExtras;

	[Attribute("14", UIWidgets.EditBox, "Hint duration (seconds)")]
	protected float m_fHintDurationS;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		if (m_bDevUnlockExtras)
			HOB_QuartermasterUnlockRegistry.Unlock("extra_grenades");
	}

	bool IsRequisitionUnlocked(string unlockKey)
	{
		if (unlockKey.IsEmpty())
			return true;

		if (m_bDevUnlockExtras && unlockKey == "extra_grenades")
			return true;

		return HOB_QuartermasterUnlockRegistry.IsUnlocked(unlockKey);
	}

	void ShowDialogForPlayer(int playerId)
	{
		if (playerId < 0)
			return;

		string body = BuildDialogBody();
		Rpc(RpcDo_ShowQuartermasterHint, playerId, m_sClerkTitle, body, m_fHintDurationS);
	}

	void ShowLineForPlayer(int playerId, string line)
	{
		if (playerId < 0 || line.IsEmpty())
			return;

		Rpc(RpcDo_ShowQuartermasterHint, playerId, m_sClerkTitle, line, 6.0);
	}

	protected string BuildDialogBody()
	{
		string body = m_sGreetingDialog;
		if (m_sDialogFooter != string.Empty)
			body = body + "\n\n" + m_sDialogFooter;
		return body;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowQuartermasterHint(int playerId, string title, string body, float durationS)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		if (body.IsEmpty())
			return;

		SCR_HintManagerComponent.ShowCustomHint(body, title, durationS);
	}

	static HOB_QuartermasterNpcComponent FindOn(IEntity entity)
	{
		if (!entity)
			return null;
		return HOB_QuartermasterNpcComponent.Cast(entity.FindComponent(HOB_QuartermasterNpcComponent));
	}
}
