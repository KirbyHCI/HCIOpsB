[EntityEditorProps(category: "HOB/Managers", description: "Registers HCI vehicle FM on fleet + nearby wheeled vehicles")]
class HOB_VehicleFmRadioBootstrapComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_VehicleFmRadioBootstrapComponent : SCR_BaseGameModeComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Enable HCI FM on eligible wheeled vehicles")]
	bool m_bEnabled;

	[Attribute("200", UIWidgets.EditBox, "Rescan radius around active players (m)")]
	float m_fScanRadiusM;

	protected bool m_bSubscribed;
	protected ref array<IEntity> m_aScanHits;
	protected ref map<IEntity, bool> m_mSeenVehicles;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!m_bEnabled || SCR_Global.IsEditMode())
			return;

		m_aScanHits = new array<IEntity>;
		m_mSeenVehicles = new map<IEntity, bool>;

		GetGame().GetCallqueue().CallLater(TrySubscribeDeferred, 500, false);
	}

	override void OnDelete(IEntity owner)
	{
		Unsubscribe();
		super.OnDelete(owner);
	}

	protected void TrySubscribeDeferred()
	{
		if (!m_bEnabled || m_bSubscribed)
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode)
		{
			GetGame().GetCallqueue().CallLater(TrySubscribeDeferred, 1000, false);
			return;
		}

		gameMode.GetOnControllableSpawned().Insert(OnControllableSpawned);
		m_bSubscribed = true;
		Print("[HOB] VehicleFmRadio: HCI FM on eligible vehicles (no CarRadio4All)");

		GetGame().GetCallqueue().CallLater(ScanNearbyVehicles, 1500, false);
		GetGame().GetCallqueue().CallLater(ScanNearbyVehicles, 12000, true);
	}

	protected void Unsubscribe()
	{
		if (!m_bSubscribed)
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.GetOnControllableSpawned().Remove(OnControllableSpawned);

		m_bSubscribed = false;
	}

	protected override void OnControllableSpawned(IEntity entity)
	{
		if (!m_bEnabled || !entity)
			return;

		HOB_VehicleFmRadioHelper.NotifyVehicleSpawned(entity);
	}

	protected void ScanNearbyVehicles()
	{
		if (!m_bEnabled)
			return;

		autoptr array<vector> playerPositions = new array<vector>;
		if (!CollectActivePlayerPositions(playerPositions))
			return;

		m_mSeenVehicles.Clear();
		m_aScanHits.Clear();

		foreach (vector playerPos : playerPositions)
		{
			GetGame().GetWorld().QueryEntitiesBySphere(
				playerPos,
				m_fScanRadiusM,
				null,
				FilterVehicleCandidate,
				EQueryEntitiesFlags.STATIC | EQueryEntitiesFlags.DYNAMIC
			);
		}

		foreach (IEntity vehicle : m_aScanHits)
			HOB_VehicleFmRadioHelper.NotifyVehicleSpawned(vehicle);
	}

	protected bool CollectActivePlayerPositions(notnull array<vector> outPositions)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return false;

		autoptr array<int> playerIds = new array<int>;
		int count = pm.GetPlayers(playerIds);
		for (int i = 0; i < count; i++)
		{
			IEntity player = pm.GetPlayerControlledEntity(playerIds[i]);
			if (!player)
				continue;

			SCR_CharacterControllerComponent ctrl =
				SCR_CharacterControllerComponent.Cast(player.FindComponent(SCR_CharacterControllerComponent));
			if (ctrl && ctrl.GetLifeState() == ECharacterLifeState.DEAD)
				continue;

			outPositions.Insert(player.GetOrigin());
		}

		return !outPositions.IsEmpty();
	}

	protected bool FilterVehicleCandidate(IEntity entity)
	{
		if (!entity)
			return false;

		if (m_mSeenVehicles.Contains(entity))
			return false;

		if (!HOB_VehicleFmRadioHelper.IsEligibleFmVehicle(entity))
			return false;

		m_mSeenVehicles.Set(entity, true);
		m_aScanHits.Insert(entity);
		return false;
	}
}
