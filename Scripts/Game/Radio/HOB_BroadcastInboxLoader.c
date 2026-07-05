//! Reads $profile:HO_Broadcast/manifest.tsv (tab-separated bulletin slots).
class HOB_BroadcastInboxLoader
{
	static const string PROFILE_DIR = "$profile:HO_Broadcast/";
	static const string MANIFEST_PATH = "$profile:HO_Broadcast/manifest.tsv";

	static void EnsureProfileLayout()
	{
		if (!FileIO.FileExists(PROFILE_DIR))
			FileIO.MakeDirectory(PROFILE_DIR);

		if (FileIO.FileExists(MANIFEST_PATH))
			return;

		array<string> lines = {
			"# key\tslot\tdurationSec\tlabel\tbatch_id\taudio_hash",
			"eris_asset_comms\t9\t28\tERIS tactical asset comms"
		};
		SCR_FileIOHelper.WriteFileContent(MANIFEST_PATH, lines);
		Print("[HOB] BroadcastInbox: created default manifest at $profile:HO_Broadcast/manifest.tsv");
	}

	static bool LoadManifest(notnull map<string, ref HOB_BroadcastManifestEntry> outEntries)
	{
		outEntries.Clear();
		if (!FileIO.FileExists(MANIFEST_PATH))
			return false;

		array<string> lines = SCR_FileIOHelper.ReadFileContent(MANIFEST_PATH, false);
		if (!lines)
			return false;

		foreach (string line : lines)
		{
			if (line == "" || line.StartsWith("#"))
				continue;

			array<string> parts = new array<string>;
			line.Split("\t", parts, true);
			if (parts.Count() < 3)
				continue;

			string key = parts[0];
			int slot = parts[1].ToInt();
			int duration = parts[2].ToInt();
			string label = "";
			string batchId = "";
			string audioHash = "";
			if (parts.Count() >= 4)
				label = parts[3];
			if (parts.Count() >= 5)
				batchId = parts[4];
			if (parts.Count() >= 6)
				audioHash = parts[5];

			if (key == "" || slot < 0 || slot > 15)
				continue;

			outEntries.Set(key, new HOB_BroadcastManifestEntry(key, slot, duration, label, batchId, audioHash));
		}

		return outEntries.Count() > 0;
	}

	static HOB_BroadcastManifestEntry Resolve(map<string, ref HOB_BroadcastManifestEntry> manifest, string key, int fallbackSlot, int fallbackDuration)
	{
		if (manifest && manifest.Contains(key))
			return manifest.Get(key);

		return new HOB_BroadcastManifestEntry(key, fallbackSlot, fallbackDuration, key);
	}
}
