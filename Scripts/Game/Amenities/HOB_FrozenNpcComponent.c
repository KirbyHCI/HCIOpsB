[EntityEditorProps(category: "HOB/Amenities", description: "Freezes a placed character — no AI, no movement (quartermaster / clerk prop).")]
class HOB_FrozenNpcComponentClass : ScriptComponentClass
{
}

class HOB_FrozenNpcComponent : ScriptComponent
{
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		HOB_AIHelper.KeepStationary(owner);
	}
}
