//! Issues and binds HCI_SECURITY_ID neck credentials from character records.
class HOB_CharacterCredentialHelper
{
	protected static const ResourceName s_rSecurityIdPrefab =
		"{8F3C91D400000162}Prefabs/Items/Government/HOB_HCI_SECURITY_ID.et";

	protected static const ResourceName s_rFallbackSecurityIdPrefab =
		"{B3F20A1E00000204}Prefabs/Items/Government/HCI_SECURITY_ID.et";

	static bool ApplyCredentialToCharacter(IEntity character, HOB_CharacterRecord record)
	{
		if (!Replication.IsServer() || !character || !record)
			return false;

		ResourceName prefab = s_rSecurityIdPrefab;
		Resource prefabRes = Resource.Load(prefab);
		if (!prefabRes || !prefabRes.IsValid())
			prefab = s_rFallbackSecurityIdPrefab;

		if (!HFB_LoadoutSlotHelper.EnsureLoadoutSlot(character, prefab, "Neck"))
		{
			Print("[HOB] CharacterCredential: failed to equip security ID on Neck slot", LogLevel.WARNING);
			return false;
		}

		IEntity credential = HFB_LoadoutSlotHelper.GetEquippedInSlot(character, "Neck");
		if (!credential)
			return false;

		HOB_CharacterCredentialItemComponent credComp =
			HOB_CharacterCredentialItemComponent.Cast(credential.FindComponent(HOB_CharacterCredentialItemComponent));
		if (credComp)
			credComp.BindFromRecord(record);
		else
			Print("[HOB] CharacterCredential: neck item missing HOB_CharacterCredentialItemComponent — using HCIFactionsB fallback prefab", LogLevel.WARNING);

		Print(string.Format(
			"[HOB] CharacterCredential: bound %1 (%2) to %3",
			record.m_sHciId,
			record.GetRoleLabel(),
			record.m_sDisplayName));

		return true;
	}
}
