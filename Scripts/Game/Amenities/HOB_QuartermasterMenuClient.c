//! Client-side quartermaster catalog flow (category list → item list → server issue).
class HOB_QuartermasterMenuClient
{
	protected static RplId s_DeskRplId;
	protected static ref array<string> s_AllLabels;
	protected static ref array<int> s_AllEntryIds;
	protected static ref array<string> s_AllCategories;

	static void OpenCatalog(RplId deskRplId, array<string> labels, array<int> entryIds)
	{
		if (!HOB_PlaytestUiHelper.HasLocalControlledPlayer())
			return;

		s_DeskRplId = deskRplId;
		s_AllLabels = labels;
		s_AllEntryIds = entryIds;
		s_AllCategories = BuildCategoriesFromLabels(labels);

		ShowCategoryDialog();
	}

	static void OnCategoryChosen(int categoryIndex)
	{
		if (!s_AllLabels || !s_AllEntryIds || categoryIndex < 0)
			return;

		array<string> uniqueCats = BuildUniqueCategories(s_AllCategories);
		if (categoryIndex >= uniqueCats.Count())
			return;

		string category = uniqueCats[categoryIndex];
		array<string> itemLabels = new array<string>;
		array<int> itemIds = new array<int>;

		for (int i = 0; i < s_AllLabels.Count(); i++)
		{
			if (i >= s_AllCategories.Count())
				continue;
			if (s_AllCategories[i] != category)
				continue;

			itemLabels.Insert(s_AllLabels[i]);
			itemIds.Insert(s_AllEntryIds[i]);
		}

		if (itemIds.Count() == 0)
			return;

		HOB_QuartermasterRequisitionDialog.Open(
			s_DeskRplId,
			itemLabels,
			itemIds,
			"Quartermaster",
			"Select one line to request.",
			HOB_QuartermasterRequisitionDialog.STEP_ITEM);
	}

	static void OnItemChosen(int entryId)
	{
		if (entryId < 0 || s_DeskRplId == RplId.Invalid())
			return;

		PlayerManager pm = GetGame().GetPlayerManager();
		if (!pm)
			return;

		int localId = SCR_PlayerController.GetLocalPlayerId();
		if (localId < 0)
			return;

		IEntity user = pm.GetPlayerControlledEntity(localId);
		if (!user)
			return;

		RplComponent userRpl = RplComponent.Cast(user.FindComponent(RplComponent));
		if (!userRpl)
			return;

		HOB_QuartermasterCatalogComponent catalog = HOB_QuartermasterCatalogComponent.FindCatalogByRplId(s_DeskRplId);
		if (!catalog)
			return;

		catalog.ClientRequestIssue(entryId, userRpl.Id());
	}

	protected static void ShowCategoryDialog()
	{
		array<string> uniqueCats = BuildUniqueCategories(s_AllCategories);
		if (uniqueCats.Count() == 0)
			return;

		array<int> dummyIds = new array<int>;
		for (int i = 0; i < uniqueCats.Count(); i++)
			dummyIds.Insert(i);

		HOB_QuartermasterRequisitionDialog.Open(
			s_DeskRplId,
			uniqueCats,
			dummyIds,
			"Quartermaster",
			"Select a category.",
			HOB_QuartermasterRequisitionDialog.STEP_CATEGORY);
	}

	protected static array<string> BuildCategoriesFromLabels(array<string> labels)
	{
		array<string> categories = new array<string>;
		if (!labels)
			return categories;

		foreach (string label : labels)
		{
			string category = "General";
			int sep = label.IndexOf(" — ");
			if (sep >= 0)
				category = label.Substring(0, sep);

			categories.Insert(category);
		}

		return categories;
	}

	protected static array<string> BuildUniqueCategories(array<string> categories)
	{
		array<string> unique = new array<string>;
		if (!categories)
			return unique;

		foreach (string cat : categories)
		{
			if (cat.IsEmpty())
				continue;
			if (unique.Contains(cat))
				continue;
			unique.Insert(cat);
		}

		return unique;
	}
}
