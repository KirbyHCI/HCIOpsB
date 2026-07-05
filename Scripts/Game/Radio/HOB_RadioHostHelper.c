//! HCI vehicle FM host lookup — AudioSystem.PlayEvent host entity (no CarRadio4All).
class HOB_RadioHostHelper
{
	static bool ListenerHasActiveVehicleRadio(IEntity listener)
	{
		return HOB_VehicleBulletinRadioRegistry.GetRadioHost(listener) != null;
	}

	static IEntity GetListenerVehicleRadioHost(IEntity listener)
	{
		return HOB_VehicleBulletinRadioRegistry.GetRadioHost(listener);
	}
}
