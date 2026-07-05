//! Spawn issued gear into a player's inventory (or at feet if full).
class HOB_GearIssueHelper
{
	static bool GiveItem(IEntity character, ResourceName prefab, int count = 1)
	{
		if (!Replication.IsServer() || !character || prefab == ResourceName.Empty || count <= 0)
			return false;

		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(character.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print(string.Format("[HOB] GearIssue: invalid prefab %1", prefab), LogLevel.WARNING);
			return false;
		}

		bool any = false;
		for (int i = 0; i < count; i++)
		{
			EntitySpawnParams params();
			vector mat[4];
			character.GetWorldTransform(mat);
			params.Transform = mat;

			IEntity item = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
			if (!item)
				continue;

			if (inventory.TryInsertItem(item))
			{
				any = true;
				continue;
			}

			vector pos = character.GetOrigin();
			pos[0] = pos[0] + 0.6;
			item.SetOrigin(pos);
			any = true;
		}

		return any;
	}
}
