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
		GetGame().GetCallqueue().CallLater(BootstrapDeferred, 0, false);
	}

	protected void BootstrapDeferred()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		HOB_IntegrationConfigComponent cfg =
			HOB_IntegrationConfigComponent.Cast(owner.FindComponent(HOB_IntegrationConfigComponent));
		if (!cfg)
		{
			HOB_WorldSimDebug.Log("bootstrap", "missing HOB_IntegrationConfigComponent (standalone defaults)", LogLevel.WARNING);
			return;
		}

		cfg.ApplyWorldSimDebugSettings();

		if (!cfg.IsVpsEnabled())
		{
			HOB_WorldSimDebug.LogLifecycle("bootstrap", "integration=STANDALONE (no VPS polls)");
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
			cfg.GetReportReplayRetentionS(),
			cfg.ShouldPollPresence(),
			cfg.ShouldApplyPresence(),
			cfg.ShouldPollState()
		);
		m_WorldSimClient.Start();

		HOB_WorldSimDebug.LogLifecycle("bootstrap", string.Format("VPS worldsim client started presence_poll=%1 presence_apply=%2 state_poll=%3 url=%4",
			cfg.ShouldPollPresence(), cfg.ShouldApplyPresence(), cfg.ShouldPollState(), cfg.GetBaseUrl()));
	}

	override void OnDelete(IEntity owner)
	{
		if (m_WorldSimClient)
		{
			HOB_WorldSimDebug.LogLifecycle("bootstrap", "stopping worldsim client");
			m_WorldSimClient.Stop();
		}

		HOB_WorldSimDebug.FlushTraceFile();

		super.OnDelete(owner);
	}
}
