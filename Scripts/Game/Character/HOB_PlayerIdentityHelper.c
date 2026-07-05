//! Resolves Bohemia persistent player identity for account/character storage keys.
class HOB_PlayerIdentityHelper
{
	static string ResolvePersistentId(int playerId)
	{
		if (playerId < 0)
			return "";

		BackendApi backend = GetGame().GetBackendApi();
		if (backend)
		{
			string identityId = backend.GetPlayerIdentityId(playerId);
			if (!identityId.IsEmpty())
				return identityId;
		}

		// Workbench / offline fallback — session-scoped until dedicated server identity is available.
		return string.Format("session-player-%1", playerId);
	}
}
