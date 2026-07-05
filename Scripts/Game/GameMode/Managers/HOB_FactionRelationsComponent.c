[EntityEditorProps(category: "HOB/Managers", description: "Applies HFB faction relationships for worldsim spawned actors.")]
class HOB_FactionRelationsComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_FactionRelationsComponent : SCR_BaseGameModeComponent
{
	[Attribute("HFB_PMC", UIWidgets.EditBox, "PMC faction key")]
	string m_sPmcFaction;

	[Attribute("HFB_LE", UIWidgets.EditBox, "Law enforcement faction key")]
	string m_sLeFaction;

	[Attribute("HFB_ARMY", UIWidgets.EditBox, "Army faction key")]
	string m_sArmyFaction;

	[Attribute("HFB_CIV", UIWidgets.EditBox, "Civilian faction key")]
	string m_sCivFaction;

	[Attribute("HFB_FIA", UIWidgets.EditBox, "Rebel faction key")]
	string m_sRebelFaction;

	[Attribute("HFB_SYNDICATE", UIWidgets.EditBox, "Syndicate faction key")]
	string m_sSyndicateFaction;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;
		GetGame().GetCallqueue().Call(ApplyRelations);
	}

	protected void ApplyRelations()
	{
		SCR_FactionManager fm = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!fm)
		{
			Print("[HOB] FactionRelations: faction manager missing", LogLevel.WARNING);
			return;
		}

		SCR_Faction pmc = SCR_Faction.Cast(fm.GetFactionByKey(m_sPmcFaction));
		SCR_Faction le = SCR_Faction.Cast(fm.GetFactionByKey(m_sLeFaction));
		SCR_Faction army = SCR_Faction.Cast(fm.GetFactionByKey(m_sArmyFaction));
		SCR_Faction civ = SCR_Faction.Cast(fm.GetFactionByKey(m_sCivFaction));
		SCR_Faction rebel = SCR_Faction.Cast(fm.GetFactionByKey(m_sRebelFaction));
		SCR_Faction synd = SCR_Faction.Cast(fm.GetFactionByKey(m_sSyndicateFaction));

		SetFriendly(fm, pmc, le);
		SetFriendly(fm, pmc, army);
		SetFriendly(fm, pmc, civ);
		SetFriendly(fm, le, army);
		SetFriendly(fm, le, civ);
		SetFriendly(fm, army, civ);

		SetHostile(fm, pmc, rebel);
		SetHostile(fm, pmc, synd);
		SetHostile(fm, le, rebel);
		SetHostile(fm, le, synd);
		SetHostile(fm, army, rebel);
		SetHostile(fm, army, synd);
		SetHostile(fm, civ, rebel);
		SetHostile(fm, civ, synd);

		Print("[HOB] FactionRelations: HFB hostility/friendly matrix applied");
	}

	protected void SetFriendly(SCR_FactionManager fm, SCR_Faction a, SCR_Faction b)
	{
		if (a && b)
			fm.SetFactionsFriendly(a, b);
	}

	protected void SetHostile(SCR_FactionManager fm, SCR_Faction a, SCR_Faction b)
	{
		if (a && b)
			fm.SetFactionsHostile(a, b);
	}
}

