//! Route geometry + hostile corridor scan for cargo ambush planning.
class HOB_CargoRouteThreat : Managed
{
	string m_sOrg;
	string m_sSourceId;
	vector m_vPos;
	float m_fRouteT;
	float m_fDistToRouteM;
	int m_iWeight;

	void HOB_CargoRouteThreat(string org, string sourceId, vector pos, float routeT, float distToRouteM, int weight = 1)
	{
		m_sOrg = org;
		m_sSourceId = sourceId;
		m_vPos = pos;
		m_fRouteT = routeT;
		m_fDistToRouteM = distToRouteM;
		m_iWeight = weight;
	}
}

class HOB_CargoRouteHelper
{
	protected static ref array<ref HOB_CargoRouteThreat> s_aFallbackHostiles;

	static float DistPointToSegmentXZ(vector point, vector segA, vector segB, out float outRouteT)
	{
		outRouteT = 0;
		vector a = segA;
		vector b = segB;
		a[1] = 0;
		b[1] = 0;
		point[1] = 0;

		vector ab = b - a;
		float abLenSq = ab.LengthSq();
		if (abLenSq <= 0.001)
		{
			outRouteT = 0;
			return vector.Distance(point, a);
		}

		float t = vector.Dot(point - a, ab) / abLenSq;
		t = Math.Clamp(t, 0, 1);
		outRouteT = t;

		vector closest = a + (ab * t);
		return vector.Distance(point, closest);
	}

