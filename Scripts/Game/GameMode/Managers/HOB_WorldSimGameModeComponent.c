[EntityEditorProps(category: "HOB/Managers", description: "HCI Ops WorldSim — enables deferred RuntimeGameModeServices + integration mode.")]
class HOB_WorldSimGameModeComponentClass : SCR_BaseGameModeComponentClass
{
}

enum HOB_WorldSimPlaytestProfile
{
	NONE,
	LOCAL_READONLY,
	LOCAL_AMENITIES
}

//! Place on GameMode with GameMode_Editor_Full. Spawns HOB_RuntimeGameModeServices at GAME (see SCR_BaseGameMode_HOBBootstrap).
class HOB_WorldSimGameModeComponent : SCR_BaseGameModeComponent
{
	[Attribute(defvalue: "1", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_IntegrationMode), desc: "STANDALONE = local/offline; VPS = live WorldSim API")]
	HOB_IntegrationMode m_eIntegrationMode;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_WorldSimPlaytestProfile), desc: "LOCAL_READONLY = 127.0.0.1 API, state poll only, no presence apply")]
	HOB_WorldSimPlaytestProfile m_ePlaytestProfile;

	[Attribute("", UIWidgets.EditBox, "Override WorldSim base URL when playtest profile is LOCAL_*")]
	string m_sWorldSimBaseUrlOverride;

	[Attribute("0", UIWidgets.CheckBox, desc: "Override crate/fleet runtime enable (feature profile scripts)")]
	bool m_bFeatureOverrideAmenities;

	[Attribute("0", UIWidgets.CheckBox, desc: "When override set: enable BaseCrate + Fleet respawn managers")]
	bool m_bFeatureEnableAmenities;

	[Attribute("0", UIWidgets.CheckBox, desc: "Override state poll (feature profile scripts)")]
	bool m_bFeatureOverrideStatePoll;

	[Attribute("0", UIWidgets.CheckBox, desc: "When override set: poll /state /economy /relations")]
	bool m_bFeatureEnableStatePoll;

	[Attribute("0", UIWidgets.CheckBox, desc: "Override presence poll mode (feature profile scripts)")]
	bool m_bFeatureOverridePresenceMode;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, enums: ParamEnumArray.FromEnum(HOB_FeatureRunMode), desc: "When override set: presence poll source")]
	HOB_FeatureRunMode m_eFeaturePresenceMode;

	[Attribute("0", UIWidgets.CheckBox, desc: "Override presence apply (feature profile scripts)")]
	bool m_bFeatureOverridePresenceApply;

	[Attribute("0", UIWidgets.CheckBox, desc: "When override set: spawn actors/sites from VPS presence")]
	bool m_bFeatureEnablePresenceApply;

	[Attribute("0", UIWidgets.CheckBox, desc: "Override door registry + auto-lock integration")]
	bool m_bFeatureOverrideDoors;

	[Attribute("0", UIWidgets.CheckBox, desc: "When override set: enable door stack (needs Breachable Doors mod)")]
	bool m_bFeatureEnableDoors;

	HOB_IntegrationMode GetIntegrationMode()
	{
		return m_eIntegrationMode;
	}

	HOB_WorldSimPlaytestProfile GetPlaytestProfile()
	{
		return m_ePlaytestProfile;
	}

	void ApplyToServicesEntity(IEntity servicesEntity)
	{
		if (!servicesEntity)
			return;

		HOB_IntegrationConfigComponent integration = HOB_IntegrationConfigComponent.Cast(
			servicesEntity.FindComponent(HOB_IntegrationConfigComponent));
		if (!integration)
			return;

		integration.m_eMode = m_eIntegrationMode;

		if (m_ePlaytestProfile == HOB_WorldSimPlaytestProfile.LOCAL_READONLY
			|| m_ePlaytestProfile == HOB_WorldSimPlaytestProfile.LOCAL_AMENITIES)
		{
			integration.m_eMode = HOB_IntegrationMode.VPS;
			if (m_sWorldSimBaseUrlOverride != string.Empty)
				integration.m_sWorldSimBaseUrl = m_sWorldSimBaseUrlOverride;
			else
				integration.m_sWorldSimBaseUrl = "http://127.0.0.1:8795";
			integration.m_ePresenceMode = HOB_FeatureRunMode.HOB_FEATURE_OFF;
			integration.m_bEnablePresenceApply = false;
			integration.m_bEnableStatePoll = true;
			integration.m_bWorldSimDebugVerbose = true;
		}

		if (m_ePlaytestProfile == HOB_WorldSimPlaytestProfile.LOCAL_AMENITIES)
		{
			HOB_BaseCrateManagerComponent crates = HOB_BaseCrateManagerComponent.Cast(
				servicesEntity.FindComponent(HOB_BaseCrateManagerComponent));
			if (crates)
			{
				crates.m_bEnableCrateSpawn = true;
				crates.EnsureRuntimeEnabled();
			}

			HOB_VehicleRespawnManagerComponent fleet = HOB_VehicleRespawnManagerComponent.Cast(
				servicesEntity.FindComponent(HOB_VehicleRespawnManagerComponent));
			if (fleet)
			{
				fleet.m_bEnableFleetSpawn = true;
				fleet.EnsureRuntimeEnabled();
			}
		}

		HOB_AutoDoorLockManagerComponent doors = HOB_AutoDoorLockManagerComponent.Cast(
			servicesEntity.FindComponent(HOB_AutoDoorLockManagerComponent));
		if (doors)
		{
			doors.m_bEnableDoorIntegration = false;
			doors.m_bEnableDoorLockScan = false;
			doors.m_bEnablePresenceSiteBinding = false;
		}

		HOB_DoorRegistryComponent doorRegistry = HOB_DoorRegistryComponent.Cast(
			servicesEntity.FindComponent(HOB_DoorRegistryComponent));
		if (doorRegistry)
			doorRegistry.m_bEnabled = false;

		if (m_bFeatureOverrideAmenities)
		{
			HOB_BaseCrateManagerComponent cratesOverride = HOB_BaseCrateManagerComponent.Cast(
				servicesEntity.FindComponent(HOB_BaseCrateManagerComponent));
			if (cratesOverride)
			{
				cratesOverride.m_bEnableCrateSpawn = m_bFeatureEnableAmenities;
				if (m_bFeatureEnableAmenities)
					cratesOverride.EnsureRuntimeEnabled();
			}

			HOB_VehicleRespawnManagerComponent fleetOverride = HOB_VehicleRespawnManagerComponent.Cast(
				servicesEntity.FindComponent(HOB_VehicleRespawnManagerComponent));
			if (fleetOverride)
			{
				fleetOverride.m_bEnableFleetSpawn = m_bFeatureEnableAmenities;
				if (m_bFeatureEnableAmenities)
					fleetOverride.EnsureRuntimeEnabled();
			}
		}

		if (m_bFeatureOverrideStatePoll)
			integration.m_bEnableStatePoll = m_bFeatureEnableStatePoll;

		if (m_bFeatureOverridePresenceMode)
			integration.m_ePresenceMode = m_eFeaturePresenceMode;

		if (m_bFeatureOverridePresenceApply)
			integration.m_bEnablePresenceApply = m_bFeatureEnablePresenceApply;

		if (m_bFeatureOverrideDoors)
		{
			if (doors)
			{
				doors.m_bEnableDoorIntegration = m_bFeatureEnableDoors;
				doors.m_bEnableDoorLockScan = m_bFeatureEnableDoors;
				doors.m_bEnablePresenceSiteBinding = m_bFeatureEnableDoors;
			}
			if (doorRegistry)
				doorRegistry.m_bEnabled = m_bFeatureEnableDoors;
		}

		string modeLabel = "STANDALONE";
		if (integration.m_eMode == HOB_IntegrationMode.VPS)
			modeLabel = "VPS";

		string profileLabel = "NONE";
		if (m_ePlaytestProfile == HOB_WorldSimPlaytestProfile.LOCAL_READONLY)
			profileLabel = "LOCAL_READONLY";
		else if (m_ePlaytestProfile == HOB_WorldSimPlaytestProfile.LOCAL_AMENITIES)
			profileLabel = "LOCAL_AMENITIES";

		Print(string.Format("[HOB] RuntimeGameModeServices: integration=%1 profile=%2 url=%3 (from WorldSimGameMode)",
			modeLabel, profileLabel, integration.m_sWorldSimBaseUrl));
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		string modeLabel = "STANDALONE";
		if (m_eIntegrationMode == HOB_IntegrationMode.VPS)
			modeLabel = "VPS";

		if (HOB_DeferredWorldSimRegistry.IsDeferring())
		{
			Print(string.Format("[HOB] WorldSimGameMode: configured ({0}) — activation deferred until join stable", modeLabel));
			return;
		}

		Print(string.Format("[HOB] WorldSimGameMode: active (integration={0})", modeLabel));
		GetGame().GetCallqueue().CallLater(TrySpawnRuntimeServices, 500, false);
	}

	protected void TrySpawnRuntimeServices()
	{
		if (!Replication.IsServer())
			return;

		if (HOB_DeferredWorldSimRegistry.IsDeferring())
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode)
		{
			GetGame().GetCallqueue().CallLater(TrySpawnRuntimeServices, 500, false);
			return;
		}

		HOB_PlaytestPlayerSpawnComponent playtest = HOB_PlaytestPlayerSpawnComponent.Cast(
			gameMode.FindComponent(HOB_PlaytestPlayerSpawnComponent));
		if (playtest && playtest.ShouldSkipRuntimeServices())
			return;

		HOB_RuntimeGameModeServicesSpawner.SpawnServer(this);
	}
}
