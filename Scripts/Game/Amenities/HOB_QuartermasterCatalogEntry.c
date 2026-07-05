//! One quartermaster catalog line — issued individually (never as a bundle dump).
class HOB_QuartermasterCatalogEntry
{
	int m_iId;
	string m_sCategory;
	string m_sLabel;
	ResourceName m_rPrefab;
	int m_iCount;
	string m_sUnlockKey;
	string m_sIssueLine;

	void HOB_QuartermasterCatalogEntry(int id, string category, string label, ResourceName prefab, int count, string unlockKey, string issueLine)
	{
		m_iId = id;
		m_sCategory = category;
		m_sLabel = label;
		m_rPrefab = prefab;
		m_iCount = count;
		m_sUnlockKey = unlockKey;
		m_sIssueLine = issueLine;
	}
}
