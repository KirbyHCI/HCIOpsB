[EntityEditorProps(category: "HOB/Radio", description: "Registers a static desk radio as ERIS/FM listener host for nearby players.")]
class HOB_DeskCommsRadioComponentClass : ScriptComponentClass
{
}

class HOB_DeskCommsRadioComponent : ScriptComponent
{
	[Attribute("28", UIWidgets.EditBox, "Listener radius meters")]
	protected float m_fListenerRadiusM;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer() || !owner)
			return;

		HOB_VehicleBulletinRadioRegistry.RegisterListener(owner, Math.Max(5.0, m_fListenerRadiusM));
		Print(string.Format("[HOB] DeskCommsRadio: listener registered at %1 (r=%2m)", owner.GetOrigin().ToString(), Math.Round(Math.Max(5.0, m_fListenerRadiusM))));
	}

	override void OnDelete(IEntity owner)
	{
		// Registry purges invalid entries; no explicit unregister API for listeners.
		super.OnDelete(owner);
	}
}
