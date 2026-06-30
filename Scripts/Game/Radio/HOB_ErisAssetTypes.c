//! ERIS tactical asset radio — inbox message from eris-broadcast compose.
class HOB_ErisAssetMessage
{
	string m_sId;
	string m_sText;
	string m_sZoneId;
	string m_sPriority;
	string m_sContractType;
	float m_fSeverity;
	string m_sSourceHeadline;
	string m_sMapRefs;

	void HOB_ErisAssetMessage(
		string id,
		string text,
		string zoneId,
		string priority,
		string contractType,
		float severity,
		string sourceHeadline,
		string mapRefs = "")
	{
		m_sId = id;
		m_sText = text;
		m_sZoneId = zoneId;
		m_sPriority = priority;
		m_sContractType = contractType;
		m_fSeverity = severity;
		m_sSourceHeadline = sourceHeadline;
		m_sMapRefs = mapRefs;
	}
}
