//! Client-side ERIS bulletin playback via HCI Sonar Bulletins ACP (no CarRadio4All).
class HOB_SonarBulletinClient
{
	protected static bool s_bInterruptActive;
	protected static AudioHandle s_BulletinHandle = AudioHandle.Invalid;

	static const string BULLETIN_EVENT = "SOUND_CUSTOM_RADIO";
	static const string SIGNAL_BROADCAST_TYPE = "BroadcastType";
	static const string SIGNAL_DJ_TRACK = "DJTrackID";
	static const string SIGNAL_MUSIC_TRACK = "MusicTrackID";
	static const string SIGNAL_OFFSET = "Offset";
	static const string SIGNAL_VOLUME = "RadioVolume";
	static const int MAX_BULLETIN_SLOT = 15;
	static const ResourceName BULLETIN_ACP = "{5F2C8A1DA2B3C4E6}Sounds/Broadcast/HO_RadioBulletin.acp";

	static bool IsInterruptActive()
	{
		return s_bInterruptActive;
	}

	static void PlayForLocal(int clipSlot, int durationSec, float signalQuality)
	{
		if (Replication.IsServer())
			return;

		if (!IsLocalControlledPlayer())
			return;

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return;

		BeginInterrupt();

		vector transform[4];
		IEntity audioHost = HOB_SonarRadioHelper.GetListenerVehicleRadioHost(player);
		if (audioHost)
			audioHost.GetWorldTransform(transform);
		else
			player.GetWorldTransform(transform);

		array<string> names = {
			SIGNAL_BROADCAST_TYPE,
			SIGNAL_DJ_TRACK,
			SIGNAL_MUSIC_TRACK,
			SIGNAL_OFFSET,
			SIGNAL_VOLUME
		};
		float vol = Math.Clamp(signalQuality, HOB_SonarSignalHelper.SIGNAL_FLOOR, 1.0);
		vol = HOB_SonarSignalHelper.ApplySignalWobble(vol);
		int djIndex = Math.Clamp(clipSlot, 0, MAX_BULLETIN_SLOT);
		array<float> values = {0, djIndex * 1.0, 0, 0, vol};

		AudioSystem.TerminateSound(s_BulletinHandle);
		s_BulletinHandle = AudioSystem.PlayEvent(BULLETIN_ACP, BULLETIN_EVENT, transform, names, values);

		int durationMs = Math.Max(durationSec, 3) * 1000;
		GetGame().GetCallqueue().Remove(EndInterrupt);
		GetGame().GetCallqueue().CallLater(EndInterrupt, durationMs, false);

		Print(string.Format("[HOB] SonarBulletin: slot %1 (%2s) signal=%3", clipSlot, durationSec, signalQuality));
	}

	protected static void BeginInterrupt()
	{
		s_bInterruptActive = true;
		HOB_VehicleBulletinRadioManager.PauseForBulletin();
	}

	protected static void EndInterrupt()
	{
		s_bInterruptActive = false;
		AudioSystem.TerminateSound(s_BulletinHandle);
		s_BulletinHandle = AudioHandle.Invalid;
		HOB_VehicleBulletinRadioManager.ResumeAfterBulletin();
	}

	protected static bool IsLocalControlledPlayer()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return false;
		return pc.GetControlledEntity() != null;
	}
}
