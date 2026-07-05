//! Configurable dialog for join/select/create character flow.
class HOB_CharacterJoinDialog : SCR_ConfigurableDialogUi
{
	static const ResourceName CONFIG = "{8F3C91D400000600}Configs/Dialogs/HOB_QuartermasterDialogs.conf";
	static const string PRESET_LIST = "hob_qm_list";
	static const ResourceName LISTBOX_LAYOUT = "{91364583CB856FD1}UI/layouts/ListBox/ListBox.layout";

	protected ref array<string> m_aLabels;
	protected ref array<string> m_aOptionIds;
	protected string m_sDialogTitle;
	protected string m_sDialogMessage;
	protected SCR_ListBoxComponent m_ListBox;

	static void Open(array<string> labels, array<string> optionIds, string title, string message)
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		if (!labels || !optionIds || labels.IsEmpty() || labels.Count() != optionIds.Count())
			return;

		HOB_CharacterJoinDialog dialog = new HOB_CharacterJoinDialog();
		dialog.m_aLabels = labels;
		dialog.m_aOptionIds = optionIds;
		dialog.m_sDialogTitle = title;
		dialog.m_sDialogMessage = message;

		if (!SCR_ConfigurableDialogUi.IsPresetValid(CONFIG, PRESET_LIST))
		{
			Print("[HOB] CharacterJoin: dialog preset missing — check quartermaster dialog config", LogLevel.ERROR);
			return;
		}

		SCR_ConfigurableDialogUi.CreateFromPreset(
			CONFIG,
			PRESET_LIST,
			dialog
		);
	}

	override void OnMenuOpen(SCR_ConfigurableDialogUiPreset preset)
	{
		super.OnMenuOpen(preset);

		if (m_sDialogTitle != string.Empty)
		{
			TextWidget titleW = TextWidget.Cast(GetRootWidget().FindAnyWidget("Title"));
			if (titleW)
				titleW.SetText(m_sDialogTitle);
		}

		if (m_sDialogMessage != string.Empty)
		{
			TextWidget msgW = TextWidget.Cast(GetRootWidget().FindAnyWidget("Message"));
			if (msgW)
				msgW.SetText(m_sDialogMessage);
		}

		Widget container = GetContentWidget(GetRootWidget());
		if (!container)
			return;

		Widget listRoot = GetGame().GetWorkspace().CreateWidgets(LISTBOX_LAYOUT, container);
		if (!listRoot)
		{
			Print("[HOB] CharacterJoin: failed to create listbox layout", LogLevel.ERROR);
			return;
		}

		m_ListBox = SCR_ListBoxComponent.Cast(listRoot.FindHandler(SCR_ListBoxComponent));
		if (!m_ListBox)
		{
			Print("[HOB] CharacterJoin: listbox component missing", LogLevel.ERROR);
			return;
		}

		foreach (string label : m_aLabels)
			m_ListBox.AddItem(label);

		if (m_ListBox.GetItemCount() > 0)
			m_ListBox.SetItemSelected(0, true);
	}

	override void OnConfirm()
	{
		if (m_ListBox && m_aOptionIds)
		{
			int selected = m_ListBox.GetSelectedItem();
			if (selected >= 0 && selected < m_aOptionIds.Count())
				HOB_CharacterJoinMenuClient.OnOptionChosen(m_aOptionIds[selected]);
		}

		super.OnConfirm();
	}
}
