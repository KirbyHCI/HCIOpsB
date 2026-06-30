//! Presence DTOs and lightweight JSON parsing helpers.
class HOB_PresenceVipProtection : Managed
{
	int m_iCpo;
	string m_sTransport;
	bool m_bOnMove;
}

class HOB_PresenceActor : Managed
{
	int m_iUid;
	string m_sName;
	string m_sOrg;
	string m_sRole;
	string m_sState;
	float m_fX;
	float m_fZ;
	string m_sCoverState;
	bool m_bIsHvt;
	string m_sHomeSiteId;
	ref HOB_PresenceVipProtection m_Protection;

	vector GetPos()
	{
		return Vector(m_fX, 0, m_fZ);
	}
}

class HOB_PresenceSiteSecurity : Managed
{
	string m_sProvider;
	int m_iSlots;
}

class HOB_PresenceSite : Managed
{
	string m_sId;
	string m_sOrg;
	string m_sKind;
	float m_fX;
	float m_fZ;
	ref HOB_PresenceSiteSecurity m_Security;

	vector GetPos()
	{
		return Vector(m_fX, 0, m_fZ);
	}
}

class HOB_PresenceResponder : Managed
{
	string m_sKind;
	string m_sFaction;
	int m_iUnitCount;
	string m_sVehicleKind;
	int m_iThreatTier;
	float m_fFromX;
	float m_fFromZ;
	float m_fToX;
	float m_fToZ;
}

class HOB_PresenceDispatchContext : Managed
{
	string m_sReason;
	string m_sLabel;
	bool m_bRequiresComms;
	bool m_bOnCallPlayers;
	string m_sSiteId;
}

class HOB_PresenceActivity : Managed
{
	string m_sId;
	string m_sType;
	string m_sOrg;
	float m_fX;
	float m_fZ;
	bool m_bOvert;
	string m_sStatus;
	ref HOB_PresenceResponder m_Responder;
	ref HOB_PresenceDispatchContext m_DispatchContext;
	string m_sSourceActivityId;

	bool IsResponse()
	{
		return m_sType.Contains("_RESPONSE");
	}

	vector GetPos()
	{
		return Vector(m_fX, 0, m_fZ);
	}
}

class HOB_PresenceSnapshot : Managed
{
	ref array<ref HOB_PresenceActor> m_aActors;
	ref array<ref HOB_PresenceSite> m_aSites;
	ref array<ref HOB_PresenceActivity> m_aActivities;

	void HOB_PresenceSnapshot()
	{
		m_aActors = new array<ref HOB_PresenceActor>;
		m_aSites = new array<ref HOB_PresenceSite>;
		m_aActivities = new array<ref HOB_PresenceActivity>;
	}
}

class HOB_PresenceJson
{
	static ref HOB_PresenceSnapshot Parse(string payload)
	{
		if (payload.IsEmpty())
			return null;

		ref HOB_PresenceSnapshot snapshot = new HOB_PresenceSnapshot();
		string actorsArray;
		if (ExtractArray(payload, "actors", actorsArray))
			ParseActors(actorsArray, snapshot.m_aActors);

		string sitesArray;
		if (ExtractArray(payload, "hideouts", sitesArray))
			ParseSites(sitesArray, snapshot.m_aSites);

		string activitiesArray;
		if (ExtractArray(payload, "activities", activitiesArray))
			ParseActivities(activitiesArray, snapshot.m_aActivities);

		return snapshot;
	}

	protected static void ParseActors(string arrayPayload, notnull array<ref HOB_PresenceActor> outActors)
	{
		autoptr array<string> objects = new array<string>;
		SplitObjects(arrayPayload, objects);
		foreach (string obj : objects)
		{
			ref HOB_PresenceActor actor = new HOB_PresenceActor();
			actor.m_iUid = ExtractInt(obj, "uid", -1);
			if (actor.m_iUid < 0)
				continue;
			actor.m_sName = ExtractString(obj, "name");
			actor.m_sOrg = ExtractString(obj, "org");
			actor.m_sRole = ExtractString(obj, "role");
			actor.m_sState = ExtractString(obj, "state");
			actor.m_fX = ExtractFloat(obj, "x", 0);
			actor.m_fZ = ExtractFloat(obj, "z", 0);
			actor.m_sCoverState = ExtractString(obj, "cover_state");
			actor.m_bIsHvt = ExtractBool(obj, "is_hvt", false);
			actor.m_sHomeSiteId = ExtractString(obj, "home_site_id");

			string protObj = ExtractObject(obj, "protection");
			if (!protObj.IsEmpty())
			{
				ref HOB_PresenceVipProtection prot = new HOB_PresenceVipProtection();
				prot.m_iCpo = ExtractInt(protObj, "cpo", 0);
				prot.m_sTransport = ExtractString(protObj, "transport");
				prot.m_bOnMove = ExtractBool(protObj, "on_move", false);
				actor.m_Protection = prot;
			}
			outActors.Insert(actor);
		}
	}

