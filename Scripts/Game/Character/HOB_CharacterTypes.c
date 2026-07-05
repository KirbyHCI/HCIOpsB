enum HOB_CharacterAffiliation
{
	CONTRACTOR,
	EMPLOYEE
}

//! Reserved for future gating — contractors currently have full access (no enforcement yet).
enum HOB_SecurityClearance
{
	UNCLASSIFIED = 0,
	RESTRICTED = 1,
	CONFIDENTIAL = 2,
	SECRET = 3,
	TOP_SECRET = 4,
	SCI = 5
}

class HOB_CharacterRecord : Managed
{
	string m_sCharId;
	string m_sHciId;
	string m_sDisplayName;
	string m_sPersistentId;
	HOB_CharacterAffiliation m_eAffiliation;
	int m_iClearanceLevel;
	ResourceName m_rAppearancePrefab;
	string m_sEmployeeIdEntered;
	string m_sWebsiteProfile;
	bool m_bHciEmployeeVerified;
	float m_fCreatedAtS;
	float m_fLastPlayedAtS;

	void HOB_CharacterRecord()
	{
		m_eAffiliation = HOB_CharacterAffiliation.CONTRACTOR;
		m_iClearanceLevel = HOB_SecurityClearance.UNCLASSIFIED;
	}

	bool IsEmployee()
	{
		return m_eAffiliation == HOB_CharacterAffiliation.EMPLOYEE;
	}

	string GetRoleLabel()
	{
		if (IsEmployee())
			return "HCI Employee";
		return "Contractor";
	}

	string GetAffiliationKey()
	{
		if (IsEmployee())
			return "employee";
		return "contractor";
	}
}
