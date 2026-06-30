[ComponentEditorProps(category: "HOB/Integration", description: "WorldSim bridge configuration for VPS integration.")]
class HOB_IntegrationConfigComponentClass : ScriptComponentClass
{
}

enum HOB_IntegrationMode
{
	STANDALONE,
	VPS
}

enum HOB_FeatureRunMode
{
	HOB_FEATURE_OFF,
	HOB_FEATURE_LOCAL,
	HOB_FEATURE_VPS
}

class HOB_IntegrationConfigComponent : ScriptComponent
{
	[Attribute(defvalue: "1", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_IntegrationMode), desc: "STANDALONE disables VPS calls.")]
	HOB_IntegrationMode m_eMode;

	[Attribute("https://hitcorp-intl.com", UIWidgets.EditBox, "WorldSim base URL")]
	string m_sWorldSimBaseUrl;

	[Attribute("3000", UIWidgets.EditBox, "Presence poll interval (ms)")]
	int m_iPresencePollMs;

	[Attribute("2000", UIWidgets.EditBox, "State poll interval (ms)")]
	int m_iStatePollMs;

	[Attribute("600", UIWidgets.EditBox, "Ops cache retention (s) for short VPS outages")]
	int m_iOpsCacheRetentionS;

	[Attribute("3600", UIWidgets.EditBox, "Report replay retention (s) for queued idempotent reports")]
	int m_iReportReplayRetentionS;

	[Attribute("", UIWidgets.EditBox, "Optional worldsim token override; leave blank to load from server env/profile file")]
	string m_sTokenOverride;

	[Attribute("1", UIWidgets.CheckBox, "Verbose WorldSim bridge logging (console + profile trace)")]
	bool m_bWorldSimDebugVerbose;

	[Attribute("1", UIWidgets.CheckBox, "Write $profile:HOB_WorldSim/trace.log for post-crash review")]
	bool m_bWorldSimFileTrace;

	[Attribute("30", UIWidgets.EditBox, "Periodic health summary interval (seconds)")]
	int m_iWorldSimDebugSummarySec;

	[Attribute(defvalue: "2", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_FeatureRunMode), desc: "Presence actor/site source. VPS polls API; OFF skips presence polling.")]
	HOB_FeatureRunMode m_ePresenceMode;

	[Attribute("0", UIWidgets.CheckBox, "Apply VPS presence snapshots into spawned actors/sites/dispatch/door bindings. OFF lets us measure REST+parse without entity apply cost.")]
	bool m_bEnablePresenceApply;

	[Attribute("1", UIWidgets.CheckBox, "Poll state/intel/relations endpoints. OFF = session/start + health only (light local smoke).")]
	bool m_bEnableStatePoll;

	[Attribute(defvalue: "1", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_FeatureRunMode), desc: "Mechanical WorldSim tick owner for experiments.")]
	HOB_FeatureRunMode m_eWorldSimMechanicalMode;

	[Attribute(defvalue: "2", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_FeatureRunMode), desc: "Strategic council / prose owner for experiments.")]
	HOB_FeatureRunMode m_eStrategicCouncilMode;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_FeatureRunMode), desc: "Intel decode owner for experiments.")]
	HOB_FeatureRunMode m_eIntelDecodeMode;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_FeatureRunMode), desc: "Comms graph owner for experiments.")]
	HOB_FeatureRunMode m_eCommsGraphMode;

	bool IsWorldSimDebugVerbose()
	{
		return m_bWorldSimDebugVerbose;
	}

	bool IsWorldSimFileTrace()
	{
		return m_bWorldSimFileTrace;
	}

	int GetWorldSimDebugSummarySec()
	{
		return Math.Max(5, m_iWorldSimDebugSummarySec);
	}

	void ApplyWorldSimDebugSettings()
	{
		HOB_WorldSimDebug.Configure(m_bWorldSimDebugVerbose, m_bWorldSimFileTrace, GetWorldSimDebugSummarySec());
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		ApplyWorldSimDebugSettings();
	}

	bool IsVpsEnabled()
	{
		return m_eMode == HOB_IntegrationMode.VPS;
	}

	bool ShouldPollPresence()
	{
		return IsVpsEnabled() && m_ePresenceMode == HOB_FeatureRunMode.HOB_FEATURE_VPS;
	}

	bool ShouldApplyPresence()
	{
		return ShouldPollPresence() && m_bEnablePresenceApply;
	}

	bool ShouldPollState()
	{
		return IsVpsEnabled() && m_bEnableStatePoll;
	}

	HOB_FeatureRunMode GetPresenceMode()
	{
		return m_ePresenceMode;
	}

	HOB_FeatureRunMode GetWorldSimMechanicalMode()
	{
		return m_eWorldSimMechanicalMode;
	}

	HOB_FeatureRunMode GetStrategicCouncilMode()
	{
		return m_eStrategicCouncilMode;
	}

	HOB_FeatureRunMode GetIntelDecodeMode()
	{
		return m_eIntelDecodeMode;
	}

	HOB_FeatureRunMode GetCommsGraphMode()
	{
		return m_eCommsGraphMode;
	}

	string GetBaseUrl()
	{
		return m_sWorldSimBaseUrl;
	}

	int GetPresencePollMs()
	{
		return m_iPresencePollMs;
	}

	int GetStatePollMs()
	{
		return m_iStatePollMs;
	}

	int GetOpsCacheRetentionS()
	{
		return m_iOpsCacheRetentionS;
	}

	int GetReportReplayRetentionS()
	{
		return m_iReportReplayRetentionS;
	}

	string GetTokenOverride()
	{
		return m_sTokenOverride;
	}
}
