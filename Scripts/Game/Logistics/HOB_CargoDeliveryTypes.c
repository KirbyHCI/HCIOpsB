enum HOB_CargoDeliveryState
{
	IN_TRANSIT,
	UNLOADING,
	COMPLETE
}

enum HOB_CargoAmbushKind
{
	REBEL,
	SYNDICATE
}

enum HOB_CargoAmbushState
{
	PENDING,
	ACTIVE,
	ESCALATED,
	RESOLVED
}

class HOB_CargoDeliveryDestination : Managed
{
	string m_sSiteId;
	string m_sLabel;
	string m_sThemeKind;
	string m_sOrg;
	vector m_vPos;
	bool m_bFromWorldSim;

	void HOB_CargoDeliveryDestination(
		string siteId,
		string label,
		vector pos,
		bool fromWorldSim,
		string themeKind = "",
		string org = "")
	{
		m_sSiteId = siteId;
		m_sLabel = label;
		m_vPos = pos;
		m_bFromWorldSim = fromWorldSim;
		m_sThemeKind = themeKind;
		m_sOrg = org;
	}
}

class HOB_CargoAmbushPlan : Managed
{
	HOB_CargoAmbushKind m_eKind;
	HOB_CargoAmbushState m_eState;
	vector m_vAmbushPos;
	float m_fHeadingDeg;
	string m_sSourceId;
	ref array<IEntity> m_aUnits;
	ref array<float> m_aUnitHealthBaseline;
	IEntity m_Vehicle;
	bool m_bUnitsSpawned;
	bool m_bDestroyIntent;
	bool m_bWarningShown;
	bool m_bEscalated;
	bool m_bInBlockZone;
	bool m_bStoppedInBlock;
	bool m_bCargoTaken;
	float m_fTruckHealthBaseline;
	float m_fBlockEnteredAtS;
	float m_fFastThroughSinceS;

	void HOB_CargoAmbushPlan(HOB_CargoAmbushKind kind, vector ambushPos, float headingDeg)
	{
		m_eKind = kind;
		m_eState = HOB_CargoAmbushState.PENDING;
		m_vAmbushPos = ambushPos;
		m_fHeadingDeg = headingDeg;
		m_aUnits = new array<IEntity>;
		m_aUnitHealthBaseline = new array<float>;
		m_fFastThroughSinceS = -1;
		m_fBlockEnteredAtS = -1;
	}
}

class HOB_CargoDeliveryJob : Managed
{
	IEntity m_Truck;
	ref HOB_CargoDeliveryDestination m_Destination;
	SCR_MapMarkerBase m_Marker;
	HOB_CargoDeliveryState m_eState;
	ref array<IEntity> m_aReceiverWorkers;
	ref array<vector> m_aReceiverHomePos;
	bool m_bReceiverWorkersSpawned;
	vector m_vPickupPos;
	ref HOB_CargoAmbushPlan m_Ambush;

	void HOB_CargoDeliveryJob(
		IEntity truck,
		HOB_CargoDeliveryDestination destination,
		SCR_MapMarkerBase marker,
		vector pickupPos)
	{
		m_Truck = truck;
		m_Destination = destination;
		m_Marker = marker;
		m_vPickupPos = pickupPos;
		m_eState = HOB_CargoDeliveryState.IN_TRANSIT;
		m_aReceiverWorkers = new array<IEntity>;
		m_aReceiverHomePos = new array<vector>;
		m_bReceiverWorkersSpawned = false;
	}
}
