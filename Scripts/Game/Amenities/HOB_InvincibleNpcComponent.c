[EntityEditorProps(category: "HOB/Amenities", description: "Keeps a non-combat NPC topped up to effectively invincible for playtests.")]
class HOB_InvincibleNpcComponentClass : ScriptComponentClass
{
}

class HOB_InvincibleNpcComponent : ScriptComponent
{
	[Attribute("350", UIWidgets.EditBox, "How often to heal / clear bleed (ms)")]
	protected int m_iRefreshMs;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(RefreshNpc, Math.Max(100, m_iRefreshMs), true, owner);
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(RefreshNpc);
		super.OnDelete(owner);
	}

	protected void RefreshNpc(IEntity owner)
	{
		if (!owner || !Replication.IsServer())
			return;

		SCR_CharacterDamageManagerComponent dmg =
			SCR_CharacterDamageManagerComponent.Cast(owner.FindComponent(SCR_CharacterDamageManagerComponent));
		if (!dmg)
			return;

		dmg.RemoveAllBleedings();

		autoptr array<HitZone> hitZones = new array<HitZone>;
		dmg.GetAllHitZones(hitZones);
		foreach (HitZone hz : hitZones)
		{
			if (!hz)
				continue;
			float max = hz.GetMaxHealth();
			if (max > 0)
				hz.SetHealth(max);
		}
	}
}
