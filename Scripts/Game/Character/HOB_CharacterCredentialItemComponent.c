[ComponentEditorProps(category: "HOB/Character", description: "Runtime-bound HCI Security ID — contractor or employee credential data.")]
class HOB_CharacterCredentialItemComponentClass : ScriptComponentClass
{
}

class HOB_CharacterCredentialItemComponent : ScriptComponent
{
	[Attribute("HCI-0000", UIWidgets.EditBox, "Assigned HCI character ID (HCI-####)")]
	protected string m_sHciId;

	[Attribute("Contractor", UIWidgets.EditBox, "Role line — Contractor or HCI Employee")]
	protected string m_sRoleLabel;

	[Attribute("", UIWidgets.EditBox, "Character display name")]
	protected string m_sDisplayName;

	[Attribute("", UIWidgets.EditBox, "Internal character slot id")]
	protected string m_sCharId;

	[Attribute("0", UIWidgets.EditBox, "Security clearance level (future gating)")]
	protected int m_iClearanceLevel;

	[Attribute("0", UIWidgets.CheckBox, "Verified HCI employee")]
	protected bool m_bEmployeeVerified;

	string GetHciId()
	{
		if (m_sHciId != "")
			return m_sHciId;
		return "HCI-0000";
	}

	string GetRoleLabel()
	{
		if (m_sRoleLabel != "")
			return m_sRoleLabel;
		return "Contractor";
	}

	string GetDisplayName()
	{
		return m_sDisplayName;
	}

	int GetClearanceLevel()
	{
		return m_iClearanceLevel;
	}

	bool IsEmployeeVerified()
	{
		return m_bEmployeeVerified;
	}

	void BindFromRecord(HOB_CharacterRecord record)
	{
		if (!record)
			return;

		m_sHciId = record.m_sHciId;
		m_sRoleLabel = record.GetRoleLabel();
		m_sDisplayName = record.m_sDisplayName;
		m_sCharId = record.m_sCharId;
		m_iClearanceLevel = record.m_iClearanceLevel;
		m_bEmployeeVerified = record.m_bHciEmployeeVerified;
	}
}
