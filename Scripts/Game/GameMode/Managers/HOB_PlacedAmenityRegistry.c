//! Runtime registry for gear crates and fleet vehicles placed on the world layer in Workbench.
class HOB_PlacedFleetRecord
{
	IEntity m_Entity;
	ResourceName m_Prefab;
	vector m_aTransform[4];

	void HOB_PlacedFleetRecord(IEntity entity, ResourceName prefab, vector transform[4])
	{
		m_Entity = entity;
		m_Prefab = prefab;
		HOB_PlacedAmenityRegistry.CopyMatrix4(transform, m_aTransform);
	}
}

class HOB_PlacedAmenityRegistry
{
	protected static ref array<IEntity> s_aGearCrates;
	protected static ref array<ref HOB_PlacedFleetRecord> s_aFleetRecords;

	static void CopyMatrix4(vector src[4], out vector dst[4])
	{
		for (int i = 0; i < 4; i++)
			dst[i] = src[i];
	}

	static void RegisterGearCrate(IEntity crate)
	{
		if (!crate)
			return;

		EnsureGearCrates();
		if (s_aGearCrates.Contains(crate))
			return;

		s_aGearCrates.Insert(crate);
	}

	static void UnregisterGearCrate(IEntity crate)
	{
		if (!s_aGearCrates || !crate)
			return;

		int idx = s_aGearCrates.Find(crate);
		if (idx >= 0)
			s_aGearCrates.Remove(idx);
	}

	static void RegisterFleetVehicle(IEntity vehicle, ResourceName prefab, vector transform[4])
	{
		if (!vehicle || prefab == ResourceName.Empty)
			return;

		EnsureFleetRecords();

		foreach (HOB_PlacedFleetRecord existing : s_aFleetRecords)
		{
			if (existing && existing.m_Entity == vehicle)
				return;
		}

		s_aFleetRecords.Insert(new HOB_PlacedFleetRecord(vehicle, prefab, transform));
	}

	static void UnregisterFleetVehicle(IEntity vehicle)
	{
		if (!s_aFleetRecords || !vehicle)
			return;

		for (int i = s_aFleetRecords.Count() - 1; i >= 0; i--)
		{
			HOB_PlacedFleetRecord record = s_aFleetRecords[i];
			if (record && record.m_Entity == vehicle)
				s_aFleetRecords.Remove(i);
		}
	}

	static array<IEntity> GetGearCrates()
	{
		EnsureGearCrates();
		return s_aGearCrates;
	}

	static array<ref HOB_PlacedFleetRecord> GetFleetRecords()
	{
		EnsureFleetRecords();
		return s_aFleetRecords;
	}

	static void ClearAll()
	{
		if (s_aGearCrates)
			s_aGearCrates.Clear();
		if (s_aFleetRecords)
			s_aFleetRecords.Clear();
	}

	protected static void EnsureGearCrates()
	{
		if (!s_aGearCrates)
			s_aGearCrates = new array<IEntity>;
	}

	protected static void EnsureFleetRecords()
	{
		if (!s_aFleetRecords)
			s_aFleetRecords = new array<ref HOB_PlacedFleetRecord>;
	}
}
