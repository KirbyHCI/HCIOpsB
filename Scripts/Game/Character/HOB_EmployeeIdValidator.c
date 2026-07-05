//! Validates HCI employee ID numbers entered at character create (allowlist file for v1).
class HOB_EmployeeIdValidator
{
	protected static const string PROFILE_DIR = "$profile:HOB_Players/";
	protected static const string ALLOWLIST_PATH = "$profile:HOB_Players/hci_employee_ids.txt";

	protected static ref map<string, bool> s_mAllowlist;
	protected static bool s_bAllowlistLoaded;

	static void EnsureProfileLayout()
	{
		if (!FileIO.FileExists(PROFILE_DIR))
			FileIO.MakeDirectory(PROFILE_DIR);

		if (FileIO.FileExists(ALLOWLIST_PATH))
			return;

		array<string> lines = {
			"# Legitimate HCI employee IDs — one per line (case-insensitive).",
			"# Example entries for playtest:",
			"EMP-1001",
			"EMP-KIRBY"
		};
		SCR_FileIOHelper.WriteFileContent(ALLOWLIST_PATH, lines);
		Print("[HOB] Character: created default employee ID allowlist at $profile:HOB_Players/hci_employee_ids.txt");
	}

	static bool IsValidEmployeeId(string employeeId)
	{
		string normalized = NormalizeId(employeeId);
		if (normalized.IsEmpty())
			return false;

		EnsureAllowlistLoaded();
		if (!s_mAllowlist)
			return false;

		return s_mAllowlist.Contains(normalized);
	}

	static string NormalizeId(string employeeId)
	{
		string normalized = employeeId;
		normalized.Trim();
		normalized.ToUpper();
		return normalized;
	}

	protected static void EnsureAllowlistLoaded()
	{
		if (s_bAllowlistLoaded)
			return;

		s_bAllowlistLoaded = true;
		s_mAllowlist = new map<string, bool>;
		EnsureProfileLayout();

		if (!FileIO.FileExists(ALLOWLIST_PATH))
			return;

		array<string> lines = SCR_FileIOHelper.ReadFileContent(ALLOWLIST_PATH, false);
		if (!lines)
			return;

		foreach (string line : lines)
		{
			line.Trim();
			if (line.IsEmpty() || line.StartsWith("#"))
				continue;

			string id = NormalizeId(line);
			if (!id.IsEmpty())
				s_mAllowlist.Set(id, true);
		}
	}
}
