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
		GetGame().GetCallqueue().CallLater(ScanForNewLocks, 1500, false);
		GetGame().GetCallqueue().CallLater(ScanForNewLocks, 8000, true);
		Print("[HOB] AutoDoorLock: Breachable Doors policy active (no manual door placement required)");
	}

	protected void ScanForNewLocks()
	{
		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		autoptr array<vector> centers = CollectScanCenters();
		if (centers.IsEmpty())
			return;

		HOB_AutoDoorLockRegistry.ScanNearPositions(centers, m_fScanRadiusM);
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
		if (!snapshot || !Replication.IsServer())
			return;
		HOB_AutoDoorLockRegistry.ApplyPresenceSites(snapshot.m_aSites);
	}
}
