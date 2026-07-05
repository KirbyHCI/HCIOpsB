[EntityEditorProps(category: "HOB/Amenities", description: "Marks a layer-placed fleet vehicle for destroy/idle respawn at this spot.")]
class HOB_PlacedFleetVehicleComponentClass : ScriptComponentClass
{
}

class HOB_PlacedFleetVehicleComponent : ScriptComponent
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Respawn prefab override (empty = use placed vehicle prefab)", "et")]
	protected ResourceName m_rRespawnPrefab;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		ResourceName prefab = ResolvePrefab(owner);
		if (prefab == ResourceName.Empty)
		{
			Print("[HOB] PlacedFleetVehicle: could not resolve prefab — set Respawn Prefab on component", LogLevel.WARNING);
			return;
		}

		vector transform[4];
		owner.GetWorldTransform(transform);
		HOB_PlacedAmenityRegistry.RegisterFleetVehicle(owner, prefab, transform);
		Print(string.Format("[HOB] PlacedFleetVehicle: registered %1 at %2", prefab, owner.GetOrigin().ToString()));
	}

	override void OnDelete(IEntity owner)
	{
		HOB_PlacedAmenityRegistry.UnregisterFleetVehicle(owner);
		super.OnDelete(owner);
	}

	protected ResourceName ResolvePrefab(IEntity owner)
	{
		if (m_rRespawnPrefab != ResourceName.Empty)
			return m_rRespawnPrefab;

		EntityPrefabData prefabData = owner.GetPrefabData();
		if (!prefabData)
			return ResourceName.Empty;

		return prefabData.GetPrefabName();
	}
}
