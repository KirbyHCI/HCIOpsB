[EntityEditorProps(category: "HOB/Managers", description: "Bootstraps worldsim bridge and playtest runtime managers.")]
class HOB_PlaytestBootstrapComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_PlaytestBootstrapComponent : SCR_BaseGameModeComponent
{
	protected ref HOB_WorldSimClient m_WorldSimClient;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		HOB_RuntimeGameModeServicesSpawner.RegisterPlaced(owner);

		HOB_IntegrationConfigComponent cfg =
			HOB_IntegrationConfigComponent.Cast(owner.FindComponent(HOB_IntegrationConfigComponent));
		if (!cfg)
		{
			Print("[HOB] Bootstrap: missing HOB_IntegrationConfigComponent (running in standalone defaults)", LogLevel.WARNING);
			return;
		}

		if (!cfg.IsVpsEnabled())
		{
			Print("[HOB] Bootstrap: integration mode = STANDALONE");
			return;
		}

		HOB_RestClient rest = HOB_RestClient.Get();
		rest.Configure(cfg.GetBaseUrl());
		rest.SetToken(cfg.GetTokenOverride());
		rest.LogHealthProbe();

		m_WorldSimClient = new HOB_WorldSimClient();
		m_WorldSimClient.Configure(
			cfg.GetPresencePollMs(),
			cfg.GetStatePollMs(),
			cfg.GetOpsCacheRetentionS(),
			cfg.GetReportReplayRetentionS()
		);
		m_WorldSimClient.Start();

		Print("[HOB] Bootstrap: VPS worldsim client started");
	}

	override void OnDelete(IEntity owner)
	{
		if (m_WorldSimClient)
			m_WorldSimClient.Stop();

		super.OnDelete(owner);
	}
}
