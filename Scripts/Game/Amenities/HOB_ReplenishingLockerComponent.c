[EntityEditorProps(category: "HOB/Amenities", description: "Maintains a clothing locker crate by topping up configured items.")]
class HOB_ReplenishingLockerComponentClass : ScriptComponentClass
{
}

class HOB_ReplenishingLockerComponent : ScriptComponent
{
	[Attribute("10000", UIWidgets.EditBox, "Refill interval ms")]
	protected int m_iRefillIntervalMs;

	[Attribute("4", UIWidgets.EditBox, "Black cap target count")]
	protected int m_iCapBlack;
	[Attribute("4", UIWidgets.EditBox, "Grey shirt target count")]
	protected int m_iShirtGrey;
	[Attribute("4", UIWidgets.EditBox, "Black plain shirt target count")]
	protected int m_iShirtBlack;
	[Attribute("4", UIWidgets.EditBox, "Navy shirt target count")]
	protected int m_iShirtNavy;
	[Attribute("4", UIWidgets.EditBox, "Black pants target count")]
	protected int m_iPantsBlack;
	[Attribute("4", UIWidgets.EditBox, "Navy pants target count")]
	protected int m_iPantsNavy;
	[Attribute("4", UIWidgets.EditBox, "CCUE black pants target count")]
	protected int m_iPantsCcueBlack;
	[Attribute("3", UIWidgets.EditBox, "GRS Crye black top target count")]
	protected int m_iCryeTopBlack;
	[Attribute("3", UIWidgets.EditBox, "GRS Crye grey top target count")]
	protected int m_iCryeTopGrey;
	[Attribute("3", UIWidgets.EditBox, "GRS Crye black pants target count")]
	protected int m_iCryePantsBlack;
	[Attribute("3", UIWidgets.EditBox, "Black boots target count")]
	protected int m_iBootsBlack;
	[Attribute("2", UIWidgets.EditBox, "US flag patch target count")]
	protected int m_iUsFlagPatch;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		Refill(owner);
		GetGame().GetCallqueue().CallLater(Refill, Math.Max(2000, m_iRefillIntervalMs), true, owner);
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(Refill);
		super.OnDelete(owner);
	}

	protected void Refill(IEntity owner)
	{
		if (!owner || !Replication.IsServer())
			return;

		EnsureItemCount(owner, "{5C3BD54AEA891AAE}Prefabs/Characters/HeadGear/Tacticool_Caps/GRS_Tacticool_Cap_Black.et", m_iCapBlack);
		EnsureItemCount(owner, "{9A7C4D1E00000025}Prefabs/Characters/Uniforms/HF_Shirt_CottonGrey_Security.et", m_iShirtGrey);
		EnsureItemCount(owner, "{9A7C4D1E00000112}Prefabs/Characters/Uniforms/Government/HF_Shirt_Black_Plain.et", m_iShirtBlack);
		EnsureItemCount(owner, "{9A7C4D1E00000111}Prefabs/Characters/Uniforms/Government/HF_Shirt_Gendarmerie_Navy.et", m_iShirtNavy);
		EnsureItemCount(owner, "{9A7C4D1E00000114}Prefabs/Characters/Uniforms/Government/HF_Pants_Black.et", m_iPantsBlack);
		EnsureItemCount(owner, "{9A7C4D1E00000113}Prefabs/Characters/Uniforms/Government/HF_Pants_Gendarmerie_Navy.et", m_iPantsNavy);
		EnsureItemCount(owner, "{870D8E55FA85AC87}Prefabs/Characters/Uniforms/CCUE_JEANS_TACPANTS/CCUE_Black.et", m_iPantsCcueBlack);
		EnsureItemCount(owner, "{74E45FA3D8382984}Prefabs/Characters/Uniforms/Tops/GRS_CryeG3/GRS_Crye_Black.et", m_iCryeTopBlack);
		EnsureItemCount(owner, "{AA16BBA8E6ADFD54}Prefabs/Characters/Uniforms/Tops/GRS_CryeG3/GRS_Crye_TwoTone.et", m_iCryeTopGrey);
		EnsureItemCount(owner, "{185B132D0AEEAF13}Prefabs/Characters/Uniforms/Bottoms/GRS_CryeG3_Bottoms/GRS_CryeG3_Bottoms_Black.et", m_iCryePantsBlack);
		EnsureItemCount(owner, "{C86D5E804BF93D25}Prefabs/Characters/Footwear/GRS_ACU_Combat_Black.et", m_iBootsBlack);
		EnsureItemCount(owner, "{C3C66DFD34ADB415}Prefabs/Flag_Patches/USA_Flag_Color.et", m_iUsFlagPatch);
	}

	protected void EnsureItemCount(IEntity owner, ResourceName prefab, int targetCount)
	{
		if (!owner || prefab == ResourceName.Empty || targetCount <= 0)
			return;

		int current = CountItems(owner, prefab);
		int missing = targetCount - current;
		if (missing <= 0)
			return;

		SpawnIntoStorage(owner, prefab, missing);
	}

	protected int CountItems(IEntity owner, ResourceName prefab)
	{
		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(owner.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return 0;

		string target = prefab;
		target.ToLower();

		autoptr array<IEntity> items = new array<IEntity>;
		inventory.GetItems(items);

		int count = 0;
		foreach (IEntity item : items)
		{
			if (!item)
				continue;

			EntityPrefabData data = item.GetPrefabData();
			if (!data)
				continue;

			string itemPath = data.GetPrefabName();
			itemPath.ToLower();
			if (itemPath == target)
				count++;
		}

		return count;
	}

	protected void SpawnIntoStorage(IEntity owner, ResourceName prefab, int count)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return;

		for (int i = 0; i < count; i++)
		{
			EntitySpawnParams params();
			params.TransformMode = ETransformMode.WORLD;
			params.Transform[3] = owner.GetOrigin();
			IEntity item = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
			if (!item)
				continue;

			if (!TryInsertIntoStorage(owner, item))
				SCR_EntityHelper.DeleteEntityAndChildren(item);
		}
	}

	protected bool TryInsertIntoStorage(IEntity root, IEntity item)
	{
		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(root.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		array<BaseInventoryStorageComponent> storages = new array<BaseInventoryStorageComponent>;
		inventory.GetStorages(storages);
		foreach (BaseInventoryStorageComponent storage : storages)
		{
			if (!storage)
				continue;

			int slotCount = storage.GetSlotsCount();
			for (int i = 0; i < slotCount; i++)
			{
				InventoryStorageSlot slot = storage.GetSlot(i);
				if (!slot)
					continue;
				if (inventory.TryInsertItemInStorage(item, storage, slot.GetID()))
					return true;
			}
		}

		return inventory.TryInsertItem(item);
	}
}