	protected static void ParseSites(string arrayPayload, notnull array<ref HOB_PresenceSite> outSites)
	{
		autoptr array<string> objects = new array<string>;
		SplitObjects(arrayPayload, objects);
		foreach (string obj : objects)
		{
			ref HOB_PresenceSite site = new HOB_PresenceSite();
			site.m_sId = ExtractString(obj, "id");
			if (site.m_sId.IsEmpty())
				continue;
			site.m_sOrg = ExtractString(obj, "org");
			site.m_sKind = ExtractString(obj, "kind");
			site.m_fX = ExtractFloat(obj, "x", 0);
			site.m_fZ = ExtractFloat(obj, "z", 0);

			string secObj = ExtractObject(obj, "security");
			if (!secObj.IsEmpty())
			{
				ref HOB_PresenceSiteSecurity sec = new HOB_PresenceSiteSecurity();
				sec.m_sProvider = ExtractString(secObj, "provider");
				sec.m_iSlots = ExtractInt(secObj, "slots", 0);
				site.m_Security = sec;
			}
			outSites.Insert(site);
		}
	}

	protected static void ParseActivities(string arrayPayload, notnull array<ref HOB_PresenceActivity> outActivities)
	{
		autoptr array<string> objects = new array<string>;
		SplitObjects(arrayPayload, objects);
		foreach (string obj : objects)
		{
			ref HOB_PresenceActivity act = new HOB_PresenceActivity();
			act.m_sId = ExtractString(obj, "id");
			if (act.m_sId.IsEmpty())
				continue;

			act.m_sType = ExtractString(obj, "type");
			act.m_sOrg = ExtractString(obj, "org");
			act.m_fX = ExtractFloat(obj, "x", 0);
			act.m_fZ = ExtractFloat(obj, "z", 0);
			act.m_bOvert = ExtractBool(obj, "overt", false);
			act.m_sStatus = ExtractString(obj, "status");
			act.m_sSourceActivityId = ExtractString(obj, "source_activity_id");

			string responderObj = ExtractObject(obj, "responder");
			if (!responderObj.IsEmpty())
			{
				ref HOB_PresenceResponder responder = new HOB_PresenceResponder();
				responder.m_sKind = ExtractString(responderObj, "kind");
				responder.m_sFaction = ExtractString(responderObj, "faction");
				responder.m_iUnitCount = ExtractInt(responderObj, "unit_count", 0);
				responder.m_sVehicleKind = ExtractString(responderObj, "vehicle_kind");
				responder.m_iThreatTier = ExtractInt(responderObj, "threat_tier", 1);

				string fromObj = ExtractObject(responderObj, "from");
				responder.m_fFromX = ExtractFloat(fromObj, "x", act.m_fX);
				responder.m_fFromZ = ExtractFloat(fromObj, "z", act.m_fZ);
				string toObj = ExtractObject(responderObj, "to");
				responder.m_fToX = ExtractFloat(toObj, "x", act.m_fX);
				responder.m_fToZ = ExtractFloat(toObj, "z", act.m_fZ);
				act.m_Responder = responder;
			}

			string dispatchObj = ExtractObject(obj, "dispatch_context");
			if (!dispatchObj.IsEmpty())
			{
				ref HOB_PresenceDispatchContext dispatch = new HOB_PresenceDispatchContext();
				dispatch.m_sReason = ExtractString(dispatchObj, "reason");
				dispatch.m_sLabel = ExtractString(dispatchObj, "label");
				dispatch.m_bRequiresComms = ExtractBool(dispatchObj, "requires_signal", false);
				dispatch.m_bOnCallPlayers = ExtractBool(dispatchObj, "on_call_players", false);
				dispatch.m_sSiteId = ExtractString(dispatchObj, "site_id");
				act.m_DispatchContext = dispatch;
			}

			outActivities.Insert(act);
		}
	}

	protected static bool ExtractArray(string json, string fieldName, out string outArray)
	{
		outArray = "";
		if (json.IsEmpty() || fieldName.IsEmpty())
			return false;

		string needle = string.Format("\"%1\":", fieldName);
		int idx = json.IndexOf(needle);
		if (idx < 0)
			return false;

		string tail = json.Substring(idx + needle.Length(), json.Length() - (idx + needle.Length()));
		int open = tail.IndexOf("[");
		if (open < 0)
			return false;
		int close = FindMatchingBracket(tail, open, "[", "]");
		if (close < 0 || close <= open)
			return false;

		outArray = tail.Substring(open + 1, close - open - 1);
		return true;
	}

