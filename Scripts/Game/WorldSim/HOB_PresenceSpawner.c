//! Materializes worldsim actors/sites/security near players and despawns by distance.
class HOB_PresenceSpawner
{
	protected ref HOB_EntityTracker m_Tracker;
	protected ref map<int, IEntity> m_mActors;
	protected ref map<string, IEntity> m_mSites;
	protected ref map<string, ref array<IEntity>> m_mSiteGuards;
	protected ref map<int, ref array<IEntity>> m_mVipEscorts;
	protected ref map<int, IEntity> m_mVipTransport;

	protected float m_fSpawnRadiusM = 760.0;
	protected float m_fGuardSpreadM = 5.5;

	void HOB_PresenceSpawner()
	{
		m_Tracker = new HOB_EntityTracker(900, 450, 50);
		m_mActors = new map<int, IEntity>;
		m_mSites = new map<string, IEntity>;
		m_mSiteGuards = new map<string, ref array<IEntity>>;
		m_mVipEscorts = new map<int, ref array<IEntity>>;
		m_mVipTransport = new map<int, IEntity>;
	}

	void Shutdown()
	{
		m_Tracker.DeleteAll();
		m_mActors.Clear();
		m_mSites.Clear();
		m_mSiteGuards.Clear();
		m_mVipEscorts.Clear();
		m_mVipTransport.Clear();
	}

	void ApplySnapshot(HOB_PresenceSnapshot snapshot)
	{
		if (!snapshot)
			return;

		float t0 = GetGame().GetWorld().GetWorldTime();

		autoptr array<int> activeActorIds = new array<int>;
		foreach (HOB_PresenceActor actor : snapshot.m_aActors)
		{
			if (!actor)
				continue;
			activeActorIds.Insert(actor.m_iUid);
			if (actor.m_sState == "KILLED" || actor.m_sState == "CAPTURED")
				continue;

			vector pos = SurfacePos(actor.GetPos());
			if (!HOB_EntityTracker.IsAnyPlayerWithin(pos, m_fSpawnRadiusM))
				continue;
			EnsureActor(actor, pos);
		}

		autoptr array<int> actorKeys = new array<int>;
		foreach (int actorUid, IEntity actorEnt : m_mActors)
			actorKeys.Insert(actorUid);
		foreach (int existingActorUid : actorKeys)
		{
			if (activeActorIds.Find(existingActorUid) >= 0)
				continue;

			IEntity oldEnt;
			if (m_mActors.Find(existingActorUid, oldEnt) && oldEnt)
				SCR_EntityHelper.DeleteEntityAndChildren(oldEnt);
			m_mActors.Remove(existingActorUid);
			CleanupVipDetail(existingActorUid);
		}

		autoptr array<string> activeSiteIds = new array<string>;
		foreach (HOB_PresenceSite site : snapshot.m_aSites)
		{
			if (!site || site.m_sId.IsEmpty())
				continue;
			activeSiteIds.Insert(site.m_sId);
			vector sitePos = SurfacePos(site.GetPos());
			if (!HOB_EntityTracker.IsAnyPlayerWithin(sitePos, m_fSpawnRadiusM))
				continue;
			EnsureSite(site, sitePos);
		}

		autoptr array<string> siteKeys = new array<string>;
		foreach (string siteId, IEntity siteEnt : m_mSites)
			siteKeys.Insert(siteId);
		foreach (string existingSiteId : siteKeys)
		{
			if (activeSiteIds.Find(existingSiteId) >= 0)
				continue;

			IEntity oldSite;
			if (m_mSites.Find(existingSiteId, oldSite) && oldSite)
				SCR_EntityHelper.DeleteEntityAndChildren(oldSite);
			m_mSites.Remove(existingSiteId);
			CleanupSiteGuards(existingSiteId);
		}

		m_Tracker.Tick();
		HOB_WorldSimDebug.SpawnStats(m_mActors.Count(), m_mSites.Count(), GetGame().GetWorld().GetWorldTime() - t0);
	}

