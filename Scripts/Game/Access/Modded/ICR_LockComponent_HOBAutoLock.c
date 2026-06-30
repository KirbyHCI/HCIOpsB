//! Stable lock-id assignment for Breachable Doors (BD GameComponent has no moddable init hook).
modded class ICR_LockComponent
{
	void HOB_AssignLockId(float lockId)
	{
		f_lockID = lockId;
		Replication.BumpMe();
	}
}
