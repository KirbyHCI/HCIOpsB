//! Belt GRS radio + vehicle FM host checks (no CarRadio4All / Project Sonar).
class HOB_BaseRadioHelper
{
	static bool IsWiredBase(IEntity player)
	{
		if (!player)
			return false;
		return HOB_PmcSafeZoneHelper.IsInPmcSafeZone(player.GetOrigin());
	}

	static bool PlayerHasPoweredRadio(IEntity character)
	{
		if (!character)
			return false;

		if (HOB_VehicleBulletinRadioRegistry.GetRadioHost(character))
			return true;

		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.Cast(character.FindComponent(SCR_GadgetManagerComponent));
		if (gadgets)
		{
			array<SCR_GadgetComponent> radioGadgets = gadgets.GetGadgetsByType(EGadgetType.RADIO);
			if (radioGadgets)
			{
				foreach (SCR_GadgetComponent gadget : radioGadgets)
				{
					if (!gadget)
						continue;
					IEntity radioEntity = gadget.GetOwner();
					if (!radioEntity)
						continue;
					BaseRadioComponent radio = BaseRadioComponent.Cast(radioEntity.FindComponent(BaseRadioComponent));
					if (radio && radio.IsPowered())
						return true;
				}
			}
		}

		SCR_InventoryStorageManagerComponent inventory =
			SCR_InventoryStorageManagerComponent.Cast(character.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return false;

		autoptr array<IEntity> items = new array<IEntity>;
		inventory.GetItems(items);
		foreach (IEntity item : items)
		{
			if (!item)
				continue;
			BaseRadioComponent radio = BaseRadioComponent.Cast(item.FindComponent(BaseRadioComponent));
			if (radio && radio.IsPowered())
				return true;
		}

		return false;
	}
}
