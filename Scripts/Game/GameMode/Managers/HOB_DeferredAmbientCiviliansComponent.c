[EntityEditorProps(category: "HOB/Managers", description: "Ambient Civilians off until GAME + 30s join; Ambient Renegades prefabs stripped.")]
class HOB_DeferredAmbientCiviliansComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_DeferredAmbientCiviliansComponent : SCR_BaseGameModeComponent
{
	protected static const float JOIN_STABLE_SECONDS = 30.0;

	[Attribute("0", UIWidgets.CheckBox, "Enable Ambient Civilians AC managers (OFF during amenity playtest)")]
	bool m_bEnableAmbientCivilians;

	protected float m_fFirstPlayerConnectedWorldTime = -1;
	protected bool m_bActivated;
	protected bool m_bPolling;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode())
			return;

		if (!m_bEnableAmbientCivilians)
		{
			HOB_DeferredAmbientCiviliansRegistry.DisablePermanently();
			Print("[HOB] DeferredAmbient: AC paused (m_bEnableAmbientCivilians=false)");
			return;
		}

		HOB_DeferredAmbientCiviliansRegistry.EnableForSession();

		GetGame().GetCallqueue().CallLater(StartServerPolling, 500, false);
	}

	protected void StartServerPolling()
	{
		if (!Replication.IsServer())
		{
			GetGame().GetCallqueue().CallLater(StartServerPolling, 500, false);
			return;
		}

		if (m_bPolling)
			return;

		m_bPolling = true;
		GetGame().GetCallqueue().CallLater(TickActivation, 1000, true);
		Print("[HOB] DeferredAmbient: AC held until GAME + 30s after first player; renegade prefabs disabled");
	}

	override void OnDelete(IEntity owner)
	{
		if (m_bPolling)
			GetGame().GetCallqueue().Remove(TickActivation);

		super.OnDelete(owner);
	}

	override void OnPlayerConnected(int playerId)
	{
		super.OnPlayerConnected(playerId);

		if (!Replication.IsServer() || playerId < 0 || m_bActivated)
			return;

		if (m_fFirstPlayerConnectedWorldTime < 0)
			m_fFirstPlayerConnectedWorldTime = GetGame().GetWorld().GetWorldTime();
	}

	protected void TickActivation()
	{
		if (m_bActivated)
		{
			GetGame().GetCallqueue().Remove(TickActivation);
			m_bPolling = false;
			return;
		}

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode || gameMode.GetState() != SCR_EGameModeState.GAME)
			return;

		if (m_fFirstPlayerConnectedWorldTime < 0)
			return;

		float elapsed = GetGame().GetWorld().GetWorldTime() - m_fFirstPlayerConnectedWorldTime;
		if (elapsed < JOIN_STABLE_SECONDS)
			return;

		m_bActivated = true;
		GetGame().GetCallqueue().Remove(TickActivation);
		m_bPolling = false;
		HOB_DeferredAmbientCiviliansRegistry.ActivateAll();
	}
}
