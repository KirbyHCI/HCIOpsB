//! Local-player UI checks for Workbench F5 listen-server (host is server *and* has a controller).
class HOB_PlaytestUiHelper
{
	static bool HasLocalControlledPlayer()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return false;

		return pc.GetControlledEntity() != null;
	}
}
