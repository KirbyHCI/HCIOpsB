//! Opens quartermaster greeting dialog.
class HOB_QuartermasterDialogAction : ScriptedUserAction
{
	override bool GetActionNameScript(out string outName)
	{
		outName = "Talk — quartermaster desk";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return user && SCR_ChimeraCharacter.Cast(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity)
			return;

		HOB_QuartermasterNpcComponent clerk = HOB_QuartermasterNpcComponent.FindOn(pOwnerEntity);
		if (!clerk)
			return;

		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		clerk.ShowDialogForPlayer(playerId);
	}
}

//! Issue one prefab (weapon, vest, grenade, or ammo stack) from the quartermaster desk.
class HOB_QuartermasterRequisitionAction : ScriptedUserAction
{
	[Attribute("", UIWidgets.ResourceNamePicker, "Item prefab to issue", "et")]
	protected ResourceName m_rItemPrefab;

	[Attribute("1", UIWidgets.EditBox, "How many to spawn")]
	protected int m_iCount;

	[Attribute("", UIWidgets.EditBox, "Scroll-wheel label")]
	protected string m_sActionLabel;

	[Attribute("", UIWidgets.EditBox, "Unlock key (empty = always available). Use extra_grenades for hidden grenades.")]
	protected string m_sUnlockKey;

	[Attribute("Logged and issued. Don't lose the chit.", UIWidgets.EditBox, "Clerk response after issue")]
	protected string m_sIssueLine;

	override bool GetActionNameScript(out string outName)
	{
		if (m_sActionLabel != string.Empty)
			outName = m_sActionLabel;
		else
			outName = "Requisition item";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		if (!user || !SCR_ChimeraCharacter.Cast(user))
			return false;

		if (m_rItemPrefab == ResourceName.Empty)
			return false;

		HOB_QuartermasterNpcComponent clerk = HOB_QuartermasterNpcComponent.FindOn(GetOwner());
		if (!clerk)
			return true;

		return clerk.IsRequisitionUnlocked(m_sUnlockKey);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity || m_rItemPrefab == ResourceName.Empty)
			return;

		HOB_QuartermasterNpcComponent clerk = HOB_QuartermasterNpcComponent.FindOn(pOwnerEntity);
		if (clerk && !clerk.IsRequisitionUnlocked(m_sUnlockKey))
			return;

		int count = Math.Max(1, m_iCount);
		if (!HOB_GearIssueHelper.GiveItem(pUserEntity, m_rItemPrefab, count))
		{
			int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
			if (clerk)
				clerk.ShowLineForPlayer(playerId, "Out of stock — or your pack's full. Try again.");
			return;
		}

		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		Print(string.Format("[HOB] Quartermaster: issued %1 x%2 to player %3", m_rItemPrefab, count, playerId));

		if (clerk)
			clerk.ShowLineForPlayer(playerId, m_sIssueLine);
	}
}

//! Open the quartermaster requisition catalog (category → item → single issue).
class HOB_QuartermasterOpenCatalogAction : ScriptedUserAction
{
	override bool GetActionNameScript(out string outName)
	{
		outName = "Talk — requisitions";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return user && SCR_ChimeraCharacter.Cast(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity)
			return;

		HOB_QuartermasterCatalogComponent catalog = HOB_QuartermasterCatalogComponent.FindForInteraction(pOwnerEntity);
		if (!catalog)
		{
			Print("[HOB] Quartermaster: no catalog on this entity or within 4m — place HOB_QuartermasterDesk at the counter", LogLevel.WARNING);
			return;
		}

		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		catalog.OpenCatalogForPlayer(playerId, pUserEntity);
	}
}

//! Single-option gear request action: shows clerk dialog and issues a broad GRS-focused contractor bundle.
//! Deprecated — use HOB_QuartermasterOpenCatalogAction for per-line requisitions.
class HOB_QuartermasterGearBundleAction : ScriptedUserAction
{
	[Attribute("Request contractor loadout", UIWidgets.EditBox, "Scroll-wheel label")]
	protected string m_sActionLabel;

	[Attribute("0.6", UIWidgets.EditBox, "Action duration")]
	protected float m_fDurationS;

	override bool GetActionNameScript(out string outName)
	{
		if (m_sActionLabel != string.Empty)
			outName = m_sActionLabel;
		else
			outName = "Request contractor loadout";
		return true;
	}

