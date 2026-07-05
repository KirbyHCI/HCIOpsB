[ComponentEditorProps(category: "HOB/Character", description: "Account roster, active character selection, credential binding.")]
class HOB_CharacterServicesComponentClass : ScriptComponentClass
{
}

class HOB_CharacterServicesComponent : ScriptComponent
{
	protected static HOB_CharacterServicesComponent s_Instance;

	protected ref map<int, string> m_mActiveCharIdByPlayer;

	static HOB_CharacterServicesComponent Get()
	{
		return s_Instance;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode())
			return;

		s_Instance = this;
		HOB_PlayerAccountStore.EnsureProfileLayout();
	}

	override void OnDelete(IEntity owner)
	{
		if (s_Instance == this)
			s_Instance = null;

		super.OnDelete(owner);
	}

	HOB_CharacterRecord GetActiveCharacter(int playerId)
	{
		if (playerId < 0)
			return null;

		string charId = GetActiveCharId(playerId);
		if (charId.IsEmpty())
			return null;

		return HOB_PlayerAccountStore.LoadCharacter(charId);
	}

	string GetActiveCharId(int playerId)
	{
		if (!m_mActiveCharIdByPlayer || playerId < 0)
			return "";

		if (m_mActiveCharIdByPlayer.Contains(playerId))
			return m_mActiveCharIdByPlayer.Get(playerId);

		return "";
	}

	bool SelectCharacter(int playerId, string charId)
	{
		if (playerId < 0 || charId.IsEmpty())
			return false;

		HOB_CharacterRecord record = HOB_PlayerAccountStore.LoadCharacter(charId);
		if (!record)
			return false;

		string persistentId = HOB_PlayerIdentityHelper.ResolvePersistentId(playerId);
		if (record.m_sPersistentId != persistentId)
			return false;

		if (!m_mActiveCharIdByPlayer)
			m_mActiveCharIdByPlayer = new map<int, string>;

		m_mActiveCharIdByPlayer.Set(playerId, charId);
		HOB_PlayerAccountStore.SaveCharacter(record);

		Print(string.Format(
			"[HOB] Character: selected %1 (%2) for player %3",
			record.m_sHciId,
			record.GetRoleLabel(),
			playerId));

		return true;
	}

	HOB_CharacterRecord CreateCharacterForPlayer(
		int playerId,
		string displayName,
		ResourceName appearancePrefab,
		string employeeIdEntered = "",
		string websiteProfile = "")
	{
		string persistentId = HOB_PlayerIdentityHelper.ResolvePersistentId(playerId);
		if (persistentId.IsEmpty())
			return null;

		HOB_CharacterRecord record = HOB_PlayerAccountStore.CreateCharacter(
			persistentId,
			displayName,
			appearancePrefab,
			employeeIdEntered,
			websiteProfile);

		if (!record)
			return null;

		if (!m_mActiveCharIdByPlayer)
			m_mActiveCharIdByPlayer = new map<int, string>;

		m_mActiveCharIdByPlayer.Set(playerId, record.m_sCharId);
		return record;
	}

	//! Interim playtest path — no join UI yet. Picks existing roster slot or creates default Contractor.
	HOB_CharacterRecord EnsureSessionCharacter(int playerId, ResourceName appearancePrefab)
	{
		HOB_CharacterRecord active = GetActiveCharacter(playerId);
		if (active)
			return active;

		string persistentId = HOB_PlayerIdentityHelper.ResolvePersistentId(playerId);
		ref array<ref HOB_CharacterRecord> roster = HOB_PlayerAccountStore.ListCharactersForAccount(persistentId);
		if (roster && !roster.IsEmpty())
		{
			HOB_CharacterRecord best = roster[0];
			foreach (HOB_CharacterRecord candidate : roster)
			{
				if (candidate.m_fLastPlayedAtS >= best.m_fLastPlayedAtS)
					best = candidate;
			}

			if (!m_mActiveCharIdByPlayer)
				m_mActiveCharIdByPlayer = new map<int, string>;

			m_mActiveCharIdByPlayer.Set(playerId, best.m_sCharId);
			return best;
		}

		string displayName = ResolveDefaultDisplayName(playerId);
		return CreateCharacterForPlayer(playerId, displayName, appearancePrefab, "", "");
	}

	void ApplyCredentialToBody(int playerId, IEntity body)
	{
		if (!Replication.IsServer() || !body)
			return;

		HOB_CharacterRecord record = GetActiveCharacter(playerId);
		if (!record)
			return;

		HOB_CharacterCredentialHelper.ApplyCredentialToCharacter(body, record);
	}

	protected string ResolveDefaultDisplayName(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (pm)
		{
			string name = pm.GetPlayerName(playerId);
			if (!name.IsEmpty())
				return name;
		}

		return "Contractor";
	}
}