	static vector PointOnSegment(vector segA, vector segB, float routeT)
	{
		vector a = segA;
		vector b = segB;
		a[1] = GetGame().GetWorld().GetSurfaceY(a[0], a[2]) + 0.05;
		b[1] = GetGame().GetWorld().GetSurfaceY(b[0], b[2]) + 0.05;
		vector pos = a + ((b - a) * Math.Clamp(routeT, 0, 1));
		pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]) + 0.05;
		return pos;
	}

	static float RouteHeadingDeg(vector from, vector to)
	{
		vector dir = to - from;
		dir[1] = 0;
		if (dir.LengthSq() <= 0.001)
			return 0;

		return Math.Atan2(dir[0], dir[2]) * Math.RAD2DEG;
	}

	static float GetHorizontalSpeedMps(IEntity entity)
	{
		if (!entity)
			return 0;

		Physics physics = entity.GetPhysics();
		if (!physics)
			return 0;

		vector velocity = physics.GetVelocity();
		return Math.Sqrt(velocity[0] * velocity[0] + velocity[2] * velocity[2]);
	}

	static float GetEntityHealth01(IEntity entity)
	{
		if (!entity)
			return 1;

		SCR_DamageManagerComponent damage =
			SCR_DamageManagerComponent.Cast(entity.FindComponent(SCR_DamageManagerComponent));
		if (damage)
			return damage.GetHealth();

		SCR_CharacterDamageManagerComponent characterDamage =
			SCR_CharacterDamageManagerComponent.Cast(entity.FindComponent(SCR_CharacterDamageManagerComponent));
		if (characterDamage)
			return characterDamage.GetHealth();

		return 1;
	}

	static bool IsHostileOrg(string org)
	{
		org.ToLower();
		return org == "rebel" || org == "syndicate";
	}

	static void ScanRouteThreats(
		vector fromPos,
		vector toPos,
		HOB_PresenceSnapshot snapshot,
		float corridorRadiusM,
		float endpointExcludeM,
		notnull array<ref HOB_CargoRouteThreat> outThreats)
	{
		outThreats.Clear();

		vector from = SurfacePos(fromPos);
		vector to = SurfacePos(toPos);
		float routeLen = vector.Distance(from, to);
		if (routeLen < endpointExcludeM * 2.5)
			return;

		if (snapshot)
		{
			foreach (HOB_PresenceActor actor : snapshot.m_aActors)
			{
				if (!actor || !IsHostileOrg(actor.m_sOrg))
					continue;
				if (actor.m_sState == "KILLED" || actor.m_sState == "CAPTURED")
					continue;

				InsertThreatIfOnRoute(
					outThreats,
					actor.m_sOrg,
					actor.m_iUid.ToString(),
					SurfacePos(actor.GetPos()),
					from,
					to,
					corridorRadiusM,
					endpointExcludeM,
					routeLen,
					2);
			}

			foreach (HOB_PresenceSite site : snapshot.m_aSites)
			{
				if (!site || !IsHostileOrg(site.m_sOrg))
					continue;

				int weight = 2;
				if (site.m_Security && site.m_Security.m_iSlots > 0)
					weight = 3;

				InsertThreatIfOnRoute(
					outThreats,
					site.m_sOrg,
					site.m_sId,
					SurfacePos(site.GetPos()),
					from,
					to,
					corridorRadiusM,
					endpointExcludeM,
					routeLen,
					weight);
			}

			foreach (HOB_PresenceActivity act : snapshot.m_aActivities)
			{
				if (!act || !IsHostileOrg(act.m_sOrg))
					continue;
				if (act.m_sStatus != "scheduled" && act.m_sStatus != "active")
					continue;

				int weight = 2;
				if (act.m_bOvert)
					weight = 3;
				InsertThreatIfOnRoute(
					outThreats,
					act.m_sOrg,
					act.m_sId,
					SurfacePos(act.GetPos()),
					from,
					to,
					corridorRadiusM,
					endpointExcludeM,
					routeLen,
					weight);
			}
		}

		if (outThreats.IsEmpty())
			ScanFallbackHostiles(from, to, corridorRadiusM, endpointExcludeM, routeLen, outThreats);
	}

	protected static void ScanFallbackHostiles(
		vector from,
		vector to,
		float corridorRadiusM,
		float endpointExcludeM,
		float routeLen,
		notnull array<ref HOB_CargoRouteThreat> outThreats)
	{
		EnsureFallbackHostiles();
		foreach (HOB_CargoRouteThreat hostile : s_aFallbackHostiles)
		{
			if (!hostile)
				continue;

			InsertThreatIfOnRoute(
				outThreats,
				hostile.m_sOrg,
				hostile.m_sSourceId,
				hostile.m_vPos,
				from,
				to,
				corridorRadiusM,
				endpointExcludeM,
				routeLen,
				hostile.m_iWeight);
		}
	}

	protected static void InsertThreatIfOnRoute(
		notnull array<ref HOB_CargoRouteThreat> outThreats,
		string org,
		string sourceId,
		vector pos,
		vector from,
		vector to,
		float corridorRadiusM,
		float endpointExcludeM,
		float routeLen,
		int weight)
	{
		float routeT;
		float dist = DistPointToSegmentXZ(pos, from, to, routeT);
		if (dist > corridorRadiusM)
			return;

		float distFromStart = routeT * routeLen;
		float distFromEnd = routeLen - distFromStart;
		if (distFromStart < endpointExcludeM || distFromEnd < endpointExcludeM)
			return;

		outThreats.Insert(new HOB_CargoRouteThreat(org, sourceId, pos, routeT, dist, weight));
	}

	protected static void EnsureFallbackHostiles()
	{
		if (s_aFallbackHostiles)
			return;

		s_aFallbackHostiles = new array<ref HOB_CargoRouteThreat>;
		s_aFallbackHostiles.Insert(new HOB_CargoRouteThreat(
			"rebel", "rebel_camp_west", SurfacePos(Vector(480, 0, 380)), 0, 0, 3));
		s_aFallbackHostiles.Insert(new HOB_CargoRouteThreat(
			"rebel", "rebel_outpost_north", SurfacePos(Vector(1350, 0, 1250)), 0, 0, 3));
		s_aFallbackHostiles.Insert(new HOB_CargoRouteThreat(
			"rebel", "rebel_safehouse_woods", SurfacePos(Vector(575, 0, 855)), 0, 0, 2));
		s_aFallbackHostiles.Insert(new HOB_CargoRouteThreat(
			"syndicate", "syndicate_harbor_front", SurfacePos(Vector(420, 0, 580)), 0, 0, 2));
		s_aFallbackHostiles.Insert(new HOB_CargoRouteThreat(
			"syndicate", "syndicate_club_central", SurfacePos(Vector(915, 0, 935)), 0, 0, 3));
	}

	static vector SurfacePos(vector pos)
	{
		float y = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);
		return Vector(pos[0], y + 0.05, pos[2]);
	}
}
