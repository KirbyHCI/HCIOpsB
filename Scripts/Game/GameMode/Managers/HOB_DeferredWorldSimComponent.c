[EntityEditorProps(category: "HOB/Managers", description: "Light boot first; spawn RuntimeGameModeServices after join is stable.")]
class HOB_DeferredWorldSimComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_DeferredWorldSimComponent : SCR_BaseGameModeComponent
{
	[Attribute("10", UIWidgets.EditBox, "Seconds after first player connect before WorldSim services start")]
	float m_fJoinStableSeconds;

	protected float m_fFirstPlayerConnectedWorldTime = -1;
	protected bool m_bActivated;
	protected bool m_bPolling;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode())
			return;

		HOB_DeferredWorldSimRegistry.EnableDeferral();
		GetGame().GetCallqueue().CallLater(StartServerPolling, 500, false);
		HOB_WorldSimDebug.LogLifecycle("defer", string.Format("WorldSim services held %1s after first player", m_fJoinStableSeconds));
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
		Print(string.Format("[HOB] DeferredWorldSim: services held until GAME + %1s after first player", m_fJoinStableSeconds));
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

		float elapsedMs = GetGame().GetWorld().GetWorldTime() - m_fFirstPlayerConnectedWorldTime;
		if (elapsedMs < m_fJoinStableSeconds * 1000.0)
			return;

		m_bActivated = true;
		GetGame().GetCallqueue().Remove(TickActivation);
		m_bPolling = false;

		HOB_WorldSimGameModeComponent worldSim = HOB_WorldSimGameModeComponent.Cast(
			gameMode.FindComponent(HOB_WorldSimGameModeComponent));
		HOB_DeferredWorldSimRegistry.Activate(worldSim);
	}
}
