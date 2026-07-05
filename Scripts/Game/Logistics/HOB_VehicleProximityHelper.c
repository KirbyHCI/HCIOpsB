class HOB_VehicleProximityHelper
{
	protected static ref array<IEntity> s_aScanResults;

	static IEntity FindNearestM923(vector origin, float radiusM)
	{
		if (!s_aScanResults)
			s_aScanResults = new array<IEntity>;

		s_aScanResults.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(
			origin,
			radiusM,
			null,
			CollectM923Entity,
			EQueryEntitiesFlags.DYNAMIC
		);

		IEntity best;
		float bestDist = radiusM;
		foreach (IEntity ent : s_aScanResults)
		{
			if (!ent)
				continue;

			float dist = vector.Distance(origin, ent.GetOrigin());
			if (dist <= bestDist)
			{
				bestDist = dist;
				best = ent;
			}
		}

		return best;
	}

	static IEntity ResolvePlayerVehicle(IEntity user, vector depotOrigin, float radiusM)
	{
		if (!user)
			return null;

		SCR_CompartmentAccessComponent access =
			SCR_CompartmentAccessComponent.Cast(user.FindComponent(SCR_CompartmentAccessComponent));
		if (access)
		{
			IEntity vehicle = access.GetVehicle();
			if (vehicle && HFB_M923LogisticsHelper.IsM923Transport(vehicle))
				return vehicle;
		}

		return FindNearestM923(depotOrigin, radiusM);
	}

	protected static bool CollectM923Entity(IEntity entity)
	{
		if (!entity || !s_aScanResults)
			return true;

		if (HFB_M923LogisticsHelper.IsM923Transport(entity))
			s_aScanResults.Insert(entity);

		return true;
	}
}
