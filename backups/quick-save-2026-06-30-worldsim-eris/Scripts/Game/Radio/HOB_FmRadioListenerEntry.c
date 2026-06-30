//! Static FM listener slot for terminals, hubs, and wired speakers.
class HOB_FmRadioListenerEntry : Managed
{
	IEntity m_Entity;
	float m_fRadiusM;

	void HOB_FmRadioListenerEntry(IEntity entity, float radiusM)
	{
		m_Entity = entity;
		m_fRadiusM = radiusM;
	}
}
