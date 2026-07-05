[EntityEditorProps(category: "HOB/Amenities", description: "Marks a layer-placed crate/locker for issued-gear provisioning.")]
class HOB_PlacedGearCrateComponentClass : ScriptComponentClass
{
}

class HOB_PlacedGearCrateComponent : ScriptComponent
{
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		HOB_PlacedAmenityRegistry.RegisterGearCrate(owner);
		Print(string.Format("[HOB] PlacedGearCrate: registered %1 at %2", owner.GetName(), owner.GetOrigin().ToString()));
	}

	override void OnDelete(IEntity owner)
	{
		HOB_PlacedAmenityRegistry.UnregisterGearCrate(owner);
		super.OnDelete(owner);
	}
}
