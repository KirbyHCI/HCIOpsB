//! Server ERIS tactical radio — delivers asset comms to belt + vehicle FM listeners.
class HOB_ErisAssetRadioManager : Managed
{
	protected static ref HOB_ErisAssetRadioManager s_Instance;

	protected ref map<string, ref HOB_BroadcastManifestEntry> m_mManifest;
	protected ref map<string, bool> m_mProcessedIds;
	protected float m_fLastManifestReload;
	protected float m_fLastInboxPoll;
	protected string m_sLastBatchId;

	static HOB_ErisAssetRadioManager GetInstance()
	{
		return s_Instance;
	}

	static void BootstrapServer()
	{
		if (s_Instance)
			return;

		s_Instance = new HOB_ErisAssetRadioManager();
		s_Instance.m_mManifest = new map<string, ref HOB_BroadcastManifestEntry>;
		s_Instance.m_mProcessedIds = new map<string, bool>;
		HOB_ErisAssetInboxLoader.EnsureProfileLayout();
		HOB_BroadcastInboxLoader.EnsureProfileLayout();
		HOB_ErisAssetInboxLoader.LoadProcessedIds(s_Instance.m_mProcessedIds);
		s_Instance.ReloadManifest();
		Print("[HOB] ErisAssetRadio: initialized (HCI FM, no CarRadio4All)");
	}

	static void ShutdownServer()
	{
		s_Instance = null;
	}

	void ReloadManifest()
	{
		if (!m_mManifest)
			m_mManifest = new map<string, ref HOB_BroadcastManifestEntry>;

		HOB_BroadcastInboxLoader.LoadManifest(m_mManifest);
		m_fLastManifestReload = GetWorldTime();
	}

	void TickInbox(float pollIntervalMs)
	{
		if (!Replication.IsServer())
			return;

		float now = GetWorldTime();
		if (now - m_fLastInboxPoll < pollIntervalMs)
			return;

		m_fLastInboxPoll = now;

		if (now - m_fLastManifestReload >= pollIntervalMs)
			ReloadManifest();

		array<ref HOB_ErisAssetMessage> messages = new array<ref HOB_ErisAssetMessage>;
		string batchId;
		if (!HOB_ErisAssetInboxLoader.LoadInbox(messages, batchId))
			return;

		HOB_ErisAssetRadioComponent cfg = HOB_ErisAssetRadioComponent.GetInstance();
		int clipSlot = 9;
		int durationSec = 28;
		if (cfg)
		{
			clipSlot = cfg.m_iErisClipSlot;
			durationSec = cfg.m_iErisDurationSec;
		}

		HOB_BroadcastManifestEntry entry = HOB_BroadcastInboxLoader.Resolve(m_mManifest, "eris_asset_comms", clipSlot, durationSec);

		foreach (HOB_ErisAssetMessage msg : messages)
		{
			if (!msg || msg.m_sId == "")
				continue;

			if (m_mProcessedIds && m_mProcessedIds.Contains(msg.m_sId))
				continue;

			DeliverMessage(msg, entry);

			if (m_mProcessedIds)
				m_mProcessedIds.Set(msg.m_sId, true);
			HOB_ErisAssetInboxLoader.MarkProcessed(msg.m_sId);
		}

		if (batchId != "" && batchId != m_sLastBatchId)
		{
			m_sLastBatchId = batchId;
			Print(string.Format("[HOB] ErisAssetRadio: batch %1 (%2 messages)", batchId, messages.Count()));
		}
	}

	protected void DeliverMessage(HOB_ErisAssetMessage msg, HOB_BroadcastManifestEntry entry)
	{
		if (!msg || !entry)
			return;

		autoptr array<int> eligible = CollectEligiblePlayerIds();
		if (!eligible || eligible.IsEmpty())
			return;

		HOB_ErisAssetRadioComponent cfg = HOB_ErisAssetRadioComponent.GetInstance();
		foreach (int playerId : eligible)
		{
			IEntity player = GetPlayerEntity(playerId);
			if (!player)
				continue;

			float signal = HOB_RadioSignalHelper.ComputeListenerSignal(player);
			if (cfg)
				cfg.RpcDeliverEris(playerId, msg.m_sId, msg.m_sText, entry.m_iClipSlot, entry.m_iDurationSec, signal);
		}

		Print(string.Format("[HOB] ErisAssetRadio: %1 listeners | %2", eligible.Count(), msg.m_sText));
	}

	protected array<int> CollectEligiblePlayerIds()
	{
		autoptr array<int> outIds = new array<int>;
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return outIds;

		autoptr array<int> playerIds = new array<int>;
		int count = pm.GetPlayers(playerIds);

		for (int i = 0; i < count; i++)
		{
			int playerId = playerIds[i];
			IEntity player = pm.GetPlayerControlledEntity(playerId);
			if (!player)
				continue;

			if (!PlayerHasErisRadio(player))
				continue;

			outIds.Insert(playerId);
		}

		return outIds;
	}

	protected bool PlayerHasErisRadio(IEntity player)
	{
		if (!player)
			return false;

		if (HOB_PmcSafeZoneHelper.IsInPmcSafeZone(player.GetOrigin()))
			return true;

		if (HOB_BaseRadioHelper.IsWiredBase(player))
			return true;

		if (HOB_RadioHostHelper.ListenerHasActiveVehicleRadio(player))
			return true;

		if (HOB_VehicleBulletinRadioRegistry.GetRadioHost(player))
			return true;

		if (HOB_BaseRadioHelper.PlayerHasPoweredRadio(player))
			return true;

		return false;
	}

	protected IEntity GetPlayerEntity(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return null;
		return pm.GetPlayerControlledEntity(playerId);
	}

	protected float GetWorldTime()
	{
		return GetGame().GetWorld().GetWorldTime();
	}
}
