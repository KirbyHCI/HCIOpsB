//! Server-side marker + hint broker for patrol sites, VIP homes, and PMC on-call dispatches.
[EntityEditorProps(category: "HOB/Managers", description: "Publishes guard/vip map markers and PMC on-call dispatch hints.")]
class HOB_OnCallDispatchComponentClass : SCR_BaseGameModeComponentClass
{
}

class HOB_ServerMapMarkerRuntime : Managed
{
	ref SCR_MapMarkerBase m_Marker;
	vector m_vWorldPos;
	string m_sLabel;
	string m_sSourceActivityId;
	int m_iIconEntry = -1;
	int m_iColorEntry = -1;
	float m_fExpireAtS = -1;
}

class HOB_OnCallDispatchComponent : SCR_BaseGameModeComponent
{
	[Attribute("1", UIWidgets.CheckBox, "Create persistent map markers for guard/patrol sites and VIP homes.")]
	bool m_bEnableSiteMarkers;

	[Attribute("1", UIWidgets.CheckBox, "Show hint popups for PMC on-call dispatch lifecycle.")]
	bool m_bEnableDispatchHints;

	[Attribute("8", UIWidgets.EditBox, "Dispatch hint duration in seconds.")]
	float m_fHintDurationS;

	[Attribute("180", UIWidgets.EditBox, "How long resolved dispatch markers stay visible.")]
	int m_iResolvedMarkerHoldSeconds;

	protected static HOB_OnCallDispatchComponent s_Instance;

	protected ref map<string, ref HOB_ServerMapMarkerRuntime> m_mSiteMarkers;
	protected ref map<string, ref HOB_ServerMapMarkerRuntime> m_mActiveDispatchMarkers;
	protected ref map<string, ref HOB_ServerMapMarkerRuntime> m_mResolvedDispatchMarkers;
	protected ref map<string, bool> m_mDispatchStartHinted;

