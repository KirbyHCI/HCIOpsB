//! Manual ops actions to report worldsim outcomes and intel.
class HOB_ReportDestroySiteAction : ScriptedUserAction
{
	[Attribute("", UIWidgets.EditBox, "Worldsim site id")]
	string m_sSiteId;

	override bool GetActionNameScript(out string outName)
	{
		outName = "WorldSim: report destroyed site";
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return Replication.IsServer() && user && m_sSiteId != "";
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (!sim || !pUserEntity)
			return;
		vector p = pUserEntity.GetOrigin();
		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		sim.ReportEvent("DESTROY_SITE", string.Format("player-%1", playerId), p[0], p[2], true, -1, m_sSiteId, "");
	}
}

class HOB_ReportDisruptActivityAction : ScriptedUserAction
{
	[Attribute("", UIWidgets.EditBox, "Worldsim activity id")]
	string m_sActivityId;

	override bool GetActionNameScript(out string outName)
	{
		outName = "WorldSim: report disrupted activity";
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return Replication.IsServer() && user && m_sActivityId != "";
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (!sim || !pUserEntity)
			return;
		vector p = pUserEntity.GetOrigin();
		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		sim.ReportEvent("DISRUPT_ACTIVITY", string.Format("player-%1", playerId), p[0], p[2], true, -1, "", m_sActivityId);
	}
}

class HOB_ObserveActivityAction : ScriptedUserAction
{
	[Attribute("", UIWidgets.EditBox, "Optional activity id")]
	string m_sActivityId;

	[Attribute("", UIWidgets.EditBox, "Note text")]
	string m_sNote;

	override bool GetActionNameScript(out string outName)
	{
		outName = "WorldSim: observe and log intel";
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return Replication.IsServer() && user;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (!sim || !pUserEntity)
			return;
		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		sim.ReportObserve(string.Format("player-%1", playerId), m_sNote, -1, m_sActivityId);
	}
}

class HOB_SeizePhoneAction : ScriptedUserAction
{
	[Attribute("-1", UIWidgets.EditBox, "Actor UID to seize phone from")]
	int m_iActorUid;

	override bool GetActionNameScript(out string outName)
	{
		outName = "WorldSim: seize phone";
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return Replication.IsServer() && user && m_iActorUid >= 0;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		HOB_WorldSimClient sim = HOB_WorldSimClient.Get();
		if (!sim || !pUserEntity)
			return;
		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		sim.ReportSeizedPhone(string.Format("player-%1", playerId), m_iActorUid);
	}
}
