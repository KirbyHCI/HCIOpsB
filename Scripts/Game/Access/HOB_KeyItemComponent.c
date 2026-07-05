[ComponentEditorProps(category: "HOB/Access", description: "Marks an inventory item as a door key.")]
class HOB_KeyItemComponentClass : ScriptComponentClass
{
}

class HOB_KeyItemComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, "Door key id")]
	string m_sKeyId;

	[Attribute("0", UIWidgets.EditBox, "Breachable Doors lock id (matches ICR_LockComponent)")]
	float m_fBdLockId;

	string GetKeyId()
	{
		return m_sKeyId;
	}

	float GetBdLockId()
	{
		return m_fBdLockId;
	}

	void SetKeyId(string keyId)
	{
		m_sKeyId = keyId;
	}

	void SetBdLockId(float lockId)
	{
		m_fBdLockId = lockId;
	}

	static bool UserHasKey(IEntity user, string keyId)
	{
		if (!user || keyId.IsEmpty())
			return false;

		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(user.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		autoptr array<IEntity> items = new array<IEntity>;
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (!item)
				continue;
			HOB_KeyItemComponent keyComp = HOB_KeyItemComponent.Cast(item.FindComponent(HOB_KeyItemComponent));
			if (!keyComp)
				continue;
			if (keyComp.GetKeyId() == keyId)
				return true;
		}

		return false;
	}

	static bool UserHasBdLock(IEntity user, float lockId)
	{
		if (!user || lockId == 0)
			return false;

		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(user.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		autoptr array<IEntity> items = new array<IEntity>;
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (!item)
				continue;

			HOB_KeyItemComponent hobKey = HOB_KeyItemComponent.Cast(item.FindComponent(HOB_KeyItemComponent));
			if (hobKey && hobKey.GetBdLockId() == lockId)
				return true;
		}

		return false;
	}
}