	override bool CanBeShownScript(IEntity user)
	{
		return user && SCR_ChimeraCharacter.Cast(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !pUserEntity)
			return;

		HOB_QuartermasterNpcComponent clerk = HOB_QuartermasterNpcComponent.FindOn(pOwnerEntity);
		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(pUserEntity);
		if (clerk)
			clerk.ShowDialogForPlayer(playerId);

		IssueBundle(pUserEntity);

		if (clerk)
			clerk.ShowLineForPlayer(playerId, "Loadout issued. Locker crate has extra uniforms.");
	}

	protected void IssueBundle(IEntity user)
	{
		// Helmets / headwear
		HOB_GearIssueHelper.GiveItem(user, "{A0776F478002FD7A}Prefabs/Characters/Headgear/Opscore/Headgear_Helmet_Opscore_BLK.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{31D83E4F542A2B8A}Prefabs/Characters/HeadGear/Helmet_PASGT_01/Helmet_PASGT_01_base.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{5C3BD54AEA891AAE}Prefabs/Characters/HeadGear/Tacticool_Caps/GRS_Tacticool_Cap_Black.et", 1);

		// Black carrier / pouch / belt / holster spread
		HOB_GearIssueHelper.GiveItem(user, "{B3CB3D8AA4F91E7B}Prefabs/Vests/PC GEN III/GRS_PC_GEN_III_Black.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{2BFA65C447CF35ED}Prefabs/Vests/JPC2.0/GRS_JPC2_Black.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{6A3AC006C89ED673}Prefabs/Pouches/Black/GRS_Trauma_Roll_Dangler_Black.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{1CF7599C2F8C613B}Prefabs/Pouches/Black/GRS_Medkit_Tearoff_Black.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{9A7C4D1E00000115}Prefabs/Characters/Uniforms/Government/HF_Police_BeltRig_Black.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{B3776CD9FACFDEC7}Prefabs/Belts/Holsters/GRS_Hip_Holster_Base.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{9A7C4D1E0000011A}Prefabs/Characters/Uniforms/Government/HF_Gign_DroplegHolster_RH.et", 1);

		// Medical
		HOB_GearIssueHelper.GiveItem(user, "{A81F501D3EF6F38E}Prefabs/Items/Medicine/FieldDressing_01/FieldDressing_US_01.et", 4);
		HOB_GearIssueHelper.GiveItem(user, "{027CA94154C98BB9}Prefabs/Items/Medicine/Bandage_01/Bandage_01.et", 2);
		HOB_GearIssueHelper.GiveItem(user, "{0D9A5DCF89AE7AA9}Prefabs/Items/Medicine/MorphineInjection_01/MorphineInjection_01.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{D70216B1B2889129}Prefabs/Items/Medicine/Tourniquet_01/Tourniquet_US_01.et", 1);
		HOB_GearIssueHelper.GiveItem(user, "{00E36F41CA310E2A}Prefabs/Items/Medicine/SalineBag_01/SalineBag_US_01.et", 1);

		// Ammo + comms
		HOB_GearIssueHelper.GiveItem(user, "{F20D1122BC5CD9F2}Prefabs/Weapons/Magazines/glock_magazine/Magazine_9x19_Glock_17rnd.et", 6);
		HOB_GearIssueHelper.GiveItem(user, "{BD6DC5E954178899}Prefabs/Weapons/Magazines/Magazine_STANAG_30rnd.et", 6);
		HOB_GearIssueHelper.GiveItem(user, "{663D66CB788FCFCE}Prefabs/Weapons/Magazines/Magazine_VZ61_20rnd.et", 4);
		HOB_GearIssueHelper.GiveItem(user, "{0207E73816F6994F}Prefabs/Weapons/Ammo/Ammo_12Gauge_Slug.et", 12);
		HOB_GearIssueHelper.GiveItem(user, "{CDD879E4310EFE48}Prefabs/Accessories/GRS_Radio_ANPRC_V2.et", 1);

		// National patch baseline (vanilla US flag)
		HOB_GearIssueHelper.GiveItem(user, "{C3C66DFD34ADB415}Prefabs/Flag_Patches/USA_Flag_Color.et", 2);
	}
}
