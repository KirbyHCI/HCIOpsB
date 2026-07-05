[EntityEditorProps(category: "HOB/Managers", description: "Auto lock policy + site key binding for Breachable Doors.")]
class HOB_AutoDoorLockManagerComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_AutoDoorLockManagerComponent : SCR_BaseGameModeComponent
{
	protected static HOB_AutoDoorLockManagerComponent s_Instance;

	[Attribute("92", UIWidgets.EditBox, "Residential / private home lock chance %")]
	int m_iResidentialLockChance;

	[Attribute("58", UIWidgets.EditBox, "Commercial / office lock chance %")]
	int m_iCommercialLockChance;

	[Attribute("18", UIWidgets.EditBox, "Public / industrial lock chance %")]
	int m_iPublicLockChance;

	[Attribute("85", UIWidgets.EditBox, "Default lock chance % when type unknown")]
	int m_iDefaultLockChance;

	[Attribute("5", UIWidgets.EditBox, "Gate / fence lock chance %")]
	int m_iGateLockChance;

	[Attribute("350", UIWidgets.EditBox, "Door lock scan radius (m) around players and PMC spawn")]
	float m_fScanRadiusM;

	[Attribute("0", UIWidgets.CheckBox, "Master switch — door scan + presence binding (OFF during amenity playtest)")]
	bool m_bEnableDoorIntegration;

	[Attribute("0", UIWidgets.CheckBox, "Enable Breachable Doors sphere scans. OFF by default for perf testing.")]
	bool m_bEnableDoorLockScan;

	[Attribute("0", UIWidgets.CheckBox, "Bind VPS presence sites to discovered door clusters. Requires scans to have discovered locks first.")]
	bool m_bEnablePresenceSiteBinding;

	static HOB_AutoDoorLockManagerComponent Get()
	{
		return s_Instance;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		s_Instance = this;

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		HOB_AutoDoorLockRegistry.Configure(
			m_iResidentialLockChance,
			m_iCommercialLockChance,
			m_iPublicLockChance,
			m_iDefaultLockChance,
			m_iGateLockChance
		);

		if (!m_bEnableDoorIntegration || !m_bEnableDoorLockScan)
		{
			Print("[HOB] AutoDoorLock: integration paused (m_bEnableDoorIntegration=false)");
			return;
		}

		GetGame().GetCallqueue().CallLater(ScanForNewLocks, 1500, false);
		GetGame().GetCallqueue().CallLater(ScanForNewLocks, 8000, true);
		Print("[HOB] AutoDoorLock: Breachable Doors policy active (no manual door placement required)");
	}

	protected void ScanForNewLocks()
	{
		if (SCR_Global.IsEditMode() || !Replication.IsServer() || !m_bEnableDoorIntegration || !m_bEnableDoorLockScan)
			return;

		autoptr array<vector> centers = CollectScanCenters();
		if (centers.IsEmpty())
			return;

		float t0 = GetGame().GetWorld().GetWorldTime();
		HOB_AutoDoorLockRegistry.ScanNearPositions(centers, m_fScanRadiusM);
		HOB_WorldSimDebug.FeatureTiming("door_scan", GetGame().GetWorld().GetWorldTime() - t0, centers.Count());
	}

	protected array<vector> CollectScanCenters()
	{
		autoptr array<vector> centers = new array<vector>;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (pm)
		{
			autoptr array<int> playerIds = new array<int>;
			int count = pm.GetPlayers(playerIds);
			for (int i = 0; i < count; i++)
			{
				IEntity player = pm.GetPlayerControlledEntity(playerIds[i]);
				if (player)
					centers.Insert(player.GetOrigin());
			}
		}

		vector spawnPos = HOB_PmcBaseAnchor.ResolveSpawnPosition();
		if (spawnPos != vector.Zero)
			centers.Insert(spawnPos);

		return centers;
	}

	override void OnDelete(IEntity owner)
	{
		if (s_Instance == this)
			s_Instance = null;
		super.OnDelete(owner);
	}

	void ApplyPresenceSnapshot(HOB_PresenceSnapshot snapshot)
	{
		if (!snapshot || !Replication.IsServer() || !m_bEnableDoorIntegration || !m_bEnablePresenceSiteBinding)
			return;
		float t0 = GetGame().GetWorld().GetWorldTime();
		HOB_AutoDoorLockRegistry.ApplyPresenceSites(snapshot.m_aSites);
		HOB_WorldSimDebug.FeatureTiming("door_presence_bind", GetGame().GetWorld().GetWorldTime() - t0, snapshot.m_aSites.Count());
	}
}