	static HOB_OnCallDispatchComponent GetInstance()
	{
		return s_Instance;
	}

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer() || SCR_Global.IsEditMode())
			return;

		s_Instance = this;
		m_mSiteMarkers = new map<string, ref HOB_ServerMapMarkerRuntime>;
		m_mActiveDispatchMarkers = new map<string, ref HOB_ServerMapMarkerRuntime>;
		m_mResolvedDispatchMarkers = new map<string, ref HOB_ServerMapMarkerRuntime>;
		m_mDispatchStartHinted = new map<string, bool>;
	}

	override void OnDelete(IEntity owner)
	{
		if (Replication.IsServer())
			ClearAllMarkers();

		if (Replication.IsServer() && s_Instance == this)
			s_Instance = null;

		super.OnDelete(owner);
	}

	void ApplySnapshot(HOB_PresenceSnapshot snapshot)
	{
		if (!Replication.IsServer() || !snapshot)
			return;

		if (m_bEnableSiteMarkers)
			SyncSiteMarkers(snapshot);
		SyncDispatchMarkers(snapshot);
		TickResolvedDispatches();
	}

	void ClearRuntime()
	{
		if (!Replication.IsServer())
			return;
		ClearAllMarkers();
	}

	protected void SyncSiteMarkers(HOB_PresenceSnapshot snapshot)
	{
		if (!m_mSiteMarkers)
			return;

		ref map<string, bool> seen = new map<string, bool>;
		foreach (HOB_PresenceSite site : snapshot.m_aSites)
		{
			if (!ShouldMarkSite(site))
				continue;

			string key = site.m_sId;
			seen.Set(key, true);
			vector pos = SurfacePos(site.GetPos());
			string label = BuildSiteLabel(site);

			int iconEntry;
			int colorEntry;
			ResolveSiteMarkerStyle(site, iconEntry, colorEntry);

			HOB_ServerMapMarkerRuntime runtime;
			if (!m_mSiteMarkers.Find(key, runtime) || !runtime)
			{
				runtime = new HOB_ServerMapMarkerRuntime();
				runtime.m_sLabel = label;
				runtime.m_vWorldPos = pos;
				runtime.m_iIconEntry = iconEntry;
				runtime.m_iColorEntry = colorEntry;
				runtime.m_Marker = SpawnMarker(pos, label, iconEntry, colorEntry);
				m_mSiteMarkers.Set(key, runtime);
				continue;
			}

			runtime.m_sLabel = label;
			runtime.m_vWorldPos = pos;
			runtime.m_iIconEntry = iconEntry;
			runtime.m_iColorEntry = colorEntry;
			UpdateMarker(runtime.m_Marker, pos, label, iconEntry, colorEntry);
		}

		autoptr array<string> stale = new array<string>;
		foreach (string siteId, HOB_ServerMapMarkerRuntime runtime2 : m_mSiteMarkers)
		{
			if (seen.Contains(siteId))
				continue;
			stale.Insert(siteId);
		}

		foreach (string staleId : stale)
		{
			HOB_ServerMapMarkerRuntime staleRuntime;
			if (m_mSiteMarkers.Find(staleId, staleRuntime))
				DeleteMarker(staleRuntime.m_Marker);
			m_mSiteMarkers.Remove(staleId);
		}
	}

	protected void SyncDispatchMarkers(HOB_PresenceSnapshot snapshot)
	{
		if (!m_mActiveDispatchMarkers)
			return;

		ref map<string, bool> activeDispatchIds = new map<string, bool>;
		ref map<string, bool> activeSourceIds = new map<string, bool>;
		foreach (HOB_PresenceActivity scanAct : snapshot.m_aActivities)
		{
			if (!scanAct)
				continue;
			if (IsDispatchActiveStatus(scanAct.m_sStatus))
				activeSourceIds.Set(scanAct.m_sId, true);
		}

		foreach (HOB_PresenceActivity act : snapshot.m_aActivities)
		{
			if (!IsPmcDispatch(act))
				continue;
			if (!IsDispatchActiveStatus(act.m_sStatus))
				continue;

			activeDispatchIds.Set(act.m_sId, true);

			vector pos = SurfacePos(act.GetPos());
			string label = BuildDispatchLabel(act);
			string text = BuildDispatchMarkerText(label, act.m_sStatus);
			int iconEntry;
			int colorEntry;
			ResolveDispatchMarkerStyle(act, false, true, iconEntry, colorEntry);

			HOB_ServerMapMarkerRuntime runtime;
			if (!m_mActiveDispatchMarkers.Find(act.m_sId, runtime) || !runtime)
			{
				runtime = new HOB_ServerMapMarkerRuntime();
				runtime.m_sLabel = label;
				runtime.m_sSourceActivityId = act.m_sSourceActivityId;
				runtime.m_vWorldPos = pos;
				runtime.m_iIconEntry = iconEntry;
				runtime.m_iColorEntry = colorEntry;
				runtime.m_Marker = SpawnMarker(pos, text, iconEntry, colorEntry);
				m_mActiveDispatchMarkers.Set(act.m_sId, runtime);

				if (!m_mDispatchStartHinted.Contains(act.m_sId))
				{
					m_mDispatchStartHinted.Set(act.m_sId, true);
					if (ShouldHintPlayers(act))
						BroadcastDispatchHint(string.Format("On-call dispatch: %1", label));
				}

				continue;
			}

			runtime.m_sLabel = label;
			runtime.m_sSourceActivityId = act.m_sSourceActivityId;
			runtime.m_vWorldPos = pos;
			runtime.m_iIconEntry = iconEntry;
			runtime.m_iColorEntry = colorEntry;
			UpdateMarker(runtime.m_Marker, pos, text, iconEntry, colorEntry);
		}

		autoptr array<string> staleActiveIds = new array<string>;
		foreach (string activeId, HOB_ServerMapMarkerRuntime runtime2 : m_mActiveDispatchMarkers)
		{
			if (activeDispatchIds.Contains(activeId))
				continue;
			staleActiveIds.Insert(activeId);
		}

		float nowS = GetNowSeconds();
		foreach (string staleDispatchId : staleActiveIds)
		{
			HOB_ServerMapMarkerRuntime staleRt;
			if (!m_mActiveDispatchMarkers.Find(staleDispatchId, staleRt) || !staleRt)
			{
				m_mActiveDispatchMarkers.Remove(staleDispatchId);
				continue;
			}

			bool positive = IsPositiveResolution(staleRt.m_sSourceActivityId, activeSourceIds);
			string outcome;
			if (positive)
				outcome = "RESOLVED POSITIVE";
			else
				outcome = "RESOLVED NEGATIVE";
			string resolvedText = string.Format("HCI Dispatch: %1 [%2]", staleRt.m_sLabel, outcome);
			int iconEntry;
			int colorEntry;
			ResolveDispatchMarkerStyle(null, true, positive, iconEntry, colorEntry);
			staleRt.m_iIconEntry = iconEntry;
			staleRt.m_iColorEntry = colorEntry;
			UpdateMarker(staleRt.m_Marker, staleRt.m_vWorldPos, resolvedText, iconEntry, colorEntry);
			staleRt.m_fExpireAtS = nowS + Math.Max(15, m_iResolvedMarkerHoldSeconds);
			m_mResolvedDispatchMarkers.Set(staleDispatchId, staleRt);
			m_mActiveDispatchMarkers.Remove(staleDispatchId);

			BroadcastDispatchHint(string.Format("%1: %2", outcome, staleRt.m_sLabel));
		}
	}

	protected void TickResolvedDispatches()
	{
		if (!m_mResolvedDispatchMarkers)
			return;

		float nowS = GetNowSeconds();
		autoptr array<string> toRemove = new array<string>;
		foreach (string dispatchId, HOB_ServerMapMarkerRuntime rt : m_mResolvedDispatchMarkers)
		{
			if (!rt)
			{
				toRemove.Insert(dispatchId);
				continue;
			}

			if (rt.m_fExpireAtS >= 0 && nowS >= rt.m_fExpireAtS)
				toRemove.Insert(dispatchId);
		}

		foreach (string id : toRemove)
		{
			HOB_ServerMapMarkerRuntime stale;
			if (m_mResolvedDispatchMarkers.Find(id, stale))
				DeleteMarker(stale.m_Marker);
			m_mResolvedDispatchMarkers.Remove(id);
			m_mDispatchStartHinted.Remove(id);
		}
	}

	protected bool ShouldMarkSite(HOB_PresenceSite site)
	{
		if (!site)
			return false;
		if (site.m_sKind == "vip_house")
			return true;
		if (!site.m_Security)
			return false;
		return site.m_Security.m_iSlots > 0;
	}

	protected bool IsPmcDispatch(HOB_PresenceActivity act)
	{
		if (!act || !act.IsResponse())
			return false;

		if (act.m_sType == "PMC_SECURITY_RESPONSE" || act.m_sType == "PMC_SERVICE_RESPONSE")
			return true;

		if (!act.m_Responder)
			return false;

		string kind = act.m_Responder.m_sKind;
		kind.ToUpper();
		return kind == "PMC";
	}

	protected bool IsDispatchActiveStatus(string status)
	{
		return status == "scheduled" || status == "active";
	}

	protected bool ShouldHintPlayers(HOB_PresenceActivity act)
	{
		if (!m_bEnableDispatchHints)
			return false;
		if (!act)
			return false;
		if (act.m_DispatchContext && act.m_DispatchContext.m_bOnCallPlayers)
			return true;
		return true;
	}

	protected string BuildSiteLabel(HOB_PresenceSite site)
	{
		string prettyId = Humanize(site.m_sId);
		if (site.m_sKind == "vip_house")
			return string.Format("VIP Home: %1", prettyId);

		if (site.m_Security && site.m_Security.m_sProvider != "")
		{
			string provider = site.m_Security.m_sProvider;
			provider.ToUpper();
			return string.Format("Guard Site (%1): %2", provider, prettyId);
		}

		return string.Format("Guard Site: %1", prettyId);
	}

	protected string BuildDispatchLabel(HOB_PresenceActivity act)
	{
		if (act && act.m_DispatchContext && act.m_DispatchContext.m_sLabel != "")
			return act.m_DispatchContext.m_sLabel;

		if (!act)
			return "PMC dispatch";

		string type = Humanize(act.m_sType);
		return string.Format("%1", type);
	}

	protected string BuildDispatchMarkerText(string label, string status)
	{
		string phase = "EN ROUTE";
		if (status == "active")
			phase = "ACTIVE";
		return string.Format("HCI Dispatch: %1 [%2]", label, phase);
	}

	protected bool IsPositiveResolution(string sourceActivityId, map<string, bool> activeSourceIds)
	{
		if (sourceActivityId == "")
			return true;
		if (!activeSourceIds)
			return true;
		return !activeSourceIds.Contains(sourceActivityId);
	}

	protected string Humanize(string token)
	{
		if (token == "")
			return token;
		string outLabel = token;
		outLabel.Replace("_", " ");
		return outLabel;
	}

	// Vanilla MapMarkerConfig.conf PLACED_CUSTOM icon indices (data007.pak).
	protected const int HOB_MARKER_ICON_POINT_SPECIAL = 36;
	protected const int HOB_MARKER_ICON_DEFEND = 42;
	protected const int HOB_MARKER_ICON_HELP = 47;
	protected const int HOB_MARKER_ICON_PICK_UP = 31;
	protected const int HOB_MARKER_ICON_STRONG_POINT = 56;
	protected const int HOB_MARKER_ICON_EXCLAMATION = 15;
	protected const int HOB_MARKER_ICON_OBJECTIVE = 27;
	protected const int HOB_MARKER_ICON_CROSS = 2;
	protected const int HOB_MARKER_ICON_RECON = 62;

	protected const int HOB_MARKER_COLOR_WHITE = 0;
	protected const int HOB_MARKER_COLOR_ORANGE = 1;
	protected const int HOB_MARKER_COLOR_RED = 4;
	protected const int HOB_MARKER_COLOR_GREEN = 5;
	protected const int HOB_MARKER_COLOR_BLUE = 7;
	protected const int HOB_MARKER_COLOR_CYAN = 8;

	protected void ResolveSiteMarkerStyle(HOB_PresenceSite site, out int iconEntry, out int colorEntry)
	{
		iconEntry = HOB_MARKER_ICON_DEFEND;
		colorEntry = HOB_MARKER_COLOR_CYAN;
		if (!site)
			return;

		if (site.m_sKind == "vip_house")
		{
			iconEntry = HOB_MARKER_ICON_POINT_SPECIAL;
			colorEntry = HOB_MARKER_COLOR_BLUE;
			return;
		}

		iconEntry = HOB_MARKER_ICON_DEFEND;
		colorEntry = HOB_MARKER_COLOR_CYAN;
	}

	protected string GetDispatchReason(HOB_PresenceActivity act)
	{
		if (act && act.m_DispatchContext && act.m_DispatchContext.m_sReason != "")
			return act.m_DispatchContext.m_sReason;
		return "";
	}

	protected void ResolveDispatchMarkerStyle(HOB_PresenceActivity act, bool resolved, bool positive, out int iconEntry, out int colorEntry)
	{
		if (resolved)
		{
			if (positive)
			{
				iconEntry = HOB_MARKER_ICON_HELP;
				colorEntry = HOB_MARKER_COLOR_GREEN;
			}
			else
			{
				iconEntry = HOB_MARKER_ICON_CROSS;
				colorEntry = HOB_MARKER_COLOR_RED;
			}
			return;
		}

		string reason = GetDispatchReason(act);
		reason.ToLower();

		iconEntry = HOB_MARKER_ICON_OBJECTIVE;
		colorEntry = HOB_MARKER_COLOR_ORANGE;

		if (reason == "guard_backup")
		{
			iconEntry = HOB_MARKER_ICON_HELP;
		}
		else if (reason == "goods_transport")
		{
			iconEntry = HOB_MARKER_ICON_PICK_UP;
			colorEntry = HOB_MARKER_COLOR_CYAN;
		}
		else if (reason == "event_security")
		{
			iconEntry = HOB_MARKER_ICON_STRONG_POINT;
			colorEntry = HOB_MARKER_COLOR_BLUE;
		}
		else if (reason == "suspicious_activity")
		{
			iconEntry = HOB_MARKER_ICON_EXCLAMATION;
			colorEntry = HOB_MARKER_COLOR_RED;
		}
		else if (reason == "pmc_incident_response" || reason == "incident_response")
		{
			iconEntry = HOB_MARKER_ICON_OBJECTIVE;
		}
		else if (reason == "reconnaissance" || reason == "patrol")
		{
			iconEntry = HOB_MARKER_ICON_RECON;
		}

		if (act && act.m_sStatus == "active")
			colorEntry = HOB_MARKER_COLOR_RED;
	}

	protected SCR_MapMarkerBase SpawnMarker(vector worldPos, string text, int iconEntry, int colorEntry)
	{
		SCR_MapMarkerManagerComponent markerMgr = SCR_MapMarkerManagerComponent.GetInstance();
		if (!markerMgr)
			return null;

		int mapX = Math.Round(worldPos[0]);
		int mapZ = Math.Round(worldPos[2]);
		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetWorldPos(mapX, mapZ);
		marker.SetCustomText(text);
		if (iconEntry >= 0)
			marker.SetIconEntry(iconEntry);
		if (colorEntry >= 0)
			marker.SetColorEntry(colorEntry);
		markerMgr.InsertStaticMarker(marker, false, true);
		return marker;
	}

	protected void UpdateMarker(SCR_MapMarkerBase marker, vector worldPos, string text, int iconEntry, int colorEntry)
	{
		if (!marker)
			return;
		int mapX = Math.Round(worldPos[0]);
		int mapZ = Math.Round(worldPos[2]);
		marker.SetWorldPos(mapX, mapZ);
		marker.SetCustomText(text);
		if (iconEntry >= 0)
			marker.SetIconEntry(iconEntry);
		if (colorEntry >= 0)
			marker.SetColorEntry(colorEntry);
	}

	protected void DeleteMarker(SCR_MapMarkerBase marker)
	{
		if (!marker)
			return;

		SCR_MapMarkerManagerComponent markerMgr = SCR_MapMarkerManagerComponent.GetInstance();
		if (!markerMgr)
			return;

		markerMgr.RemoveStaticMarker(marker);
	}

	protected vector SurfacePos(vector pos)
	{
		float y = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		return Vector(pos[0], y + 0.05, pos[2]);
	}

	protected float GetNowSeconds()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return 0;
		return world.GetWorldTime() / 1000.0;
	}

	protected void ClearAllMarkers()
	{
		if (m_mSiteMarkers)
		{
			foreach (string siteId, HOB_ServerMapMarkerRuntime siteRt : m_mSiteMarkers)
			{
				if (siteRt)
					DeleteMarker(siteRt.m_Marker);
			}
			m_mSiteMarkers.Clear();
		}

		if (m_mActiveDispatchMarkers)
		{
			foreach (string activeId, HOB_ServerMapMarkerRuntime activeRt : m_mActiveDispatchMarkers)
			{
				if (activeRt)
					DeleteMarker(activeRt.m_Marker);
			}
			m_mActiveDispatchMarkers.Clear();
		}

		if (m_mResolvedDispatchMarkers)
		{
			foreach (string resolvedId, HOB_ServerMapMarkerRuntime resolvedRt : m_mResolvedDispatchMarkers)
			{
				if (resolvedRt)
					DeleteMarker(resolvedRt.m_Marker);
			}
			m_mResolvedDispatchMarkers.Clear();
		}

		if (m_mDispatchStartHinted)
			m_mDispatchStartHinted.Clear();
	}

	protected void BroadcastDispatchHint(string message)
	{
		if (!m_bEnableDispatchHints || message == "")
			return;
		Rpc(RpcDo_ShowDispatchHint, message);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_ShowDispatchHint(string message)
	{
		if (message == "")
			return;
		SCR_HintManagerComponent.ShowCustomHint(message, "HCI PMC Dispatch", m_fHintDurationS);
	}
}
