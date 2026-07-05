[ComponentEditorProps(category: "HOB/Integration", description: "WorldSim bridge configuration for VPS integration.")]
class HOB_IntegrationConfigComponentClass : ScriptComponentClass
{
}

enum HOB_IntegrationMode
{
	STANDALONE,
	VPS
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

	bool IsVpsEnabled()
	{
		return m_eMode == HOB_IntegrationMode.VPS;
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
