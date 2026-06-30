//! Soft signal for ERIS bulletin volume (PMC base = full; belt/vehicle = good).
class HOB_SonarSignalHelper
{
	static const float SIGNAL_FLOOR = 0.08;

	static float ComputeListenerSignal(IEntity listener)
	{
		if (!listener)
			return SIGNAL_FLOOR;

		if (HOB_PmcSafeZoneHelper.IsInPmcSafeZone(listener.GetOrigin()))
			return 1.0;

		if (HOB_SonarRadioHelper.ListenerHasActiveVehicleRadio(listener))
			return 0.92;

		if (HOB_BaseRadioHelper.PlayerHasPoweredRadio(listener))
			return 0.85;

		return SIGNAL_FLOOR;
	}

	static float ApplySignalWobble(float signal)
	{
		float s = Math.Clamp(signal, SIGNAL_FLOOR, 1.0);
		if (s >= 0.92)
			return s;

		float worldMs = GetGame().GetWorld().GetWorldTime();
		float wobbleAmp = (0.92 - s) * 0.14;
		float wobble = Math.Sin(worldMs * 0.0045) * wobbleAmp;
		float flutter = Math.Sin(worldMs * 0.017) * wobbleAmp * 0.35;
		return Math.Clamp(s + wobble + flutter, SIGNAL_FLOOR, 1.0);
	}
}
