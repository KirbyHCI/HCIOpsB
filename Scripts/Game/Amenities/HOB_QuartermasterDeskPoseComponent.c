[EntityEditorProps(category: "HOB/Amenities", description: "Desk pose for quartermaster NPC — lean forward, frozen, no AI.")]
class HOB_QuartermasterDeskPoseComponentClass : ScriptComponentClass
{
}

class HOB_QuartermasterDeskPoseComponent : ScriptComponent
{
	[Attribute("24", UIWidgets.EditBox, "Forward lean degrees (pitch) over desk")]
	protected float m_fLeanForwardDeg;

	[Attribute("0.15", UIWidgets.EditBox, "Lower origin toward desk surface (m)")]
	protected float m_fDropHeightM;

	protected bool m_bCapturedBaseTransform;
	protected vector m_aBaseTransform[4];

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(ApplyDeskPose, 350, false, owner);
		GetGame().GetCallqueue().CallLater(ApplyDeskPose, 1200, false, owner);
		GetGame().GetCallqueue().CallLater(ApplyDeskPose, 2600, false, owner);
	}

	protected void ApplyDeskPose(IEntity owner)
	{
		if (!owner || SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		HOB_AIHelper.KeepStationary(owner);

		if (!m_bCapturedBaseTransform)
		{
			owner.GetWorldTransform(m_aBaseTransform);
			m_bCapturedBaseTransform = true;
		}

		vector posed[4];
		for (int i = 0; i < 4; i++)
			posed[i] = m_aBaseTransform[i];

		vector angles = Math3D.MatrixToAngles(posed);
		// Lean must be applied on pitch, not yaw.
		angles[0] = angles[0] + m_fLeanForwardDeg;
		Math3D.AnglesToMatrix(angles, posed);
		posed[3][1] = m_aBaseTransform[3][1] - m_fDropHeightM;

		owner.SetWorldTransform(posed);
	}
}