	protected void EnsureActor(HOB_PresenceActor actor, vector pos)
	{
		IEntity ent;
		bool hadActor = m_mActors.Find(actor.m_iUid, ent);
		if (!hadActor || !ent)
		{
			ResourceName prefab = HOB_FactionRegistry.ResolveActorPrefab(actor);
			ent = HOB_EntityTracker.SpawnAt(prefab, pos);
			if (!ent)
				return;
			m_mActors.Set(actor.m_iUid, ent);
			m_Tracker.Register(ent, 500);
			HOB_AIHelper.KeepStationary(ent);

			HOB_DoorRegistryComponent doors = HOB_DoorRegistryComponent.Get();
			if (doors && doors.m_bEnabled)
			{
				if (!actor.m_sHomeSiteId.IsEmpty())
					doors.GiveSiteOwnerKey(ent, actor.m_sHomeSiteId);
				else
					doors.GiveNearestClusterKey(ent, pos);
			}
		}
		else
		{
			vector current = ent.GetOrigin();
			if (vector.Distance(current, pos) > 2.0)
				ent.SetOrigin(pos);
		}

		EnsureVipDetail(actor, pos, ent);
	}

	protected void EnsureSite(HOB_PresenceSite site, vector pos)
	{
		IEntity marker;
		bool hadSite = m_mSites.Find(site.m_sId, marker);
		if (!hadSite || !marker)
		{
			ResourceName prefab = HOB_FactionRegistry.ResolveSitePrefab(site);
			marker = HOB_EntityTracker.SpawnAt(prefab, pos);
			if (marker)
			{
				m_mSites.Set(site.m_sId, marker);
				m_Tracker.Register(marker, 450);
			}
		}
		else if (vector.Distance(marker.GetOrigin(), pos) > 2.0)
		{
			marker.SetOrigin(pos);
		}

		if (!site.m_Security || site.m_Security.m_iSlots <= 0)
		{
			CleanupSiteGuards(site.m_sId);
			return;
		}

		string provider = site.m_Security.m_sProvider;
		int desired = Math.Clamp(site.m_Security.m_iSlots, 0, 6);
		ref array<IEntity> guards;
		if (!m_mSiteGuards.Find(site.m_sId, guards) || !guards)
		{
			guards = new array<IEntity>;
			m_mSiteGuards.Set(site.m_sId, guards);
		}

		while (guards.Count() > desired)
		{
			IEntity last = guards[guards.Count() - 1];
			if (last)
				SCR_EntityHelper.DeleteEntityAndChildren(last);
			guards.Remove(guards.Count() - 1);
		}

		ResourceName guardPrefab = HOB_FactionRegistry.ResolveSecurityGuardPrefab(provider);
		while (guards.Count() < desired)
		{
			float x = Math.RandomFloat(-m_fGuardSpreadM, m_fGuardSpreadM);
			float z = Math.RandomFloat(-m_fGuardSpreadM, m_fGuardSpreadM);
			vector guardPos = SurfacePos(pos + Vector(x, 0, z));
			IEntity guard = HOB_EntityTracker.SpawnAt(guardPrefab, guardPos);
			if (!guard)
				break;
			HOB_AIHelper.KeepStationary(guard);
			m_Tracker.Register(guard, 420);
			guards.Insert(guard);

			HOB_DoorRegistryComponent doors = HOB_DoorRegistryComponent.Get();
			if (doors && doors.m_bEnabled)
				doors.GiveSiteOwnerKey(guard, site.m_sId);
		}
	}

