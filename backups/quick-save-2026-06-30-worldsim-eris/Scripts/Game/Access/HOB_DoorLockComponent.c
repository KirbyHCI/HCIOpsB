[ComponentEditorProps(category: "HOB/Access", description: "Door lock with key ownership and optional breach bridge.")]
class HOB_DoorLockComponentClass : ScriptComponentClass
{
}

class HOB_DoorLockComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Starts locked")]
	bool m_bLocked;

	[Attribute("", UIWidgets.EditBox, "Key id")]
	string m_sKeyId;

	[Attribute("", UIWidgets.EditBox, "Owner org tag")]
	string m_sOwnerOrg;

	[Attribute("1", UIWidgets.CheckBox, "Verbose logging")]
	bool m_bVerbose;

	bool IsLocked()
	{
		return m_bLocked;
	}

	string GetKeyId()
	{
		return m_sKeyId;
	}

	void SetKeyId(string keyId)
	{
		m_sKeyId = keyId;
	}

	string GetOwnerOrg()
	{
		return m_sOwnerOrg;
	}

	void SetOwnerOrg(string ownerOrg)
	{
		m_sOwnerOrg = ownerOrg;
	}

	void SetLocked(bool locked)
	{
		if (!Replication.IsServer())
			return;
		m_bLocked = locked;
	}

	bool TryUnlock(IEntity user, string reason = "key")
	{
		if (!Replication.IsServer())
			return false;
		if (!m_bLocked)
			return true;

		if (!m_sKeyId.IsEmpty() && user && !HOB_KeyItemComponent.UserHasKey(user, m_sKeyId))
			return false;

		m_bLocked = false;
		if (m_bVerbose)
			Print(string.Format("[HOB] DoorLock: unlocked %1 (%2)", GetOwner(), reason));
		HOB_BreachableDoorBridge.NotifyUnlocked(GetOwner(), reason);
		return true;
	}

	bool TryBreach(string reason = "breach")
	{
		if (!Replication.IsServer())
			return false;
		if (!m_bLocked)
			return true;

		if (!HOB_BreachableDoorBridge.TryUnlockByBreach(GetOwner(), reason))
			return false;

		m_bLocked = false;
		if (m_bVerbose)
			Print(string.Format("[HOB] DoorLock: breached %1 (%2)", GetOwner(), reason));
		return true;
	}
}

//! Bridge hook for external Breachable Doors mod API.
class HOB_BreachableDoorBridge
{
	static void NotifyUnlocked(IEntity door, string reason)
	{
		if (!door)
			return;

		BaseDoorComponent doorComp = BaseDoorComponent.Cast(door.FindComponent(BaseDoorComponent));
		if (doorComp)
			doorComp.SetLockDestroyed();
	}

	static bool TryUnlockByBreach(IEntity door, string reason)
	{
		if (!door)
			return false;

		NotifyUnlocked(door, reason);
		return true;
	}
}

