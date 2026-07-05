//! Client helper for character join/select/create dialog flow.
class HOB_CharacterJoinMenuClient
{
	static const ResourceName CONFIG = "{8F3C91D400000600}Configs/Dialogs/HOB_QuartermasterDialogs.conf";
	static const string PRESET_LIST = "hob_qm_list";
	static const ResourceName LISTBOX_LAYOUT = "{91364583CB856FD1}UI/layouts/ListBox/ListBox.layout";
	static const string OPTION_CREATE = "__create__";

	protected static RplId s_GameModeRplId;
	protected static ResourceName s_DefaultAppearance;
	protected static ref array<string> s_OptionIds;

	static void OpenSelectDialog(
		RplId gameModeRplId,
		array<string> labels,
		array<string> optionIds,
		ResourceName defaultAppearance)
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;

		s_GameModeRplId = gameModeRplId;
		s_DefaultAppearance = defaultAppearance;
		s_OptionIds = optionIds;

		HOB_CharacterJoinDialog.Open(
			labels,
			optionIds,
			"Character Select",
			"Choose a character or create a new contractor profile.");
	}

	static void OnOptionChosen(string optionId)
	{
		if (optionId.IsEmpty())
			return;

		HOB_DirectSpawnBootstrapComponent directSpawn = HOB_DirectSpawnBootstrapComponent.FindByRplId(s_GameModeRplId);
		if (!directSpawn)
		{
			Print("[HOB] CharacterJoin: missing direct spawn component on game mode", LogLevel.ERROR);
			return;
		}

		int localPlayerId = SCR_PlayerController.GetLocalPlayerId();
		if (localPlayerId < 0)
			return;

		string displayName = "";
		if (optionId == OPTION_CREATE)
			displayName = ResolveLocalPlayerName(localPlayerId);

		directSpawn.ClientSubmitCharacterChoice(localPlayerId, optionId, displayName, s_DefaultAppearance);
	}

	protected static string ResolveLocalPlayerName(int playerId)
	{
		PlayerManager pm = GetGame().GetPlayerManager();
		if (pm)
		{
			string name = pm.GetPlayerName(playerId);
			if (!name.IsEmpty())
				return name;
		}

		return "Contractor";
	}
}
