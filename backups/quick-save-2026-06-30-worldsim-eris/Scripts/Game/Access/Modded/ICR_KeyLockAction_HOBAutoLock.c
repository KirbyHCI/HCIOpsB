//! Bridge HOB inventory keys into Breachable Doors key-lock actions.
modded class ICR_KeyLockAction
{
	protected IEntity HOB_ResolveDoorEntity(IEntity owner)
	{
		if (!owner)
			return null;

		if (owner.FindComponent(BaseDoorComponent))
			return owner;

		IEntity parent = owner.GetParent();
		if (parent && parent.FindComponent(BaseDoorComponent))
			return parent;

		return owner;
	}

	protected float HOB_ResolveDoorLockId(IEntity doorEntity)
	{
		if (!doorEntity)
			return 0;

		ICR_LockComponent lockComp = ICR_LockComponent.Cast(doorEntity.FindComponent(ICR_LockComponent));
		if (!lockComp)
			return 0;

		return lockComp.getLockID();
	}

	protected void HOB_UnlockDoor(IEntity doorEntity)
	{
		if (!doorEntity)
			return;

		BaseDoorComponent doorComp = BaseDoorComponent.Cast(doorEntity.FindComponent(BaseDoorComponent));
		if (doorComp)
			doorComp.SetLockDestroyed();
	}

	override bool CanBePerformedScript(IEntity user)
	{
		if (super.CanBePerformedScript(user))
			return true;

		IEntity door = HOB_ResolveDoorEntity(GetOwner());
		float lockId = HOB_ResolveDoorLockId(door);
		if (lockId == 0)
			return false;

		return HOB_KeyItemComponent.UserHasBdLock(user, lockId);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (super.CanBePerformedScript(pUserEntity))
		{
			super.PerformAction(pOwnerEntity, pUserEntity);
			return;
		}

		IEntity door = HOB_ResolveDoorEntity(pOwnerEntity);
		float lockId = HOB_ResolveDoorLockId(door);
		if (!HOB_KeyItemComponent.UserHasBdLock(pUserEntity, lockId))
			return;

		HOB_UnlockDoor(door);
	}
}
