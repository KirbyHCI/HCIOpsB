[EntityEditorProps(category: "HOB/Amenities", description: "Quartermaster catalog — individual requisitions via selection dialog.")]
class HOB_QuartermasterCatalogComponentClass : ScriptComponentClass
{
}

class HOB_QuartermasterCatalogComponent : ScriptComponent
{
	protected static const float FIND_DESK_RADIUS_M = 4.0;

	void OpenCatalogForPlayer(int playerId, IEntity user)
	{
		if (!Replication.IsServer() || playerId < 0 || !user)
			return;

		HOB_QuartermasterNpcComponent clerk = HOB_QuartermasterNpcComponent.FindOn(GetOwner());
		if (clerk)
			clerk.ShowDialogForPlayer(playerId);

		array<string> labels = new array<string>;
		array<int> entryIds = new array<int>;

		BuildAvailableMenu(labels, entryIds);
		if (entryIds.Count() == 0)
		{
			if (clerk)
				clerk.ShowLineForPlayer(playerId, "Nothing on your clearance list right now.");
			return;
		}

		RplId deskRplId = RplId.Invalid();
		RplComponent rpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (rpl)
			deskRplId = rpl.Id();

		Rpc(RpcDo_OpenCatalogMenu, playerId, deskRplId, labels, entryIds);
	}

	void RequestIssue(int playerId, IEntity user, int entryId)
	{
		if (!Replication.IsServer() || playerId < 0 || !user || entryId < 0)
			return;

		HOB_QuartermasterCatalogEntry entry = HOB_QuartermasterCatalogData.FindById(entryId);
		if (!entry || entry.m_rPrefab == ResourceName.Empty)
			return;

		HOB_QuartermasterNpcComponent clerk = HOB_QuartermasterNpcComponent.FindOn(GetOwner());
		if (clerk && !clerk.IsRequisitionUnlocked(entry.m_sUnlockKey))
		{
			clerk.ShowLineForPlayer(playerId, "That line isn't on your chit yet.");
			return;
		}

		int count = Math.Max(1, entry.m_iCount);
		if (!HOB_GearIssueHelper.GiveItem(user, entry.m_rPrefab, count))
		{
			if (clerk)
				clerk.ShowLineForPlayer(playerId, "Out of stock — or your pack's full. Try again.");
			return;
		}

		Print(string.Format("[HOB] Quartermaster: issued '%1' x%2 to player %3", entry.m_sLabel, count, playerId));
		if (clerk)
			clerk.ShowLineForPlayer(playerId, entry.m_sIssueLine);
	}

	protected void BuildAvailableMenu(out array<string> labels, out array<int> entryIds)
	{
		HOB_QuartermasterNpcComponent clerk = HOB_QuartermasterNpcComponent.FindOn(GetOwner());
		array<ref HOB_QuartermasterCatalogEntry> catalog = HOB_QuartermasterCatalogData.GetAll();

		foreach (HOB_QuartermasterCatalogEntry entry : catalog)
		{
			if (!entry || entry.m_rPrefab == ResourceName.Empty)
				continue;

			if (clerk && !clerk.IsRequisitionUnlocked(entry.m_sUnlockKey))
				continue;

			string line = entry.m_sLabel;
			if (entry.m_sCategory != string.Empty)
				line = entry.m_sCategory + " — " + line;

			labels.Insert(line);
			entryIds.Insert(entry.m_iId);
		}
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_OpenCatalogMenu(int playerId, RplId deskRplId, array<string> labels, array<int> entryIds)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		HOB_QuartermasterMenuClient.OpenCatalog(deskRplId, labels, entryIds);
	}

	void ClientRequestIssue(int entryId, RplId userRplId)
	{
		IEntity user = ResolveEntity(userRplId);
		if (!user)
			return;

		if (Replication.IsServer())
		{
			int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(user);
			RequestIssue(playerId, user, entryId);
			return;
		}

		Rpc(RpcDo_RequestIssue, entryId, userRplId);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcDo_RequestIssue(int entryId, RplId userRplId)
	{
		if (!Replication.IsServer())
			return;

		IEntity user = ResolveEntity(userRplId);
		if (!user)
			return;

		int playerId = SCR_PossessingManagerComponent.GetPlayerIdFromControlledEntity(user);
		RequestIssue(playerId, user, entryId);
	}

	protected static ref array<IEntity> s_aNearbyScan;

	protected static bool FilterCatalogEntity(IEntity entity)
	{
		if (!entity || !s_aNearbyScan)
			return true;

		if (FindOn(entity))
			s_aNearbyScan.Insert(entity);

		return true;
	}

	protected static IEntity ResolveEntity(RplId rplId)
	{
		if (rplId == RplId.Invalid())
			return null;

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(rplId));
		if (!rpl)
			return null;

		return rpl.GetEntity();
	}

	static HOB_QuartermasterCatalogComponent FindCatalogByRplId(RplId deskRplId)
	{
		IEntity desk = ResolveEntity(deskRplId);
		if (!desk)
			return null;

		return FindOn(desk);
	}

	static HOB_QuartermasterCatalogComponent FindOn(IEntity entity)
	{
		if (!entity)
			return null;

		return HOB_QuartermasterCatalogComponent.Cast(entity.FindComponent(HOB_QuartermasterCatalogComponent));
	}

	static HOB_QuartermasterCatalogComponent FindForInteraction(IEntity from)
	{
		HOB_QuartermasterCatalogComponent direct = FindOn(from);
		if (direct)
			return direct;

		if (!from)
			return null;

		if (!s_aNearbyScan)
			s_aNearbyScan = new array<IEntity>;

		vector origin = from.GetOrigin();
		s_aNearbyScan.Clear();
		GetGame().GetWorld().QueryEntitiesBySphere(
			origin,
			FIND_DESK_RADIUS_M,
			null,
			FilterCatalogEntity,
			EQueryEntitiesFlags.STATIC | EQueryEntitiesFlags.DYNAMIC
		);

		float bestDist = FIND_DESK_RADIUS_M;
		HOB_QuartermasterCatalogComponent best;
		foreach (IEntity ent : s_aNearbyScan)
		{
			if (!ent)
				continue;

			HOB_QuartermasterCatalogComponent catalog = FindOn(ent);
			if (!catalog)
				continue;

			float dist = vector.Distance(origin, ent.GetOrigin());
			if (dist <= bestDist)
			{
				bestDist = dist;
				best = catalog;
			}
		}

		return best;
	}
}
