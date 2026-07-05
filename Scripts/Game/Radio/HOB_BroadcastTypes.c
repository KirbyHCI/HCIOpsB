class HOB_BroadcastManifestEntry
{
	string m_sKey;
	int m_iClipSlot;
	int m_iDurationSec;
	string m_sLabel;
	string m_sBatchId;
	string m_sAudioHash;

	void HOB_BroadcastManifestEntry(string key, int slot, int duration, string label, string batchId = "", string audioHash = "")
	{
		m_sKey = key;
		m_iClipSlot = slot;
		m_iDurationSec = duration;
		m_sLabel = label;
		m_sBatchId = batchId;
		m_sAudioHash = audioHash;
	}
}
