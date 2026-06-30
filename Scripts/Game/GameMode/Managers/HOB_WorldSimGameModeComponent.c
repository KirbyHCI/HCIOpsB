[EntityEditorProps(category: "HOB/Managers", description: "HCI Ops WorldSim — enables deferred RuntimeGameModeServices + integration mode.")]
class HOB_WorldSimGameModeComponentClass : SCR_BaseGameModeComponentClass
{
}

//! Place on GameMode with GameMode_Editor_Full. Spawns HOB_RuntimeGameModeServices at GAME (see SCR_BaseGameMode_HOBBootstrap).
class HOB_WorldSimGameModeComponent : SCR_BaseGameModeComponent
{
	[Attribute(defvalue: "1", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_IntegrationMode), desc: "STANDALONE = local/offline; VPS = live WorldSim API")]
	HOB_IntegrationMode m_eIntegrationMode;

	HOB_IntegrationMode GetIntegrationMode()
	{
		return m_eIntegrationMode;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		string modeLabel = "STANDALONE";
		if (m_eIntegrationMode == HOB_IntegrationMode.VPS)
			modeLabel = "VPS";

		if (HOB_DeferredWorldSimRegistry.IsDeferring())
		{
			Print(string.Format("[HOB] WorldSimGameMode: configured ({0}) — activation deferred until join stable", modeLabel));
			return;
		}

		Print(string.Format("[HOB] WorldSimGameMode: active (integration={0})", modeLabel));
		GetGame().GetCallqueue().CallLater(TrySpawnRuntimeServices, 500, false);
	}

	protected void TrySpawnRuntimeServices()
	{
		if (!Replication.IsServer())
			return;

		if (HOB_DeferredWorldSimRegistry.IsDeferring())
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode)
		{
			GetGame().GetCallqueue().CallLater(TrySpawnRuntimeServices, 500, false);
			return;
		}

		HOB_PlaytestPlayerSpawnComponent playtest = HOB_PlaytestPlayerSpawnComponent.Cast(
			gameMode.FindComponent(HOB_PlaytestPlayerSpawnComponent));
		if (playtest && playtest.ShouldSkipRuntimeServices())
			return;

		HOB_RuntimeGameModeServicesSpawner.SpawnServer(this);
	}
}
