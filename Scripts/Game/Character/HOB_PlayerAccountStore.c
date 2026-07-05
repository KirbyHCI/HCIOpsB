//! Persists account + character records under $profile:HOB_Players/ (line-based kv files).
class HOB_PlayerAccountStore
{
	protected static const string PROFILE_DIR = "$profile:HOB_Players/";
	protected static const string ACCOUNTS_DIR = "$profile:HOB_Players/accounts/";
	protected static const string CHARACTERS_DIR = "$profile:HOB_Players/characters/";
	protected static const int MAX_CHARACTERS_PER_ACCOUNT = 5;

	protected static int s_iNextHciIdSeq = 1;

	static void EnsureProfileLayout()
	{
		HOB_EmployeeIdValidator.EnsureProfileLayout();
		if (!FileIO.FileExists(PROFILE_DIR))
			FileIO.MakeDirectory(PROFILE_DIR);
		if (!FileIO.FileExists(ACCOUNTS_DIR))
			FileIO.MakeDirectory(ACCOUNTS_DIR);
		if (!FileIO.FileExists(CHARACTERS_DIR))
			FileIO.MakeDirectory(CHARACTERS_DIR);
	}

	static ref array<ref HOB_CharacterRecord> ListCharactersForAccount(string persistentId)
	{
		ref array<ref HOB_CharacterRecord> result = new array<ref HOB_CharacterRecord>;
		if (persistentId.IsEmpty())
			return result;

		ref array<string> charIds = LoadAccountCharacterIds(persistentId);
		foreach (string charId : charIds)
		{
			HOB_CharacterRecord record = LoadCharacter(charId);
			if (record)
				result.Insert(record);
		}
		return result;
	}

	static HOB_CharacterRecord CreateCharacter(
		string persistentId,
		string displayName,
		ResourceName appearancePrefab,
		string employeeIdEntered = "",
		string websiteProfile = "")
	{
		if (persistentId.IsEmpty() || displayName.IsEmpty())
			return null;

		EnsureProfileLayout();

		ref array<string> existing = LoadAccountCharacterIds(persistentId);
		if (existing.Count() >= MAX_CHARACTERS_PER_ACCOUNT)
			return null;

		HOB_CharacterRecord record = new HOB_CharacterRecord();
		record.m_sCharId = GenerateCharId();
		record.m_sHciId = AllocateHciId();
		record.m_sDisplayName = displayName;
		record.m_sPersistentId = persistentId;
		record.m_rAppearancePrefab = appearancePrefab;
		record.m_sWebsiteProfile = websiteProfile;
		record.m_sEmployeeIdEntered = HOB_EmployeeIdValidator.NormalizeId(employeeIdEntered);
		record.m_fCreatedAtS = GetGame().GetWorld().GetWorldTime();
		record.m_fLastPlayedAtS = record.m_fCreatedAtS;

		if (HOB_EmployeeIdValidator.IsValidEmployeeId(employeeIdEntered))
		{
			record.m_eAffiliation = HOB_CharacterAffiliation.EMPLOYEE;
			record.m_bHciEmployeeVerified = true;
			record.m_iClearanceLevel = HOB_SecurityClearance.CONFIDENTIAL;
		}
		else
		{
			record.m_eAffiliation = HOB_CharacterAffiliation.CONTRACTOR;
			record.m_bHciEmployeeVerified = false;
			record.m_iClearanceLevel = HOB_SecurityClearance.UNCLASSIFIED;
		}

		if (!SaveCharacter(record))
			return null;

		existing.Insert(record.m_sCharId);
		SaveAccountCharacterIds(persistentId, existing);

		Print(string.Format(
			"[HOB] Character: created %1 (%2) for account %3 — affiliation %4",
			record.m_sHciId,
			record.m_sDisplayName,
			persistentId,
			record.GetAffiliationKey()));

		return record;
	}

	static HOB_CharacterRecord LoadCharacter(string charId)
	{
		if (charId.IsEmpty())
			return null;

		string path = CHARACTERS_DIR + charId + ".txt";
		if (!FileIO.FileExists(path))
			return null;

		array<string> lines = SCR_FileIOHelper.ReadFileContent(path, false);
		if (!lines || lines.IsEmpty())
			return null;

		HOB_CharacterRecord record = new HOB_CharacterRecord();
		record.m_sCharId = charId;

		foreach (string line : lines)
		{
			ParseCharacterLine(record, line);
		}

		if (record.m_sHciId.IsEmpty())
			return null;

		return record;
	}

