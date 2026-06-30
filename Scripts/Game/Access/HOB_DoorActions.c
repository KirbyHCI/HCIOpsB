//! Door interaction user actions for HOB lock/key layer.
class HOB_UnlockDoorAction : ScriptedUserAction
{
	override bool GetActionNameScript(out string outName)
	{
		outName = "Use key";
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!Replication.IsServer() || !user)
			return false;

		HOB_DoorLockComponent lockComp = HOB_DoorLockComponent.Cast(GetOwner().FindComponent(HOB_DoorLockComponent));
		if (!lockComp || !lockComp.IsLocked())
			return false;

		string keyId = lockComp.GetKeyId();
		if (keyId.IsEmpty())
			return true;
		return HOB_KeyItemComponent.UserHasKey(user, keyId);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		HOB_DoorLockComponent lockComp = HOB_DoorLockComponent.Cast(GetOwner().FindComponent(HOB_DoorLockComponent));
		if (!lockComp)
			return;
		lockComp.TryUnlock(pUserEntity, "user_action_key");
	}
}

class HOB_BreachDoorAction : ScriptedUserAction
{
	override bool GetActionNameScript(out string outName)
	{
		outName = "Breach door";
		return true;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (!Replication.IsServer() || !user)
			return false;
		HOB_DoorLockComponent lockComp = HOB_DoorLockComponent.Cast(GetOwner().FindComponent(HOB_DoorLockComponent));
		return lockComp && lockComp.IsLocked();
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		HOB_DoorLockComponent lockComp = HOB_DoorLockComponent.Cast(GetOwner().FindComponent(HOB_DoorLockComponent));
		if (!lockComp)
			return;
		lockComp.TryBreach("user_action_breach");
	}
}

