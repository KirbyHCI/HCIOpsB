//! Forces HFB_PMC spawns for playtests in HCIOpsB; spawn-test mission uses vanilla CIV.
modded class SCR_AutoSpawnLogic
{
	protected bool IsSpawnTestSession()
	{
		SCR_BaseGameMode gm = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gm)
			return false;

		return HOB_SpawnTestModeComponent.Cast(gm.FindComponent(HOB_SpawnTestModeComponent)) != null;
	}

	override void OnInit(SCR_RespawnSystemComponent owner)
	{
		// Editor / Game Master sessions use vanilla deploy menu — no forced faction.
		if (SCR_GameModeEditor.Cast(GetGame().GetGameMode()))
		{
			m_sForcedFaction = "";
			super.OnInit(owner);
			return;
		}

		if (IsSpawnTestSession())
		{
			m_sForcedFaction = "CIV";
			Print("[HOB] SpawnTest: forcing faction CIV for auto-spawn");
			super.OnInit(owner);
			return;
		}

		if (m_sForcedFaction.IsEmpty())
			m_sForcedFaction = "HFB_PMC";

		super.OnInit(owner);
	}
}
