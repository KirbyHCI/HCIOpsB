//! Forces HFB_PMC spawns for playtests in HCIOpsB.
modded class SCR_AutoSpawnLogic
{
	override void OnInit(SCR_RespawnSystemComponent owner)
	{
		// Keep Game Master sessions in vanilla behavior so Workbench playtests
		// are not forced into faction auto-spawn.
		if (SCR_GameModeEditor.Cast(GetGame().GetGameMode()))
		{
			m_sForcedFaction = "";
			super.OnInit(owner);
			return;
		}

		if (m_sForcedFaction.IsEmpty())
			m_sForcedFaction = "HFB_PMC";

		super.OnInit(owner);
	}
}
