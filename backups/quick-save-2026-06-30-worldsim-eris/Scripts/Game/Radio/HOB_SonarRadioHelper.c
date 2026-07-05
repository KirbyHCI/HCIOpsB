//! HCI vehicle FM host lookup — no Project Sonar / CarRadio4All.
class HOB_SonarRadioHelper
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
