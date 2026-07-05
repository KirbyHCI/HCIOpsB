//! List dialog for quartermaster category / item selection.
class HOB_QuartermasterRequisitionDialog : SCR_ConfigurableDialogUi
{
	static const int STEP_CATEGORY = 0;
	static const int STEP_ITEM = 1;

	protected ref array<string> m_aLabels;
	protected ref array<int> m_aEntryIds;
	protected RplId m_DeskRplId;
	protected int m_iStep;
	protected string m_sDialogTitle;
	protected string m_sDialogMessage;
	protected SCR_ListBoxComponent m_ListBox;

	static void Open(RplId deskRplId, array<string> labels, array<int> entryIds, string title, string message, int step)
	{
		if (!HOB_PlaytestUiHelper.HasLocalControlledPlayer())
			return;

		HOB_QuartermasterRequisitionDialog dialog = new HOB_QuartermasterRequisitionDialog();
		dialog.m_DeskRplId = deskRplId;
		dialog.m_aLabels = labels;
		dialog.m_aEntryIds = entryIds;
		dialog.m_iStep = step;
		dialog.m_sDialogTitle = title;
		dialog.m_sDialogMessage = message;

		if (!SCR_ConfigurableDialogUi.IsPresetValid(HOB_QuartermasterDialogs.CONFIG, HOB_QuartermasterDialogs.PRESET_LIST))
		{
			Print("[HOB] Quartermaster: dialog preset missing — check HOB_QuartermasterDialogs.conf", LogLevel.ERROR);
			return;
		}

		SCR_ConfigurableDialogUi.CreateFromPreset(HOB_QuartermasterDialogs.CONFIG, HOB_QuartermasterDialogs.PRESET_LIST, dialog);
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
		if (!container || !m_aLabels)
			return;

		Widget listRoot = GetGame().GetWorkspace().CreateWidgets(HOB_QuartermasterDialogs.LISTBOX_LAYOUT, container);
		if (!listRoot)
		{
			Print("[HOB] Quartermaster: failed to create listbox layout", LogLevel.ERROR);
			return;
		}

		m_ListBox = SCR_ListBoxComponent.Cast(listRoot.FindHandler(SCR_ListBoxComponent));
		if (!m_ListBox)
		{
			Print("[HOB] Quartermaster: listbox component missing on layout", LogLevel.ERROR);
			return;
		}

		foreach (string label : m_aLabels)
			m_ListBox.AddItem(label);

		if (m_ListBox.GetItemCount() > 0)
			m_ListBox.SetItemSelected(0, true);
	}

	override void OnConfirm()
	{
		if (!m_ListBox || !m_aEntryIds)
		{
			super.OnConfirm();
			return;
		}

		int selected = m_ListBox.GetSelectedItem();
		if (selected < 0 || selected >= m_aEntryIds.Count())
		{
			super.OnConfirm();
			return;
		}

		int entryId = m_aEntryIds[selected];
		if (m_iStep == STEP_CATEGORY)
			HOB_QuartermasterMenuClient.OnCategoryChosen(entryId);
		else
			HOB_QuartermasterMenuClient.OnItemChosen(entryId);

		super.OnConfirm();
	}
}
