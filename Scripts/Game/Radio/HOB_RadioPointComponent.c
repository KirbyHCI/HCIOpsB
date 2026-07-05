[EntityEditorProps(category: "HOB/Radio", description: "Mark any placed prop: ERIS dispatch desk, FM receiver, or both.")]
class HOB_RadioPointComponentClass : ScriptComponentClass
{
}

//! Add to any world prop — set Role text to ERIS, FM, or BOTH.
class HOB_RadioPointComponent : ScriptComponent
{
	[Attribute("ERIS", UIWidgets.EditBox, "Role: ERIS | FM | BOTH")]
	protected string m_sRole;

	[Attribute("28", UIWidgets.EditBox, "Listen radius (m)")]
	protected float m_fListenRadiusM;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer() || !owner)
			return;

		string role = m_sRole;
		role.ToUpper();
		role.Trim();

		bool eris = RoleIncludesEris(role);
		bool fm = RoleIncludesFm(role);
		if (!eris && !fm)
		{
			Print(string.Format("[HOB] RadioPoint: ignored unknown role '%1' on %2 — use ERIS, FM, or BOTH", m_sRole, owner.GetName()));
			return;
		}

		float radius = Math.Max(5.0, m_fListenRadiusM);
		HOB_VehicleBulletinRadioRegistry.RegisterListener(owner, radius);

		string roles = "";
		if (eris)
			roles = "ERIS";
		if (fm)
		{
			if (roles != "")
				roles = roles + "+FM";
			else
				roles = "FM";
		}

		Print(string.Format("[HOB] RadioPoint: %1 registered at %2 (r=%3m)", roles, owner.GetOrigin().ToString(), Math.Round(radius)));
	}

	protected bool RoleIncludesEris(string roleUpper)
	{
		return roleUpper == "ERIS" || roleUpper == "BOTH" || roleUpper.Contains("ERIS");
	}

	protected bool RoleIncludesFm(string roleUpper)
	{
		return roleUpper == "FM" || roleUpper == "BOTH" || roleUpper.Contains("FM");
	}
}
