//! Reads $profile:HO_Broadcast/eris_asset_inbox.json (ERIS tactical comms).
class HOB_ErisAssetInboxLoader
{
	static const string PROFILE_DIR = "$profile:HO_Broadcast/";
	static const string INBOX_PATH = "$profile:HO_Broadcast/eris_asset_inbox.json";
	static const string PROCESSED_PATH = "$profile:HO_Broadcast/eris_asset_processed.txt";

	static void EnsureProfileLayout()
	{
		if (!FileIO.FileExists(PROFILE_DIR))
			FileIO.MakeDirectory(PROFILE_DIR);
	}

	static bool LoadInbox(notnull array<ref HOB_ErisAssetMessage> outMessages, out string batchId)
	{
		outMessages.Clear();
		batchId = "";

		if (!FileIO.FileExists(INBOX_PATH))
			return false;

		array<string> lines = SCR_FileIOHelper.ReadFileContent(INBOX_PATH, false);
		if (!lines || lines.IsEmpty())
			return false;

		string json = lines[0];
		for (int i = 1; i < lines.Count(); i++)
			json = json + lines[i];

		batchId = ExtractStringField(json, "batch_id");

		int messagesIdx = json.IndexOf("\"messages\"");
		if (messagesIdx < 0)
			return false;

		int search = messagesIdx;
		while (true)
		{
			int idIdx = json.IndexOfFrom(search, "\"id\":\"");
			if (idIdx < 0)
				break;

			int objectStart = idIdx;

			string id = ExtractQuotedField(json, idIdx + 6);
			if (id == "")
				break;

			string text = ExtractFieldInObject(json, objectStart, "text");
			string zoneId = ExtractFieldInObject(json, objectStart, "zone_id");
			string priority = ExtractFieldInObject(json, objectStart, "priority");
			string contractType = ExtractFieldInObject(json, objectStart, "contract_type");
			string sourceHeadline = ExtractFieldInObject(json, objectStart, "source_headline");
			string mapRefs = ExtractFieldInObject(json, objectStart, "map_refs");
			float severity = ExtractFloatInObject(json, objectStart, "severity", 0.5);

			if (zoneId == "")
				zoneId = "Central";

			outMessages.Insert(new HOB_ErisAssetMessage(id, text, zoneId, priority, contractType, severity, sourceHeadline, mapRefs));
			search = idIdx + 6;
		}

		return outMessages.Count() > 0;
	}

	static void LoadProcessedIds(notnull map<string, bool> outIds)
	{
		outIds.Clear();
		if (!FileIO.FileExists(PROCESSED_PATH))
			return;

		array<string> lines = SCR_FileIOHelper.ReadFileContent(PROCESSED_PATH, false);
		if (!lines)
			return;

		foreach (string line : lines)
		{
			if (line == "" || line.StartsWith("#"))
				continue;
			outIds.Set(line, true);
		}
	}

	static void MarkProcessed(string messageId)
	{
		if (messageId == "")
			return;

		array<string> lines = { messageId };
		if (FileIO.FileExists(PROCESSED_PATH))
		{
			array<string> existing = SCR_FileIOHelper.ReadFileContent(PROCESSED_PATH, false);
			if (existing)
			{
				foreach (string line : existing)
				{
					if (line == messageId)
						return;
				}
				lines = existing;
				lines.Insert(messageId);
			}
		}

		SCR_FileIOHelper.WriteFileContent(PROCESSED_PATH, lines);
	}

	protected static string ExtractStringField(string json, string fieldName)
	{
		string needle = string.Format("\"%1\":\"", fieldName);
		int idx = json.IndexOf(needle);
		if (idx < 0)
			return "";
		return ExtractQuotedField(json, idx + needle.Length());
	}

	protected static string ExtractQuotedField(string json, int valueStart)
	{
		int end = valueStart;
		bool escaped = false;

		while (end < json.Length())
		{
			string ch = json.Get(end);
			if (escaped)
			{
				escaped = false;
				end++;
				continue;
			}

			if (ch == "\\")
			{
				escaped = true;
				end++;
				continue;
			}

			if (ch == "\"")
				break;

			end++;
		}

		if (end <= valueStart)
			return "";

		return json.Substring(valueStart, end - valueStart);
	}

	protected static string ExtractFieldInObject(string json, int objectStart, string fieldName)
	{
		string needle = string.Format("\"%1\":\"", fieldName);
		int idx = json.IndexOfFrom(objectStart, needle);
		if (idx < 0)
			return "";

		int nextObject = json.IndexOfFrom(objectStart + 1, "}");
		if (nextObject > 0 && idx > nextObject)
			return "";

		return ExtractQuotedField(json, idx + needle.Length());
	}

	protected static float ExtractFloatInObject(string json, int objectStart, string fieldName, float fallback)
	{
		string needle = string.Format("\"%1\":", fieldName);
		int idx = json.IndexOfFrom(objectStart, needle);
		if (idx < 0)
			return fallback;

		int nextObject = json.IndexOfFrom(objectStart + 1, "}");
		if (nextObject > 0 && idx > nextObject)
			return fallback;

		int start = idx + needle.Length();
		int end = start;
		while (end < json.Length())
		{
			string ch = json.Get(end);
			if (ch == "," || ch == "}" || ch == "]")
				break;
			end++;
		}

		string raw = json.Substring(start, end - start);
		raw.Trim();
		if (raw == "")
			return fallback;

		return raw.ToFloat();
	}
}
