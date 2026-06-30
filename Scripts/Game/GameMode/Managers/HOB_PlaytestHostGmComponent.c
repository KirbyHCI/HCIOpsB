[EntityEditorProps(category: "HOB/Managers", description: "Playtest — auto-grant Game Master to host player on connect.")]
class HOB_PlaytestHostGmComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_PlaytestHostGmComponent : SCR_BaseGameModeComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Keep Game Master open (do not auto-possess soldier on connect)")]
	bool m_bAllowGameMaster;

	[Attribute("1", UIWidgets.CheckBox, "Auto-grant GAME_MASTER on dedicated connect")]
	bool m_bAutoGrantGameMaster;

	[Attribute("KirbyHCI", UIWidgets.EditBox, "Player name that always receives Game Master")]
	string m_sAutoGmPlayerName;

	protected static HOB_PlaytestHostGmComponent s_Instance;
	protected static bool s_bGrantInProgress;
	protected ref map<int, bool> m_mGranted;

	static HOB_PlaytestHostGmComponent GetInstance()
	{
		return s_Instance;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode())
			return;

		s_Instance = this;
		m_mGranted = new map<int, bool>;

		if (Replication.IsServer() && m_bAllowGameMaster)
			Print("[HOB] PlaytestHostGm: Game Master allowed — no auto-possess on connect");
	}

	override void OnDelete(IEntity owner)
	{
		if (s_Instance == this)
			s_Instance = null;

		super.OnDelete(owner);
	}

	override void OnPlayerConnected(int playerId)
	{
		super.OnPlayerConnected(playerId);

		if (!Replication.IsServer() || playerId < 0)
			return;

		if (!m_bAutoGrantGameMaster)
			return;

		if (!ShouldAutoGrant(playerId))
			return;

		if (m_mGranted && m_mGranted.Contains(playerId))
			return;

		// Defer grant — GivePlayerRole during connect causes recursive OnPlayerRoleChange VME if SESSION_ADMINISTRATOR is used.
		GetGame().GetCallqueue().CallLater(GrantGameMasterRole, 5000, false, playerId);
	}

	override void OnPlayerDisconnected(int playerId, KickCauseCode cause, int timeout)
	{
		super.OnPlayerDisconnected(playerId, cause, timeout);

		if (m_mGranted && m_mGranted.Contains(playerId))
			m_mGranted.Remove(playerId);
	}

	void GrantGameMasterOnDemand(int playerId)
	{
		if (!Replication.IsServer() || playerId < 0)
			return;

		if (m_mGranted && m_mGranted.Contains(playerId))
			return;

		GetGame().GetCallqueue().CallLater(GrantGameMasterRole, 1000, false, playerId);
	}

	protected bool ShouldAutoGrant(int playerId)
	{
		if (m_sAutoGmPlayerName == "")
			return playerId == 1;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return false;

		string name = pm.GetPlayerName(playerId);
		if (name == "")
			return false;

		return name == m_sAutoGmPlayerName;
	}

	protected void GrantGameMasterRole(int playerId)
	{
		if (s_bGrantInProgress)
			return;

		if (!ShouldAutoGrant(playerId))
			return;

		if (m_mGranted && m_mGranted.Contains(playerId))
			return;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm || !pm.IsPlayerConnected(playerId))
			return;

		s_bGrantInProgress = true;
		pm.GivePlayerRole(playerId, EPlayerRole.GAME_MASTER);
		s_bGrantInProgress = false;

		if (!m_mGranted)
			m_mGranted = new map<int, bool>;
		m_mGranted.Set(playerId, true);

		Print(string.Format("[HOB] PlaytestHostGm: GAME_MASTER granted (player id=%1 name=%2)", playerId, pm.GetPlayerName(playerId)));
	}
}
