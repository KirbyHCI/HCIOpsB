//! Default FM eligibility for wheeled HCI fleet vehicles.
class HOB_VehicleFmRadioHelper
{
	protected static ref array<string> s_aExemptSubstrings;

	static bool IsEligibleFmVehicle(IEntity vehicle)
	{
		if (!vehicle)
			return false;

		VehicleControllerComponent vehicleController =
			VehicleControllerComponent.Cast(vehicle.FindComponent(VehicleControllerComponent));
		if (!vehicleController)
			return false;

		SCR_BaseCompartmentManagerComponent compartmentManager =
			SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!compartmentManager)
			return false;

		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (!prefabData)
			return false;

		string prefabPath = prefabData.GetPrefabName();
		prefabPath.ToLower();

		EnsureExemptSubstrings();
		foreach (string substring : s_aExemptSubstrings)
		{
			if (substring != string.Empty && prefabPath.Contains(substring))
				return false;
		}

		return true;
	}

	static bool IsRoadFmVehicle(IEntity vehicle)
	{
		if (!IsEligibleFmVehicle(vehicle))
			return false;

		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (!prefabData)
			return false;

		string prefabPath = prefabData.GetPrefabName();
		prefabPath.ToLower();

		if (prefabPath.Contains("boat") || prefabPath.Contains("ship") || prefabPath.Contains("naval")
			|| prefabPath.Contains("heli") || prefabPath.Contains("helicopter")
			|| prefabPath.Contains("aircraft") || prefabPath.Contains("plane") || prefabPath.Contains("jet"))
			return false;

		return true;
	}

	static bool IsHciFleetVehicle(IEntity vehicle)
	{
		if (!vehicle)
			return false;

		EntityPrefabData prefabData = vehicle.GetPrefabData();
		if (!prefabData)
			return false;

		string prefabPath = prefabData.GetPrefabName();
		prefabPath.ToLower();

		if (prefabPath.Contains("hfb_pmc") || prefabPath.Contains("hci_pmc")
			|| prefabPath.Contains("gatoma") || prefabPath.Contains("hci_fleet")
			|| prefabPath.Contains("hci_security") || prefabPath.Contains("hci_sedan"))
			return true;

		return false;
	}

	static void NotifyVehicleSpawned(IEntity vehicle)
	{
		if (!vehicle)
			return;

		if (IsRoadFmVehicle(vehicle) || IsHciFleetVehicle(vehicle))
			HOB_VehicleBulletinRadioRegistry.Register(vehicle);
	}

	protected static void EnsureExemptSubstrings()
	{
		if (s_aExemptSubstrings)
			return;

		s_aExemptSubstrings = new array<string>;
		string raw = "bicycle;bike;motorcycle;moped;atv;quad;kayak;canoe;"
			+ "parachute;wreck;trailer;turret;mortar;artillery;howitzer;launcher;sam;lifeboat";

		array<string> tokens = new array<string>;
		raw.Split(";", tokens, true);

		foreach (string token : tokens)
		{
			token.Trim();
			token.ToLower();
			if (token != string.Empty)
				s_aExemptSubstrings.Insert(token);
		}
	}
}