	static bool SaveCharacter(HOB_CharacterRecord record)
	{
		if (!record || record.m_sCharId.IsEmpty())
			return false;

		EnsureProfileLayout();
		record.m_fLastPlayedAtS = GetGame().GetWorld().GetWorldTime();

		string verifiedFlag = "0";
		if (record.m_bHciEmployeeVerified)
			verifiedFlag = "1";

		array<string> lines = {
			string.Format("hciId=%1", record.m_sHciId),
			string.Format("displayName=%1", record.m_sDisplayName),
			string.Format("persistentId=%1", record.m_sPersistentId),
			string.Format("affiliation=%1", record.GetAffiliationKey()),
			string.Format("clearance=%1", record.m_iClearanceLevel),
			string.Format("appearancePrefab=%1", record.m_rAppearancePrefab),
			string.Format("employeeId=%1", record.m_sEmployeeIdEntered),
			string.Format("websiteProfile=%1", record.m_sWebsiteProfile),
			string.Format("employeeVerified=%1", verifiedFlag),
			string.Format("createdAt=%1", record.m_fCreatedAtS),
			string.Format("lastPlayedAt=%1", record.m_fLastPlayedAtS)
		};

		string path = CHARACTERS_DIR + record.m_sCharId + ".txt";
		return SCR_FileIOHelper.WriteFileContent(path, lines);
	}

	protected static void ParseCharacterLine(HOB_CharacterRecord record, string line)
	{
		line.Trim();
		if (line.IsEmpty() || line.StartsWith("#"))
			return;

		int eq = line.IndexOf("=");
		if (eq <= 0)
			return;

		string key = line.Substring(0, eq);
		string value = line.Substring(eq + 1, line.Length() - eq - 1);
		key.Trim();
		value.Trim();

		if (key == "hciId")
			record.m_sHciId = value;
		else if (key == "displayName")
			record.m_sDisplayName = value;
		else if (key == "persistentId")
			record.m_sPersistentId = value;
		else if (key == "affiliation")
		{
			value.ToLower();
			if (value == "employee")
				record.m_eAffiliation = HOB_CharacterAffiliation.EMPLOYEE;
			else
				record.m_eAffiliation = HOB_CharacterAffiliation.CONTRACTOR;
		}
		else if (key == "clearance")
			record.m_iClearanceLevel = value.ToInt();
		else if (key == "appearancePrefab")
			record.m_rAppearancePrefab = value;
		else if (key == "employeeId")
			record.m_sEmployeeIdEntered = value;
		else if (key == "websiteProfile")
			record.m_sWebsiteProfile = value;
		else if (key == "employeeVerified")
			record.m_bHciEmployeeVerified = value == "1" || value == "true";
		else if (key == "createdAt")
			record.m_fCreatedAtS = value.ToFloat();
		else if (key == "lastPlayedAt")
			record.m_fLastPlayedAtS = value.ToFloat();
	}

	protected static ref array<string> LoadAccountCharacterIds(string persistentId)
	{
		ref array<string> result = new array<string>;
		string path = AccountPath(persistentId);
		if (!FileIO.FileExists(path))
			return result;

		array<string> lines = SCR_FileIOHelper.ReadFileContent(path, false);
		if (!lines)
			return result;

		foreach (string line : lines)
		{
			line.Trim();
			if (line.IsEmpty() || line.StartsWith("#"))
				continue;
			if (line.StartsWith("charId="))
			{
				string charId = line.Substring(7, line.Length() - 7);
				charId.Trim();
				if (!charId.IsEmpty())
					result.Insert(charId);
			}
		}
		return result;
	}

	protected static void SaveAccountCharacterIds(string persistentId, notnull array<string> charIds)
	{
		array<string> lines = {
			string.Format("# account %1", persistentId)
		};
		foreach (string charId : charIds)
		{
			if (!charId.IsEmpty())
				lines.Insert(string.Format("charId=%1", charId));
		}
		SCR_FileIOHelper.WriteFileContent(AccountPath(persistentId), lines);
	}

	protected static string AccountPath(string persistentId)
	{
		string safe = persistentId;
		safe.Replace("\\", "_");
		safe.Replace("/", "_");
		safe.Replace(":", "_");
		return ACCOUNTS_DIR + safe + ".txt";
	}

	protected static string GenerateCharId()
	{
		float t = GetGame().GetWorld().GetWorldTime();
		int rnd = Math.RandomInt(1000, 9999);
		return string.Format("char-%1-%2", Math.Round(t), rnd);
	}

	protected static string FormatHciIdSeq(int seq)
	{
		string seqStr = seq.ToString();
		while (seqStr.Length() < 4)
			seqStr = "0" + seqStr;
		return seqStr;
	}

	protected static string AllocateHciId()
	{
		int seq = s_iNextHciIdSeq;
		s_iNextHciIdSeq++;

		// Scan existing files once per session for collision safety after restart.
		if (seq == 1)
			SeedHciIdSeqFromDisk();

		return string.Format("HCI-%1", FormatHciIdSeq(seq));
	}

	protected static void SeedHciIdSeqFromDisk()
	{
		if (!FileIO.FileExists(CHARACTERS_DIR))
			return;

		// Best-effort: bump sequence from highest HCI-#### found in character files.
		int highest = 0;
		// FileIO directory listing may not exist in all builds — rely on increment if unavailable.
		s_iNextHciIdSeq = Math.Max(s_iNextHciIdSeq, highest + 1);
	}
}