	protected void EnsureVipDetail(HOB_PresenceActor actor, vector pos, IEntity actorEntity)
	{
		bool needsVipDetail = actor && actor.m_Protection && (actor.m_Protection.m_iCpo > 0 || !actor.m_Protection.m_sTransport.IsEmpty());
		if (!needsVipDetail)
		{
			CleanupVipDetail(actor.m_iUid);
			return;
		}

		// VIPs under CPO detail/transport receive concealed vest only if they lack armor.
		EnsureConcealedVest(actorEntity);

		string transportKey = actor.m_Protection.m_sTransport;
		int desiredCpo = Math.Clamp(actor.m_Protection.m_iCpo, 0, 3);
		int threatTier;
		if (actor.m_bIsHvt)
			threatTier = 3;
		else
			threatTier = 2;
		ResourceName transportPrefab;
		ResourceName escortPrefab;
		if (!HOB_FactionRegistry.ResolveVipTransport(transportKey, actor.m_sOrg, threatTier, transportPrefab, escortPrefab))
			return;

		if (!transportKey.IsEmpty())
		{
			EnsureVipTransport(actor.m_iUid, pos, transportPrefab);
			if (desiredCpo > 0)
				desiredCpo = desiredCpo - 1; // S105 already includes a default CPO driver.
		}
		else
		{
			CleanupVipTransport(actor.m_iUid);
		}

		ref array<IEntity> escorts;
		if (!m_mVipEscorts.Find(actor.m_iUid, escorts) || !escorts)
		{
			escorts = new array<IEntity>;
			m_mVipEscorts.Set(actor.m_iUid, escorts);
		}

		while (escorts.Count() > desiredCpo)
		{
			IEntity last = escorts[escorts.Count() - 1];
			if (last)
				SCR_EntityHelper.DeleteEntityAndChildren(last);
			escorts.Remove(escorts.Count() - 1);
		}

		while (escorts.Count() < desiredCpo)
		{
			vector escortPos = SurfacePos(pos + Vector(Math.RandomFloat(-3, 3), 0, Math.RandomFloat(-3, 3)));
			IEntity escort = HOB_EntityTracker.SpawnAt(escortPrefab, escortPos);
			if (!escort)
				break;
			m_Tracker.Register(escort, 420);
			escorts.Insert(escort);
		}

		foreach (IEntity escortEnt : escorts)
		{
			if (!escortEnt)
				continue;
			vector escortTarget = SurfacePos(pos + Vector(Math.RandomFloat(-2, 2), 0, Math.RandomFloat(-2, 2)));
			HOB_AIHelper.MoveToward(escortEnt, escortTarget, 2.5);
		}
	}

	protected void EnsureVipTransport(int actorUid, vector pos, ResourceName transportPrefab)
	{
		IEntity transport;
		if (!m_mVipTransport.Find(actorUid, transport) || !transport)
		{
			vector spawn = SurfacePos(pos + Vector(4, 0, -3));
			transport = HOB_EntityTracker.SpawnAt(transportPrefab, spawn);
			if (!transport)
				return;
			m_mVipTransport.Set(actorUid, transport);
			m_Tracker.Register(transport, 480);
			return;
		}

		vector current = transport.GetOrigin();
		if (vector.Distance(current, pos) > 25)
			transport.SetOrigin(SurfacePos(pos + Vector(4, 0, -3)));
	}

	protected void CleanupVipTransport(int actorUid)
	{
		IEntity transport;
		if (!m_mVipTransport.Find(actorUid, transport))
			return;
		if (transport)
			SCR_EntityHelper.DeleteEntityAndChildren(transport);
		m_mVipTransport.Remove(actorUid);
	}

	protected void CleanupVipDetail(int actorUid)
	{
		CleanupVipTransport(actorUid);
		ref array<IEntity> escorts;
		if (!m_mVipEscorts.Find(actorUid, escorts) || !escorts)
		{
			m_mVipEscorts.Remove(actorUid);
			return;
		}

		foreach (IEntity escort : escorts)
		{
			if (escort)
				SCR_EntityHelper.DeleteEntityAndChildren(escort);
		}
		escorts.Clear();
		m_mVipEscorts.Remove(actorUid);
	}

	protected void CleanupSiteGuards(string siteId)
	{
		ref array<IEntity> guards;
		if (!m_mSiteGuards.Find(siteId, guards) || !guards)
		{
			m_mSiteGuards.Remove(siteId);
			return;
		}

		foreach (IEntity guard : guards)
		{
			if (guard)
				SCR_EntityHelper.DeleteEntityAndChildren(guard);
		}
		guards.Clear();
		m_mSiteGuards.Remove(siteId);
	}

	protected void EnsureConcealedVest(IEntity actorEntity)
	{
		if (!actorEntity)
			return;

		if (HFB_LoadoutSlotHelper.LoadoutSlotHasItem(actorEntity, "ArmoredVest"))
			return;
		if (HFB_LoadoutSlotHelper.LoadoutSlotHasItem(actorEntity, "Vest"))
			return;

		ResourceName vest = HOB_FactionRegistry.ResolveConcealedVestPrefab();
		if (vest == ResourceName.Empty)
			return;

		HFB_LoadoutSlotHelper.TryReplaceLoadoutSlot(actorEntity, vest, "ArmoredVest", false);
	}

	protected vector SurfacePos(vector pos)
	{
		float y = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		return Vector(pos[0], y + 0.05, pos[2]);
	}
}

