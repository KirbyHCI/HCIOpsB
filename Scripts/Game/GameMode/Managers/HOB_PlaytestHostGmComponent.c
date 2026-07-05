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

	[Attribute("0", UIWidgets.CheckBox, "Wait for PMC body before granting (fallback timer still applies)")]
	bool m_bGrantAfterSpawn;

	[Attribute("8", UIWidgets.EditBox, "Fallback seconds after connect to grant GM if still no body")]
	float m_fFallbackGrantSeconds;

	[Attribute("KirbyHCI", UIWidgets.EditBox, "Player name that always receives Game Master")]
	string m_sAutoGmPlayerName;

	protected static HOB_PlaytestHostGmComponent s_Instance;
	protected static bool s_bGrantInProgress;
	protected ref map<int, bool> m_mGranted;
	protected ref map<int, bool> m_mFallbackScheduled;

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
		m_mFallbackScheduled = new map<int, bool>;

		if (Replication.IsServer() && m_bAllowGameMaster)
			Print("[HOB] PlaytestHostGm: Game Master allowed — grant after spawn or fallback timer");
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

		if (!m_bGrantAfterSpawn)
		{
			GetGame().GetCallqueue().CallLater(GrantGameMasterRole, 5000, false, playerId);
			return;
		}

		ScheduleFallbackGrant(playerId);
	}

	override void OnPlayerDisconnected(int playerId, KickCauseCode cause, int timeout)
	{
		super.OnPlayerDisconnected(playerId, cause, timeout);

		if (m_mGranted && m_mGranted.Contains(playerId))
			m_mGranted.Remove(playerId);

		if (m_mFallbackScheduled && m_mFallbackScheduled.Contains(playerId))
			m_mFallbackScheduled.Remove(playerId);
	}

	void GrantGameMasterAfterSpawn(int playerId)
	{
		if (!m_bAutoGrantGameMaster)
			return;

		GrantGameMasterOnDemand(playerId);
	}

	void GrantGameMasterOnDemand(int playerId)
	{
		if (!Replication.IsServer() || playerId < 0)
			return;

		if (m_mGranted && m_mGranted.Contains(playerId))
			return;

		GetGame().GetCallqueue().CallLater(GrantGameMasterRole, 1500, false, playerId);
	}

	protected void ScheduleFallbackGrant(int playerId)
	{
		if (!m_mFallbackScheduled)
			m_mFallbackScheduled = new map<int, bool>;
		if (m_mFallbackScheduled.Contains(playerId))
			return;

		m_mFallbackScheduled.Set(playerId, true);
		int delayMs = Math.Max(5000, m_fFallbackGrantSeconds * 1000.0);
		GetGame().GetCallqueue().CallLater(GrantGameMasterRole, delayMs, false, playerId);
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