	protected static void SplitObjects(string arrayPayload, notnull array<string> outObjects)
	{
		outObjects.Clear();
		int cursor = 0;
		while (cursor < arrayPayload.Length())
		{
			string tail = arrayPayload.Substring(cursor, arrayPayload.Length() - cursor);
			int relOpen = tail.IndexOf("{");
			if (relOpen < 0)
				break;

			int open = cursor + relOpen;
			int close = FindMatchingBracket(arrayPayload, open, "{", "}");
			if (close < 0 || close <= open)
				break;

			outObjects.Insert(arrayPayload.Substring(open, close - open + 1));
			cursor = close + 1;
		}
	}

	protected static string ExtractString(string json, string fieldName, string fallback = "")
	{
		string raw = ExtractRawField(json, fieldName);
		if (raw.IsEmpty() || raw == "null")
			return fallback;
		if (raw.Get(0) != "\"")
			return raw;
		if (raw.Length() < 2)
			return fallback;
		string value = raw.Substring(1, raw.Length() - 2);
		value.Replace("\\\"", "\"");
		return value;
	}

	protected static int ExtractInt(string json, string fieldName, int fallback = 0)
	{
		string raw = ExtractRawField(json, fieldName);
		if (raw.IsEmpty() || raw == "null")
			return fallback;
		return raw.ToInt();
	}

	protected static float ExtractFloat(string json, string fieldName, float fallback = 0.0)
	{
		string raw = ExtractRawField(json, fieldName);
		if (raw.IsEmpty() || raw == "null")
			return fallback;
		return raw.ToFloat();
	}

	protected static bool ExtractBool(string json, string fieldName, bool fallback = false)
	{
		string raw = ExtractRawField(json, fieldName);
		if (raw.IsEmpty() || raw == "null")
			return fallback;
		string lower = raw;
		lower.ToLower();
		return lower == "true" || lower == "1";
	}

	protected static string ExtractObject(string json, string fieldName)
	{
		string raw = ExtractRawField(json, fieldName);
		if (raw.IsEmpty() || raw == "null")
			return "";
		if (raw.Get(0) != "{")
			return "";
		return raw;
	}

	protected static string ExtractRawField(string json, string fieldName)
	{
		if (json.IsEmpty() || fieldName.IsEmpty())
			return "";

		string needle = string.Format("\"%1\":", fieldName);
		int start = json.IndexOf(needle);
		if (start < 0)
			return "";

		string tail = json.Substring(start + needle.Length(), json.Length() - (start + needle.Length()));
		tail.Trim();
		if (tail.IsEmpty())
			return "";

		int valueLen = FirstValueLength(tail);
		if (valueLen <= 0)
			return "";
		string raw = tail.Substring(0, valueLen);
		raw.Trim();
		return raw;
	}

	protected static int FirstValueLength(string payload)
	{
		if (payload.IsEmpty())
			return -1;

		string first = payload.Get(0);
		if (first == "\"")
		{
			bool escaped = false;
			for (int i = 1; i < payload.Length(); i++)
			{
				string ch = payload.Get(i);
				if (escaped)
				{
					escaped = false;
					continue;
				}

				if (ch == "\\")
				{
					escaped = true;
					continue;
				}

				if (ch == "\"")
					return i + 1;
			}
			return payload.Length();
		}

		if (first == "{")
		{
			int closeObj = FindMatchingBracket(payload, 0, "{", "}");
			if (closeObj >= 0)
				return closeObj + 1;
			return payload.Length();
		}

		if (first == "[")
		{
			int closeArr = FindMatchingBracket(payload, 0, "[", "]");
			if (closeArr >= 0)
				return closeArr + 1;
			return payload.Length();
		}

		for (int j = 0; j < payload.Length(); j++)
		{
			string ch2 = payload.Get(j);
			if (ch2 == "," || ch2 == "}" || ch2 == "]")
				return j;
		}
		return payload.Length();
	}

	protected static int FindMatchingBracket(string payload, int openIndex, string openToken, string closeToken)
	{
		int depth = 0;
		bool inString = false;
		bool escaped = false;
		for (int i = openIndex; i < payload.Length(); i++)
		{
			string ch = payload.Get(i);
			if (inString)
			{
				if (escaped)
				{
					escaped = false;
					continue;
				}
				if (ch == "\\")
				{
					escaped = true;
					continue;
				}
				if (ch == "\"")
					inString = false;
				continue;
			}

			if (ch == "\"")
			{
				inString = true;
				continue;
			}

			if (ch == openToken)
			{
				depth++;
				continue;
			}

			if (ch == closeToken)
			{
				depth--;
				if (depth == 0)
					return i;
			}
		}

		return -1;
	}
}

