class HOB_MapMarkerHelper
{
	protected static const int ICON_DELIVER = 31;
	protected static const int COLOR_CYAN = 8;

	static SCR_MapMarkerBase SpawnDeliveryMarker(vector worldPos, string text)
	{
		SCR_MapMarkerManagerComponent markerMgr = SCR_MapMarkerManagerComponent.GetInstance();
		if (!markerMgr)
			return null;

		vector surface = worldPos;
		surface[1] = GetGame().GetWorld().GetSurfaceY(surface[0], surface[2]) + 0.05;

		int mapX = Math.Round(surface[0]);
		int mapZ = Math.Round(surface[2]);
		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetWorldPos(mapX, mapZ);
		marker.SetCustomText(text);
		marker.SetIconEntry(ICON_DELIVER);
		marker.SetColorEntry(COLOR_CYAN);
		markerMgr.InsertStaticMarker(marker, false, true);
		return marker;
	}

	static void RemoveMarker(SCR_MapMarkerBase marker)
	{
		if (!marker)
			return;

		SCR_MapMarkerManagerComponent markerMgr = SCR_MapMarkerManagerComponent.GetInstance();
		if (!markerMgr)
			return;

		markerMgr.RemoveStaticMarker(marker);
	}
}
