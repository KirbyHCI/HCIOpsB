//! Static quartermaster catalog — add lines here; unlock keys gate future access.
class HOB_QuartermasterCatalogData
{
	protected static ref array<ref HOB_QuartermasterCatalogEntry> s_aEntries;

	static array<ref HOB_QuartermasterCatalogEntry> GetAll()
	{
		EnsureCatalog();
		return s_aEntries;
	}

	static HOB_QuartermasterCatalogEntry FindById(int id)
	{
		EnsureCatalog();
		foreach (HOB_QuartermasterCatalogEntry entry : s_aEntries)
		{
			if (entry && entry.m_iId == id)
				return entry;
		}
		return null;
	}

	protected static void EnsureCatalog()
	{
		if (s_aEntries)
			return;

		s_aEntries = new array<ref HOB_QuartermasterCatalogEntry>;

		Add("Headwear", "Opscore helmet (black)", "{A0776F478002FD7A}Prefabs/Characters/Headgear/Opscore/Headgear_Helmet_Opscore_BLK.et", 1, "", "Helmet logged. One per contractor.");
		Add("Headwear", "PASGT helmet", "{31D83E4F542A2B8A}Prefabs/Characters/HeadGear/Helmet_PASGT_01/Helmet_PASGT_01_base.et", 1, "", "PASGT out. Don't lose it.");
		Add("Headwear", "GRS tacticool cap (black)", "{5C3BD54AEA891AAE}Prefabs/Characters/HeadGear/Tacticool_Caps/GRS_Tacticool_Cap_Black.et", 1, "", "Cap issued.");

		Add("Armor", "GRS PC GEN III (black)", "{B3CB3D8AA4F91E7B}Prefabs/Vests/PC GEN III/GRS_PC_GEN_III_Black.et", 1, "", "Carrier issued — pouches separate.");
		Add("Armor", "GRS JPC2 (black)", "{2BFA65C447CF35ED}Prefabs/Vests/JPC2.0/GRS_JPC2_Black.et", 1, "", "JPC2 issued.");
		Add("Armor", "Trauma roll dangler (black)", "{6A3AC006C89ED673}Prefabs/Pouches/Black/GRS_Trauma_Roll_Dangler_Black.et", 1, "", "Dangler on the chit.");
		Add("Armor", "Medkit tear-off (black)", "{1CF7599C2F8C613B}Prefabs/Pouches/Black/GRS_Medkit_Tearoff_Black.et", 1, "", "Med pouch issued.");
		Add("Armor", "HF police belt rig (black)", "{9A7C4D1E00000115}Prefabs/Characters/Uniforms/Government/HF_Police_BeltRig_Black.et", 1, "", "Belt rig issued.");
		Add("Armor", "GRS hip holster", "{B3776CD9FACFDEC7}Prefabs/Belts/Holsters/GRS_Hip_Holster_Base.et", 1, "", "Holster issued.");
		Add("Armor", "HF dropleg holster (RH)", "{9A7C4D1E0000011A}Prefabs/Characters/Uniforms/Government/HF_Gign_DroplegHolster_RH.et", 1, "", "Dropleg holster issued.");

		Add("Medical", "Field dressing x4", "{A81F501D3EF6F38E}Prefabs/Items/Medicine/FieldDressing_01/FieldDressing_US_01.et", 4, "", "Dressings issued.");
		Add("Medical", "Bandage x2", "{027CA94154C98BB9}Prefabs/Items/Medicine/Bandage_01/Bandage_01.et", 2, "", "Bandages issued.");
		Add("Medical", "Morphine x1", "{0D9A5DCF89AE7AA9}Prefabs/Items/Medicine/MorphineInjection_01/MorphineInjection_01.et", 1, "", "Morphine issued — use responsibly.");
		Add("Medical", "Tourniquet x1", "{D70216B1B2889129}Prefabs/Items/Medicine/Tourniquet_01/Tourniquet_US_01.et", 1, "", "Tourniquet issued.");
		Add("Medical", "Saline bag x1", "{00E36F41CA310E2A}Prefabs/Items/Medicine/SalineBag_01/SalineBag_US_01.et", 1, "", "Saline issued.");

		Add("Ammunition", "Glock 17rnd mag x6", "{F20D1122BC5CD9F2}Prefabs/Weapons/Magazines/glock_magazine/Magazine_9x19_Glock_17rnd.et", 6, "", "Pistol mags issued.");
		Add("Ammunition", "STANAG 30rnd mag x6", "{BD6DC5E954178899}Prefabs/Weapons/Magazines/Magazine_STANAG_30rnd.et", 6, "", "Rifle mags issued.");
		Add("Ammunition", "Vz61 20rnd mag x4", "{663D66CB788FCFCE}Prefabs/Weapons/Magazines/Magazine_VZ61_20rnd.et", 4, "", "SMG mags issued.");
		Add("Ammunition", "12ga slug x12", "{0207E73816F6994F}Prefabs/Weapons/Ammo/Ammo_12Gauge_Slug.et", 12, "", "Shotgun ammo issued.");

		Add("Comms", "GRS AN/PRC radio", "{CDD879E4310EFE48}Prefabs/Accessories/GRS_Radio_ANPRC_V2.et", 1, "", "Radio issued — check freq card.");
		Add("Comms", "US flag patch x2", "{C3C66DFD34ADB415}Prefabs/Flag_Patches/USA_Flag_Color.et", 2, "", "Patches issued.");
	}

	protected static void Add(string category, string label, ResourceName prefab, int count, string unlockKey, string issueLine)
	{
		int id = s_aEntries.Count();
		s_aEntries.Insert(new HOB_QuartermasterCatalogEntry(id, category, label, prefab, count, unlockKey, issueLine));
	}
}
