[EntityEditorProps(category: "HOB/Managers", description: "ERIS tactical asset radio — belt + HCI vehicle FM (slot 9, no CarRadio4All).")]
class HOB_ErisAssetRadioComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_ErisAssetRadioComponent : SCR_BaseGameModeComponent
{
	[Attribute("30000", UIWidgets.EditBox, "Poll $profile:HO_Broadcast/eris_asset_inbox.json interval ms")]
	int m_iInboxPollMs;

	[Attribute("9", UIWidgets.EditBox, "Manifest clip slot for ERIS voice (HO_Bulletin_09.wav)")]
	int m_iErisClipSlot;

	[Attribute("28", UIWidgets.EditBox, "ERIS bulletin duration seconds fallback")]
	int m_iErisDurationSec;

	protected static HOB_ErisAssetRadioComponent s_Instance;
	protected bool m_bTickScheduled;

	static HOB_ErisAssetRadioComponent GetInstance()
	{
		return s_Instance;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		s_Instance = this;

		if (SCR_Global.IsEditMode())
			return;

		if (Replication.IsServer())
			GetGame().GetCallqueue().CallLater(BootstrapDeferred, 250, false);
	}

	protected void BootstrapDeferred()
	{
		if (!Replication.IsServer())
			return;

		HOB_ErisAssetRadioManager.BootstrapServer();
		ScheduleTick();
	}

	protected void ScheduleTick()
	{
		if (m_bTickScheduled)
			return;

		m_bTickScheduled = true;
		GetGame().GetCallqueue().CallLater(TickInbox, Math.Max(m_iInboxPollMs, 5000), true);
	}

	protected void TickInbox()
	{
		if (!Replication.IsServer())
			return;

		HOB_ErisAssetRadioManager mgr = HOB_ErisAssetRadioManager.GetInstance();
		if (mgr)
			mgr.TickInbox(m_iInboxPollMs);
	}

	override void OnDelete(IEntity owner)
	{
		if (Replication.IsServer())
			HOB_ErisAssetRadioManager.ShutdownServer();

		GetGame().GetCallqueue().Remove(TickInbox);

		if (s_Instance == this)
			s_Instance = null;

		super.OnDelete(owner);
	}

	void RpcDeliverEris(int playerId, string messageId, string text, int clipSlot, int durationSec, float signalQuality)
	{
		Rpc(RpcDo_DeliverEris, playerId, messageId, text, clipSlot, durationSec, signalQuality);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_DeliverEris(
		int playerId,
		string messageId,
		string text,
		int clipSlot,
		int durationSec,
		float signalQuality)
	{
		int localId = SCR_PlayerController.GetLocalPlayerId();
		if (localId != playerId)
			return;

		if (text != "")
		{
			Print(string.Format("[ERIS] %1", text));

			string hint = text;
			if (hint.Length() > 420)
				hint = hint.Substring(0, 420) + "...";

			SCR_HintManagerComponent.ShowCustomHint("ERIS: " + hint, "ERIS Tactical", 12);
		}

		HOB_SonarBulletinClient.PlayForLocal(clipSlot, durationSec, signalQuality);
	}
}
