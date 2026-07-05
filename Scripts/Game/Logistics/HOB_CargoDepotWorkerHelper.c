class HOB_CargoDepotWorkerHelper
{
	protected static const float LOAD_STEP_M = 1.8;
	protected static const float UNLOAD_STEP_M = 1.8;

	static void SpawnLoiterWorkers(
		IEntity depot,
		int count,
		ResourceName workerPrefab,
		notnull array<IEntity> outWorkers,
		notnull array<vector> outHomePositions)
	{
		if (!depot)
			return;

		vector base = depot.GetOrigin();
		vector mat[4];
		depot.GetWorldTransform(mat);
		vector angles = Math3D.MatrixToAngles(mat);
		float heading = angles[1];

		SpawnLoiterWorkersAtPos(base, heading, count, workerPrefab, outWorkers, outHomePositions);
	}

	static void SpawnLoiterWorkersAtPos(
		vector basePos,
		float headingDeg,
		int count,
		ResourceName workerPrefab,
		notnull array<IEntity> outWorkers,
		notnull array<vector> outHomePositions)
	{
		outWorkers.Clear();
		outHomePositions.Clear();
		if (count <= 0)
			return;

		ResourceName prefab = workerPrefab;
		if (prefab == ResourceName.Empty)
			prefab = ResolveWorkerPrefab();

		for (int i = 0; i < count; i++)
		{
			float side = 1.0;
			if (i % 2 == 1)
				side = -1.0;

			vector offset = Vector(side * 2.0, 0, -1.0 - (i * 0.9));
			offset = RotateOffset(offset, headingDeg);
			vector spawnPos = basePos + offset;
			spawnPos[1] = GetGame().GetWorld().GetSurfaceY(spawnPos[0], spawnPos[2]) + 0.05;

			IEntity worker = SpawnWorker(prefab, spawnPos, headingDeg + side * 30.0);
			if (!worker)
				continue;

			outWorkers.Insert(worker);
			outHomePositions.Insert(spawnPos);
			HOB_AIHelper.KeepStationary(worker);
		}
	}

	static void BeginLoadingVisual(notnull array<IEntity> workers, vector truckLoadPos)
	{
		BeginTruckApproachVisual(workers, truckLoadPos, LOAD_STEP_M);
	}

	static void BeginUnloadVisual(notnull array<IEntity> workers, vector truckUnloadPos)
	{
		BeginTruckApproachVisual(workers, truckUnloadPos, UNLOAD_STEP_M);
	}

	protected static void BeginTruckApproachVisual(
		notnull array<IEntity> workers,
		vector truckPos,
		float stepM)
	{
		foreach (IEntity worker : workers)
		{
			if (!worker)
				continue;

			CharacterControllerComponent ctrl =
				CharacterControllerComponent.Cast(worker.FindComponent(CharacterControllerComponent));
			if (ctrl)
				ctrl.SetCanMove(true);
		}

		GetGame().GetCallqueue().CallLater(TickApproachStep, 600, false, workers, truckPos, stepM, 0);
	}

	protected static void TickApproachStep(
		array<IEntity> workers,
		vector truckPos,
		float stepM,
		int step)
	{
		if (!workers || workers.IsEmpty())
			return;

		bool anyMoving = false;
		foreach (IEntity worker : workers)
		{
			if (!worker)
				continue;

			vector pos = worker.GetOrigin();
			vector dir = truckPos - pos;
			dir[1] = 0;
			float dist = dir.Length();
			if (dist > 1.5)
			{
				HOB_AIHelper.MoveToward(worker, truckPos, stepM);
				anyMoving = true;
			}
			else
			{
				HOB_AIHelper.KeepStationary(worker);
			}
		}

		if (step >= 12 || !anyMoving)
			return;

		GetGame().GetCallqueue().CallLater(TickApproachStep, 600, false, workers, truckPos, stepM, step + 1);
	}

	static void ReturnWorkersHome(notnull array<IEntity> workers, notnull array<vector> homePositions)
	{
		for (int i = 0; i < workers.Count(); i++)
		{
			IEntity worker = workers[i];
			if (!worker)
				continue;

			vector home = homePositions[i];
			worker.SetOrigin(home);
			HOB_AIHelper.KeepStationary(worker);
		}
	}

	protected static ResourceName ResolveWorkerPrefab()
	{
		HOB_SpawnCatalogComponent catalog = HOB_SpawnCatalogComponent.Get();
		if (catalog && catalog.m_rBusinessCivilianPrefab != ResourceName.Empty)
			return catalog.m_rBusinessCivilianPrefab;

		return "{9A7C4D1F00000141}Prefabs/Characters/Civ/HFB_Civ_Local_Business.et";
	}

	protected static IEntity SpawnWorker(ResourceName prefab, vector pos, float yawDeg)
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;

		EntitySpawnParams params = new EntitySpawnParams();
		Math3D.MatrixIdentity4(params.Transform);
		vector angles = Vector(yawDeg, 0, 0);
		Math3D.AnglesToMatrix(angles, params.Transform);
		params.Transform[3] = pos;

		return GetGame().SpawnEntityPrefab(resource, GetGame().GetWorld(), params);
	}

	protected static vector RotateOffset(vector offset, float yawDeg)
	{
		float rad = yawDeg * Math.DEG2RAD;
		float cosA = Math.Cos(rad);
		float sinA = Math.Sin(rad);
		float x = offset[0] * cosA - offset[2] * sinA;
		float z = offset[0] * sinA + offset[2] * cosA;
		return Vector(x, offset[1], z);
	}
}
